const std = @import("std");
const posix = std.posix;

/// Binary IPC protocol for ZIG_PROGRESS (Zig 0.14.1).
///
/// The child writes messages to a pipe in this format:
///   [1 byte: node_count]
///   [node_count * 48 bytes: Node.Storage]
///   [node_count * 1 byte: Node.Parent index]
///
/// Node.Storage is:
///   completed_count: u32 (LE)
///   estimated_total_count: u32 (LE)  — 0 means unknown
///   name: [40]u8 (zero-padded)

pub const max_name_len = 40;
pub const max_nodes = 83;
pub const storage_size = 48; // 4 + 4 + 40
pub const max_packet_len = 1 + max_nodes * storage_size + max_nodes;

pub const ProgressNode = struct {
    completed: u32,
    estimated_total: u32,
    name: [max_name_len]u8,
    parent: u8,

    pub fn nameSlice(self: *const ProgressNode) []const u8 {
        const end = std.mem.indexOfScalar(u8, &self.name, 0) orelse max_name_len;
        return self.name[0..end];
    }
};

pub const ProgressState = struct {
    nodes: [max_nodes]ProgressNode = undefined,
    node_count: u8 = 0,

    /// Get the root node (index 0), if any.
    pub fn root(self: *const ProgressState) ?*const ProgressNode {
        if (self.node_count == 0) return null;
        return &self.nodes[0];
    }

    /// Find the deepest leaf node being worked on (heuristic for "current task").
    pub fn currentTask(self: *const ProgressState) ?*const ProgressNode {
        if (self.node_count == 0) return null;
        // Walk from the end — deeper nodes tend to be at higher indices
        var i: usize = self.node_count;
        while (i > 0) {
            i -= 1;
            const node = &self.nodes[i];
            if (node.nameSlice().len > 0) return node;
        }
        return &self.nodes[0];
    }

    /// Compute aggregate progress (sum of completed / sum of estimated_total).
    pub fn aggregate(self: *const ProgressState) struct { completed: u64, total: u64 } {
        var completed: u64 = 0;
        var total: u64 = 0;
        for (0..self.node_count) |i| {
            const node = &self.nodes[i];
            if (node.estimated_total > 0) {
                completed += node.completed;
                total += node.estimated_total;
            }
        }
        return .{ .completed = completed, .total = total };
    }
};

/// Manages the ZIG_PROGRESS pipe and reads binary messages.
pub const ProgressPipe = struct {
    read_fd: posix.fd_t,
    write_fd: posix.fd_t,
    state: ProgressState,
    buf: [max_packet_len * 2]u8 = undefined,
    buf_len: usize = 0,

    /// Create a pipe pair for ZIG_PROGRESS IPC.
    /// The write_fd should be passed to the child via ZIG_PROGRESS env var.
    /// The read_fd is kept by the parent for reading progress.
    pub fn init() !ProgressPipe {
        const fds = try posix.pipe();
        // Set read end to non-blocking (F_GETFL=3, F_SETFL=4, O_NONBLOCK=0x800 on Linux)
        const current_flags = try posix.fcntl(fds[0], 3, 0);
        _ = try posix.fcntl(fds[0], 4, current_flags | 0x800);
        return .{
            .read_fd = fds[0],
            .write_fd = fds[1],
            .state = .{},
        };
    }

    /// Close the write end of the pipe (call after child is spawned).
    pub fn closeWriteEnd(self: *ProgressPipe) void {
        posix.close(self.write_fd);
        self.write_fd = -1;
    }

    /// Close the read end of the pipe (cleanup).
    pub fn deinit(self: *ProgressPipe) void {
        if (self.read_fd >= 0) posix.close(self.read_fd);
        if (self.write_fd >= 0) posix.close(self.write_fd);
    }

    /// Try to read available data from the pipe. Non-blocking.
    /// Returns true if new data was parsed, false if nothing available.
    pub fn poll(self: *ProgressPipe) bool {
        // Read whatever is available
        const n = posix.read(self.read_fd, self.buf[self.buf_len..]) catch |err| switch (err) {
            error.WouldBlock => return false,
            else => return false,
        };
        if (n == 0) return false;
        self.buf_len += n;

        // Find and parse the last complete message
        var parsed_any = false;
        while (self.findLastCompleteMessage()) |msg| {
            self.parseMessage(msg.data, msg.len);
            parsed_any = true;
            // Discard everything up to and including this message
            const consumed = msg.end;
            if (consumed < self.buf_len) {
                std.mem.copyForwards(u8, self.buf[0..self.buf_len - consumed], self.buf[consumed..self.buf_len]);
            }
            self.buf_len -= consumed;
        }

        return parsed_any;
    }

    const MessageInfo = struct {
        data: []const u8,
        len: u8,
        end: usize,
    };

    fn findLastCompleteMessage(self: *const ProgressPipe) ?MessageInfo {
        // Scan backwards through the buffer to find the last complete message.
        // A message starts with a byte N (node count), followed by N*48 + N bytes.
        var last_valid: ?MessageInfo = null;
        var pos: usize = 0;
        while (pos < self.buf_len) {
            const node_count = self.buf[pos];
            if (node_count == 0 or node_count > max_nodes) {
                pos += 1;
                continue;
            }
            const msg_len: usize = 1 + @as(usize, node_count) * storage_size + @as(usize, node_count);
            if (pos + msg_len > self.buf_len) break;

            last_valid = .{
                .data = self.buf[pos .. pos + msg_len],
                .len = node_count,
                .end = pos + msg_len,
            };
            pos += msg_len;
        }
        return last_valid;
    }

    fn parseMessage(self: *ProgressPipe, data: []const u8, node_count: u8) void {
        self.state.node_count = node_count;
        const storage_start: usize = 1;
        const parents_start: usize = 1 + @as(usize, node_count) * storage_size;

        for (0..node_count) |i| {
            const offset = storage_start + i * storage_size;
            const storage_bytes = data[offset .. offset + storage_size];

            self.state.nodes[i] = .{
                .completed = std.mem.readInt(u32, storage_bytes[0..4], .little),
                .estimated_total = std.mem.readInt(u32, storage_bytes[4..8], .little),
                .name = storage_bytes[8..48].*,
                .parent = data[parents_start + i],
            };
        }
    }

    /// Format the write fd as a string for ZIG_PROGRESS env var.
    pub fn writeFdString(self: *const ProgressPipe, buf: *[20]u8) []const u8 {
        return std.fmt.bufPrint(buf, "{d}", .{self.write_fd}) catch "3";
    }
};

// ---- Tests ----

test "parse single-node message" {
    // Build a synthetic message: 1 node with completed=5, total=10, name="Compiling"
    var msg: [1 + storage_size + 1]u8 = undefined;
    msg[0] = 1; // node count

    // Storage
    std.mem.writeInt(u32, msg[1..5], 5, .little); // completed
    std.mem.writeInt(u32, msg[5..9], 10, .little); // total
    @memset(msg[9..49], 0); // name (zeros)
    @memcpy(msg[9..18], "Compiling");

    // Parent
    msg[49] = 0xFF; // no parent (root)

    var pipe = ProgressPipe{
        .read_fd = -1,
        .write_fd = -1,
        .state = .{},
    };
    pipe.parseMessage(&msg, 1);

    try std.testing.expectEqual(@as(u8, 1), pipe.state.node_count);
    const node = pipe.state.nodes[0];
    try std.testing.expectEqual(@as(u32, 5), node.completed);
    try std.testing.expectEqual(@as(u32, 10), node.estimated_total);
    try std.testing.expectEqualStrings("Compiling", node.nameSlice());
}

test "aggregate progress" {
    var state = ProgressState{};
    state.node_count = 3;
    state.nodes[0] = .{ .completed = 5, .estimated_total = 10, .name = [_]u8{0} ** 40, .parent = 0xFF };
    state.nodes[1] = .{ .completed = 3, .estimated_total = 8, .name = [_]u8{0} ** 40, .parent = 0 };
    state.nodes[2] = .{ .completed = 0, .estimated_total = 0, .name = [_]u8{0} ** 40, .parent = 0 }; // unknown total

    const agg = state.aggregate();
    try std.testing.expectEqual(@as(u64, 8), agg.completed); // 5 + 3
    try std.testing.expectEqual(@as(u64, 18), agg.total); // 10 + 8 (node[2] excluded)
}

test "findLastCompleteMessage" {
    var pipe = ProgressPipe{
        .read_fd = -1,
        .write_fd = -1,
        .state = .{},
    };

    // Build 2 messages: first with 1 node, second with 2 nodes
    const msg1_len = 1 + storage_size + 1;
    const msg2_len = 1 + 2 * storage_size + 2;
    @memset(pipe.buf[0 .. msg1_len + msg2_len], 0);
    pipe.buf[0] = 1; // first message: 1 node
    pipe.buf[msg1_len] = 2; // second message: 2 nodes
    pipe.buf_len = msg1_len + msg2_len;

    const result = pipe.findLastCompleteMessage();
    try std.testing.expect(result != null);
    try std.testing.expectEqual(@as(u8, 2), result.?.len); // should find the second (last) message
}
