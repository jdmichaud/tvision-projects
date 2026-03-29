const std = @import("std");
const posix = std.posix;

/// GDB/MI output record types.
pub const Record = union(enum) {
    /// Result record: "token^class,key=val,..."
    result: ResultRecord,
    /// Exec async: "*stopped,..." or "*running,..."
    exec_async: AsyncRecord,
    /// Notify async: "=thread-group-added,..."
    notify_async: AsyncRecord,
    /// Console stream: ~"text"
    console: []const u8,
    /// Target stream: @"text"
    target: []const u8,
    /// Log stream: &"text"
    log: []const u8,
    /// The (gdb) prompt — signals end of response batch.
    prompt,
};

pub const ResultRecord = struct {
    token: ?u32,
    class: ResultClass,
    body: []const u8, // raw key=value pairs after the class
};

pub const ResultClass = enum {
    done,
    running,
    connected,
    @"error",
    exit,
    unknown,
};

pub const AsyncRecord = struct {
    token: ?u32,
    class: []const u8, // "stopped", "running", "thread-group-added", etc.
    body: []const u8, // raw key=value pairs
};

/// Represents a stopped event from GDB.
pub const StoppedEvent = struct {
    reason: []const u8,
    file: []const u8,
    fullname: []const u8,
    line: u32,
    func: []const u8,
};

/// GDB/MI client. Manages the GDB subprocess and parses its output.
pub const GdbMi = struct {
    allocator: std.mem.Allocator,
    process: ?std.process.Child,
    stdin_fd: ?posix.fd_t,
    stdout_fd: ?posix.fd_t,
    next_token: u32,
    /// Line buffer for reading GDB output
    read_buf: [8192]u8,
    read_len: usize,

    pub fn init(allocator: std.mem.Allocator) GdbMi {
        return .{
            .allocator = allocator,
            .process = null,
            .stdin_fd = null,
            .stdout_fd = null,
            .next_token = 1,
            .read_buf = undefined,
            .read_len = 0,
        };
    }

    /// Launch GDB in MI mode on the given executable.
    pub fn start(self: *GdbMi, exe_path: []const u8, cwd: ?[]const u8) !void {
        var child = std.process.Child.init(
            &.{ "gdb", "--interpreter=mi3", "--quiet", exe_path },
            self.allocator,
        );
        child.stdin_behavior = .Pipe;
        child.stdout_behavior = .Pipe;
        child.stderr_behavior = .Pipe;
        child.cwd = cwd;

        try child.spawn();

        self.stdin_fd = child.stdin.?.handle;
        self.stdout_fd = child.stdout.?.handle;
        self.process = child;

        // Set stdout to non-blocking for polling
        const current = try posix.fcntl(self.stdout_fd.?, 3, 0); // F_GETFL
        _ = try posix.fcntl(self.stdout_fd.?, 4, current | 0x800); // F_SETFL | O_NONBLOCK

        // Read and discard the startup banner (everything up to first prompt)
        self.drainUntilPrompt();
    }

    /// Stop GDB.
    pub fn stop(self: *GdbMi) void {
        if (self.process) |*proc| {
            // Send quit command
            self.sendRaw("-gdb-exit\n") catch {};
            _ = proc.wait() catch {};
            self.process = null;
            self.stdin_fd = null;
            self.stdout_fd = null;
        }
    }

    pub fn deinit(self: *GdbMi) void {
        self.stop();
    }

    /// Send a MI command and return its token for matching.
    pub fn sendCommand(self: *GdbMi, cmd: []const u8) !u32 {
        const token = self.next_token;
        self.next_token += 1;

        var buf: [1024]u8 = undefined;
        const msg = std.fmt.bufPrint(&buf, "{d}{s}\n", .{ token, cmd }) catch return error.CommandTooLong;
        try self.sendRaw(msg);
        return token;
    }

    fn sendRaw(self: *GdbMi, data: []const u8) !void {
        const fd = self.stdin_fd orelse return error.NotConnected;
        var written: usize = 0;
        while (written < data.len) {
            written += posix.write(fd, data[written..]) catch return error.WriteFailed;
        }
    }

    /// Poll for available GDB output. Non-blocking.
    /// Returns parsed records, or empty slice if nothing available.
    pub fn poll(self: *GdbMi, records: *std.ArrayList(Record)) !void {
        const fd = self.stdout_fd orelse return;

        // Read available bytes
        const n = posix.read(fd, self.read_buf[self.read_len..]) catch |err| switch (err) {
            error.WouldBlock => return,
            else => return,
        };
        if (n == 0) return;
        self.read_len += n;

        // Parse complete lines
        while (self.findLine()) |line_info| {
            const line = self.read_buf[0..line_info.end];
            if (parseLine(line)) |record| {
                try records.append(record);
            }
            // Remove parsed line from buffer
            const after = line_info.end + line_info.nl_len;
            if (after < self.read_len) {
                std.mem.copyForwards(u8, self.read_buf[0..self.read_len - after], self.read_buf[after..self.read_len]);
            }
            self.read_len -= after;
        }
    }

    fn drainUntilPrompt(self: *GdbMi) void {
        const fd = self.stdout_fd orelse return;
        // Temporarily make blocking for startup
        const current = posix.fcntl(fd, 3, 0) catch return;
        _ = posix.fcntl(fd, 4, current & ~@as(usize, 0x800)) catch return; // clear O_NONBLOCK

        var buf: [4096]u8 = undefined;
        while (true) {
            const n = posix.read(fd, &buf) catch break;
            if (n == 0) break;
            // Check if we got the prompt
            if (std.mem.indexOf(u8, buf[0..n], "(gdb)") != null) break;
        }

        // Restore non-blocking
        _ = posix.fcntl(fd, 4, current | 0x800) catch {};
    }

    const LineInfo = struct { end: usize, nl_len: usize };

    fn findLine(self: *const GdbMi) ?LineInfo {
        for (0..self.read_len) |i| {
            if (self.read_buf[i] == '\n') {
                const end = if (i > 0 and self.read_buf[i - 1] == '\r') i - 1 else i;
                return .{ .end = end, .nl_len = self.read_len - end - (self.read_len - i - 1) };
            }
        }
        return null;
    }

    // ---- Convenience commands ----

    pub fn execRun(self: *GdbMi) !u32 {
        return self.sendCommand("-exec-run");
    }

    pub fn execContinue(self: *GdbMi) !u32 {
        return self.sendCommand("-exec-continue");
    }

    pub fn execNext(self: *GdbMi) !u32 {
        return self.sendCommand("-exec-next");
    }

    pub fn execStep(self: *GdbMi) !u32 {
        return self.sendCommand("-exec-step");
    }

    pub fn execFinish(self: *GdbMi) !u32 {
        return self.sendCommand("-exec-finish");
    }

    pub fn execInterrupt(self: *GdbMi) !u32 {
        return self.sendCommand("-exec-interrupt");
    }

    pub fn execKill(self: *GdbMi) !u32 {
        return self.sendCommand("-exec-kill");
    }

    pub fn breakInsert(self: *GdbMi, location: []const u8) !u32 {
        var buf: [512]u8 = undefined;
        const cmd = std.fmt.bufPrint(&buf, "-break-insert {s}", .{location}) catch return error.CommandTooLong;
        return self.sendCommand(cmd);
    }

    pub fn breakInsertTemp(self: *GdbMi, location: []const u8) !u32 {
        var buf: [512]u8 = undefined;
        const cmd = std.fmt.bufPrint(&buf, "-break-insert -t {s}", .{location}) catch return error.CommandTooLong;
        return self.sendCommand(cmd);
    }

    pub fn breakDelete(self: *GdbMi, number: u32) !u32 {
        var buf: [64]u8 = undefined;
        const cmd = std.fmt.bufPrint(&buf, "-break-delete {d}", .{number}) catch return error.CommandTooLong;
        return self.sendCommand(cmd);
    }

    pub fn stackListFrames(self: *GdbMi) !u32 {
        return self.sendCommand("-stack-list-frames");
    }

    pub fn dataEvaluateExpression(self: *GdbMi, expr: []const u8) !u32 {
        var buf: [512]u8 = undefined;
        const cmd = std.fmt.bufPrint(&buf, "-data-evaluate-expression \"{s}\"", .{expr}) catch return error.CommandTooLong;
        return self.sendCommand(cmd);
    }

    pub fn varCreate(self: *GdbMi, name: []const u8, expr: []const u8) !u32 {
        var buf: [512]u8 = undefined;
        const cmd = std.fmt.bufPrint(&buf, "-var-create {s} * \"{s}\"", .{ name, expr }) catch return error.CommandTooLong;
        return self.sendCommand(cmd);
    }

    pub fn varUpdate(self: *GdbMi) !u32 {
        return self.sendCommand("-var-update *");
    }

    pub fn varDelete(self: *GdbMi, name: []const u8) !u32 {
        var buf: [256]u8 = undefined;
        const cmd = std.fmt.bufPrint(&buf, "-var-delete {s}", .{name}) catch return error.CommandTooLong;
        return self.sendCommand(cmd);
    }

    pub fn dataReadMemory(self: *GdbMi, addr: []const u8, count: u32) !u32 {
        var buf: [256]u8 = undefined;
        const cmd = std.fmt.bufPrint(&buf, "-data-read-memory-bytes {s} {d}", .{ addr, count }) catch return error.CommandTooLong;
        return self.sendCommand(cmd);
    }
};

// ---- MI Output Parser ----

/// Parse a single line of GDB/MI output into a Record.
pub fn parseLine(line: []const u8) ?Record {
    if (line.len == 0) return null;

    // Check for prompt
    if (std.mem.eql(u8, line, "(gdb)") or std.mem.startsWith(u8, line, "(gdb)"))
        return .prompt;

    // Parse token prefix (digits)
    var pos: usize = 0;
    while (pos < line.len and line[pos] >= '0' and line[pos] <= '9') : (pos += 1) {}
    const token: ?u32 = if (pos > 0)
        std.fmt.parseInt(u32, line[0..pos], 10) catch null
    else
        null;

    if (pos >= line.len) return null;

    const sigil = line[pos];
    const rest = line[pos + 1 ..];

    return switch (sigil) {
        '^' => blk: {
            const class_end = std.mem.indexOfScalar(u8, rest, ',') orelse rest.len;
            break :blk .{ .result = .{
                .token = token,
                .class = parseResultClass(rest[0..class_end]),
                .body = if (class_end < rest.len) rest[class_end + 1 ..] else "",
            } };
        },
        '*' => .{ .exec_async = .{
            .token = token,
            .class = blk: {
                const end = std.mem.indexOfScalar(u8, rest, ',') orelse rest.len;
                break :blk rest[0..end];
            },
            .body = blk: {
                const end = std.mem.indexOfScalar(u8, rest, ',') orelse rest.len;
                break :blk if (end < rest.len) rest[end + 1 ..] else "";
            },
        } },
        '=' => .{ .notify_async = .{
            .token = token,
            .class = blk: {
                const end = std.mem.indexOfScalar(u8, rest, ',') orelse rest.len;
                break :blk rest[0..end];
            },
            .body = blk: {
                const end = std.mem.indexOfScalar(u8, rest, ',') orelse rest.len;
                break :blk if (end < rest.len) rest[end + 1 ..] else "";
            },
        } },
        '~' => .{ .console = extractCString(rest) },
        '@' => .{ .target = extractCString(rest) },
        '&' => .{ .log = extractCString(rest) },
        else => null,
    };
}

fn parseResultClass(s: []const u8) ResultClass {
    if (std.mem.eql(u8, s, "done")) return .done;
    if (std.mem.eql(u8, s, "running")) return .running;
    if (std.mem.eql(u8, s, "connected")) return .connected;
    if (std.mem.eql(u8, s, "error")) return .@"error";
    if (std.mem.eql(u8, s, "exit")) return .exit;
    return .unknown;
}

/// Extract content from a C-style quoted string: "content" → content
/// Does basic unescaping of \n, \t, \\, \"
fn extractCString(s: []const u8) []const u8 {
    if (s.len < 2 or s[0] != '"') return s;
    // Find closing quote (skip escaped quotes)
    var end: usize = 1;
    while (end < s.len) {
        if (s[end] == '\\' and end + 1 < s.len) {
            end += 2;
            continue;
        }
        if (s[end] == '"') break;
        end += 1;
    }
    return s[1..end];
}

/// Extract a named value from MI body text.
/// e.g., extractValue("reason=\"breakpoint-hit\",bkptno=\"1\"", "reason") → "breakpoint-hit"
pub fn extractValue(body: []const u8, key: []const u8) ?[]const u8 {
    // Search for key="
    var search_buf: [128]u8 = undefined;
    const needle = std.fmt.bufPrint(&search_buf, "{s}=\"", .{key}) catch return null;

    const start = std.mem.indexOf(u8, body, needle) orelse return null;
    const val_start = start + needle.len;

    // Find closing quote
    var pos = val_start;
    while (pos < body.len) {
        if (body[pos] == '\\' and pos + 1 < body.len) {
            pos += 2;
            continue;
        }
        if (body[pos] == '"') break;
        pos += 1;
    }
    return body[val_start..pos];
}

/// Parse a *stopped async record into a StoppedEvent.
pub fn parseStoppedEvent(body: []const u8) StoppedEvent {
    return .{
        .reason = extractValue(body, "reason") orelse "",
        .file = extractValue(body, "file") orelse "",
        .fullname = extractValue(body, "fullname") orelse "",
        .line = if (extractValue(body, "line")) |l|
            std.fmt.parseInt(u32, l, 10) catch 0
        else
            0,
        .func = extractValue(body, "func") orelse "",
    };
}

// ---- Tests ----

pub const max_stack_frames = 64;

pub const StackFrameInfo = struct {
    level: u32,
    func: []const u8,
    file: []const u8,
    fullname: []const u8,
    line: u32,
};

/// Parse the result body of `-stack-list-frames`.
/// Format: `stack=[frame={level="0",func="main",file="x.zig",line="42"},...]`
pub fn parseStackFrames(body: []const u8, out: *[max_stack_frames]StackFrameInfo) u32 {
    var count: u32 = 0;

    // Find each frame={...} block
    var pos: usize = 0;
    while (pos < body.len and count < max_stack_frames) {
        const frame_start = std.mem.indexOf(u8, body[pos..], "frame={") orelse break;
        const abs_start = pos + frame_start + "frame={".len;
        const frame_end = std.mem.indexOfScalarPos(u8, body, abs_start, '}') orelse break;
        const frame_body = body[abs_start..frame_end];

        out[count] = .{
            .level = if (extractValue(frame_body, "level")) |l|
                std.fmt.parseInt(u32, l, 10) catch 0
            else
                count,
            .func = extractValue(frame_body, "func") orelse "",
            .file = extractValue(frame_body, "file") orelse "",
            .fullname = extractValue(frame_body, "fullname") orelse "",
            .line = if (extractValue(frame_body, "line")) |l|
                std.fmt.parseInt(u32, l, 10) catch 0
            else
                0,
        };
        count += 1;
        pos = frame_end + 1;
    }

    return count;
}

test "parseLine result record" {
    const r = parseLine("42^done,value=\"123\"") orelse return error.ParseFailed;
    switch (r) {
        .result => |res| {
            try std.testing.expectEqual(@as(?u32, 42), res.token);
            try std.testing.expectEqual(ResultClass.done, res.class);
            try std.testing.expectEqualStrings("value=\"123\"", res.body);
        },
        else => return error.WrongRecordType,
    }
}

test "parseLine exec async stopped" {
    const r = parseLine("*stopped,reason=\"breakpoint-hit\",bkptno=\"1\",frame={file=\"main.zig\",line=\"25\"}") orelse return error.ParseFailed;
    switch (r) {
        .exec_async => |a| {
            try std.testing.expectEqualStrings("stopped", a.class);
            try std.testing.expect(a.body.len > 0);
        },
        else => return error.WrongRecordType,
    }
}

test "parseLine console stream" {
    const r = parseLine("~\"Hello world\\n\"") orelse return error.ParseFailed;
    switch (r) {
        .console => |s| try std.testing.expectEqualStrings("Hello world\\n", s),
        else => return error.WrongRecordType,
    }
}

test "parseLine prompt" {
    const r = parseLine("(gdb)") orelse return error.ParseFailed;
    switch (r) {
        .prompt => {},
        else => return error.WrongRecordType,
    }
}

test "extractValue" {
    const body = "reason=\"breakpoint-hit\",bkptno=\"1\",frame={addr=\"0x1234\"}";
    try std.testing.expectEqualStrings("breakpoint-hit", extractValue(body, "reason").?);
    try std.testing.expectEqualStrings("1", extractValue(body, "bkptno").?);
    try std.testing.expect(extractValue(body, "nonexistent") == null);
}

test "parseStoppedEvent" {
    const body = "reason=\"end-stepping-range\",frame={addr=\"0x1234\",func=\"main\",args=[],file=\"main.zig\",fullname=\"/home/user/main.zig\",line=\"42\"},thread-id=\"1\"";
    const ev = parseStoppedEvent(body);
    try std.testing.expectEqualStrings("end-stepping-range", ev.reason);
    try std.testing.expectEqualStrings("main.zig", ev.file);
    try std.testing.expectEqual(@as(u32, 42), ev.line);
    try std.testing.expectEqualStrings("main", ev.func);
}

test "parseStackFrames" {
    const body = "stack=[frame={level=\"0\",addr=\"0x1234\",func=\"inner\",file=\"main.zig\",fullname=\"/home/user/main.zig\",line=\"10\"},frame={level=\"1\",addr=\"0x5678\",func=\"main\",file=\"main.zig\",fullname=\"/home/user/main.zig\",line=\"42\"}]";
    var frames: [max_stack_frames]StackFrameInfo = undefined;
    const count = parseStackFrames(body, &frames);

    try std.testing.expectEqual(@as(u32, 2), count);
    try std.testing.expectEqualStrings("inner", frames[0].func);
    try std.testing.expectEqual(@as(u32, 10), frames[0].line);
    try std.testing.expectEqualStrings("main", frames[1].func);
    try std.testing.expectEqual(@as(u32, 42), frames[1].line);
}
