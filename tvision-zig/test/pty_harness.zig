// PTY Test Harness for tvision-zig
//
// Drives two TUI apps (C++ original and Zig port) through pseudo-terminals
// with identical input sequences, then compares their raw terminal output
// byte-by-byte at each checkpoint.
//
// Usage: pty_harness <script_file> <cpp_binary> <zig_binary>
//
// Script format:
//   wait <ms>           - wait for output to settle
//   key <name>          - send a key (alt-x, f3, escape, enter, a, etc.)
//   click <x> <y>       - left-click at terminal position (1-based)
//   rclick <x> <y>      - right-click
//   drag <x1> <y1> <x2> <y2> - drag from (x1,y1) to (x2,y2)
//   scroll-up <x> <y>   - scroll wheel up
//   scroll-down <x> <y> - scroll wheel down
//   type <text>         - type a string of characters
//   screenshot <label>  - capture and compare output; report diff if any
//   # comment           - ignored
//
// Exit code: 0 if all screenshots match, 1 if any differ.

const std = @import("std");
const posix = std.posix;

const COLS: u16 = 80;
const ROWS: u16 = 25;

// POSIX PTY functions not in Zig's std.c
extern "c" fn grantpt(fd: c_int) c_int;
extern "c" fn unlockpt(fd: c_int) c_int;
extern "c" fn ptsname(fd: c_int) ?[*:0]const u8;
extern "c" fn setsid() c_int;

// ---- PTY child process ----

const PtyChild = struct {
    master_fd: posix.fd_t,
    pid: posix.pid_t,

    fn spawn(binary: []const u8, allocator: std.mem.Allocator) !PtyChild {
        // openpty equivalent via posix_openpt
        const master_fd = try posix.open("/dev/ptmx", .{ .ACCMODE = .RDWR, .NOCTTY = true }, 0);
        errdefer posix.close(master_fd);

        // grantpt + unlockpt
        _ = grantpt(master_fd);
        _ = unlockpt(master_fd);

        // Get slave name
        const slave_name = ptsname(master_fd) orelse return error.PtsnameFailed;

        // Set terminal size
        const TIOCSWINSZ = 0x5414;
        var ws: extern struct { row: c_ushort, col: c_ushort, xpixel: c_ushort, ypixel: c_ushort } = .{
            .col = COLS,
            .row = ROWS,
            .xpixel = 0,
            .ypixel = 0,
        };
        _ = std.c.ioctl(master_fd, TIOCSWINSZ, @intFromPtr(&ws));

        const pid = try posix.fork();
        if (pid == 0) {
            // Child
            posix.close(master_fd);
            _ = setsid();

            const slave_fd = posix.open(std.mem.span(slave_name), .{ .ACCMODE = .RDWR }, 0) catch posix.exit(1);

            // Set as controlling terminal
            const TIOCSCTTY = 0x540E;
            _ = std.c.ioctl(slave_fd, TIOCSCTTY, @as(c_ulong, 0));

            posix.dup2(slave_fd, 0) catch posix.exit(1);
            posix.dup2(slave_fd, 1) catch posix.exit(1);
            posix.dup2(slave_fd, 2) catch posix.exit(1);
            if (slave_fd > 2) posix.close(slave_fd);

            // Set environment
            const env = [_:null]?[*:0]const u8{
                "TERM=xterm-256color",
                "COLUMNS=80",
                "LINES=25",
                "HOME=/tmp",
                "LANG=en_US.UTF-8",
                null,
            };

            const bin_z = allocator.dupeZ(u8, binary) catch posix.exit(1);
            const argv = [_:null]?[*:0]const u8{ bin_z, null };
            _ = std.c.execve(bin_z, &argv, &env);
            posix.exit(1);
        }

        return .{ .master_fd = master_fd, .pid = pid };
    }

    fn write(self: PtyChild, data: []const u8) !void {
        _ = try posix.write(self.master_fd, data);
    }

    fn readAvailable(self: PtyChild, buf: []u8, timeout_ms: u32) !usize {
        var fds = [_]posix.pollfd{.{
            .fd = self.master_fd,
            .events = posix.POLL.IN,
            .revents = 0,
        }};
        const ready = try posix.poll(&fds, @intCast(timeout_ms));
        if (ready == 0) return 0;
        if (fds[0].revents & posix.POLL.IN != 0) {
            return posix.read(self.master_fd, buf) catch |err| switch (err) {
                error.WouldBlock => return 0,
                else => return err,
            };
        }
        return 0;
    }

    fn drainOutput(self: PtyChild, timeout_ms: u32, allocator: std.mem.Allocator) ![]u8 {
        var output = std.ArrayList(u8).init(allocator);
        var buf: [4096]u8 = undefined;
        var remaining = timeout_ms;
        const step: u32 = 50;
        while (remaining > 0) {
            const n = try self.readAvailable(&buf, @min(step, remaining));
            if (n > 0) {
                try output.appendSlice(buf[0..n]);
                remaining = timeout_ms; // reset timeout on new data
            } else {
                if (remaining <= step) break;
                remaining -= step;
            }
        }
        return output.toOwnedSlice();
    }

    fn kill(self: PtyChild) void {
        _ = std.c.kill(self.pid, 9); // SIGKILL
        _ = posix.waitpid(self.pid, 0);
        posix.close(self.master_fd);
    }
};

// ---- Key encoding ----

fn encodeKey(name: []const u8) ?[]const u8 {
    const map = .{
        .{ "escape", "\x1b" },
        .{ "esc", "\x1b" },
        .{ "enter", "\r" },
        .{ "return", "\r" },
        .{ "tab", "\t" },
        .{ "backspace", "\x7f" },
        .{ "space", " " },
        .{ "up", "\x1b[A" },
        .{ "down", "\x1b[B" },
        .{ "right", "\x1b[C" },
        .{ "left", "\x1b[D" },
        .{ "home", "\x1b[H" },
        .{ "end", "\x1b[F" },
        .{ "insert", "\x1b[2~" },
        .{ "delete", "\x1b[3~" },
        .{ "pageup", "\x1b[5~" },
        .{ "pagedown", "\x1b[6~" },
        .{ "f1", "\x1bOP" },
        .{ "f2", "\x1bOQ" },
        .{ "f3", "\x1bOR" },
        .{ "f4", "\x1bOS" },
        .{ "f5", "\x1b[15~" },
        .{ "f6", "\x1b[17~" },
        .{ "f7", "\x1b[18~" },
        .{ "f8", "\x1b[19~" },
        .{ "f9", "\x1b[20~" },
        .{ "f10", "\x1b[21~" },
        .{ "alt-a", "\x1ba" },
        .{ "alt-b", "\x1bb" },
        .{ "alt-c", "\x1bc" },
        .{ "alt-d", "\x1bd" },
        .{ "alt-e", "\x1be" },
        .{ "alt-f", "\x1bf" },
        .{ "alt-g", "\x1bg" },
        .{ "alt-h", "\x1bh" },
        .{ "alt-i", "\x1bi" },
        .{ "alt-j", "\x1bj" },
        .{ "alt-k", "\x1bk" },
        .{ "alt-l", "\x1bl" },
        .{ "alt-m", "\x1bm" },
        .{ "alt-n", "\x1bn" },
        .{ "alt-o", "\x1bo" },
        .{ "alt-p", "\x1bp" },
        .{ "alt-q", "\x1bq" },
        .{ "alt-r", "\x1br" },
        .{ "alt-s", "\x1bs" },
        .{ "alt-t", "\x1bt" },
        .{ "alt-u", "\x1bu" },
        .{ "alt-v", "\x1bv" },
        .{ "alt-w", "\x1bw" },
        .{ "alt-x", "\x1bx" },
        .{ "alt-y", "\x1by" },
        .{ "alt-z", "\x1bz" },
        .{ "ctrl-a", "\x01" },
        .{ "ctrl-b", "\x02" },
        .{ "ctrl-c", "\x03" },
        .{ "ctrl-f5", "\x1b[15;5~" },
        .{ "alt-f3", "\x1b[1;3R" },
    };
    inline for (map) |entry| {
        if (std.mem.eql(u8, name, entry[0])) return entry[1];
    }
    // Single character
    if (name.len == 1) return name;
    return null;
}

// xterm SGR mouse encoding: \x1b[<btn;x;yM (press) or \x1b[<btn;x;ym (release)
fn encodeMousePress(x: u16, y: u16, button: u8) [20]u8 {
    var buf: [20]u8 = undefined;
    const len = (std.fmt.bufPrint(&buf, "\x1b[<{d};{d};{d}M", .{ button, x, y }) catch &buf).len;
    buf[len] = 0;
    return buf;
}

fn encodeMouseRelease(x: u16, y: u16, button: u8) [20]u8 {
    var buf: [20]u8 = undefined;
    const len = (std.fmt.bufPrint(&buf, "\x1b[<{d};{d};{d}m", .{ button, x, y }) catch &buf).len;
    buf[len] = 0;
    return buf;
}

const VtScreen = @import("vt_screen.zig").Screen;

// ---- Script execution ----

const TestResult = struct {
    label: []const u8,
    passed: bool,
    detail: []const u8, // empty if passed, diff description if failed
};

fn feedAndDrain(child: *PtyChild, screen: *VtScreen, timeout_ms: u32) !void {
    var buf: [4096]u8 = undefined;
    var remaining = timeout_ms;
    const step: u32 = 50;
    while (remaining > 0) {
        const n = try child.readAvailable(&buf, @min(step, remaining));
        if (n > 0) {
            screen.feed(buf[0..n]);
            remaining = timeout_ms; // reset on new data
        } else {
            if (remaining <= step) break;
            remaining -= step;
        }
    }
}

fn runScript(
    script_path: []const u8,
    cpp_binary: ?[]const u8,
    zig_binary: []const u8,
    allocator: std.mem.Allocator,
) ![]TestResult {
    const script_data = try std.fs.cwd().readFileAlloc(allocator, script_path, 1024 * 1024);
    defer allocator.free(script_data);

    // Dual-app mode (compare) or single-app mode (assert)
    const dual_mode = cpp_binary != null;

    var cpp: ?PtyChild = if (cpp_binary) |bin| try PtyChild.spawn(bin, allocator) else null;
    defer if (cpp) |*c| c.kill();
    var zig_child = try PtyChild.spawn(zig_binary, allocator);
    defer zig_child.kill();

    // VT screen buffers
    var cpp_screen = try VtScreen.init(allocator, COLS, ROWS);
    defer cpp_screen.deinit(allocator);
    var zig_screen = try VtScreen.init(allocator, COLS, ROWS);
    defer zig_screen.deinit(allocator);

    // Let apps initialize
    std.time.sleep(500 * std.time.ns_per_ms);

    // Drain initial output into screens
    if (cpp) |*c| try feedAndDrain(c, &cpp_screen, 500);
    try feedAndDrain(&zig_child, &zig_screen, 500);

    var results = std.ArrayList(TestResult).init(allocator);
    var lines = std.mem.splitScalar(u8, script_data, '\n');

    while (lines.next()) |raw_line| {
        const line = std.mem.trim(u8, raw_line, " \t\r");
        if (line.len == 0 or line[0] == '#') continue;

        // Find command and rest of line
        var parts = std.mem.tokenizeScalar(u8, line, ' ');
        const cmd = parts.next() orelse continue;

        if (std.mem.eql(u8, cmd, "wait")) {
            const ms_str = parts.next() orelse "200";
            const ms = std.fmt.parseInt(u32, ms_str, 10) catch 200;
            std.time.sleep(@as(u64, ms) * std.time.ns_per_ms);
            // Drain output into screens
            if (cpp) |*c| try feedAndDrain(c, &cpp_screen, ms);
            try feedAndDrain(&zig_child, &zig_screen, ms);
        } else if (std.mem.eql(u8, cmd, "key")) {
            const key_name = parts.next() orelse continue;
            if (encodeKey(key_name)) |bytes| {
                if (cpp) |*c| try c.write(bytes);
                try zig_child.write(bytes);
                std.time.sleep(50 * std.time.ns_per_ms);
                if (cpp) |*c| try feedAndDrain(c, &cpp_screen, 100);
                try feedAndDrain(&zig_child, &zig_screen, 100);
            }
        } else if (std.mem.eql(u8, cmd, "type")) {
            const rest = line[5..];
            if (cpp) |*c| try c.write(rest);
            try zig_child.write(rest);
            std.time.sleep(50 * std.time.ns_per_ms);
            if (cpp) |*c| try feedAndDrain(c, &cpp_screen, 100);
            try feedAndDrain(&zig_child, &zig_screen, 100);
        } else if (std.mem.eql(u8, cmd, "click") or std.mem.eql(u8, cmd, "rclick")) {
            const x_str = parts.next() orelse continue;
            const y_str = parts.next() orelse continue;
            const x = std.fmt.parseInt(u16, x_str, 10) catch continue;
            const y = std.fmt.parseInt(u16, y_str, 10) catch continue;
            const button: u8 = if (std.mem.eql(u8, cmd, "rclick")) 2 else 0;
            var press = encodeMousePress(x, y, button);
            var release = encodeMouseRelease(x, y, button);
            const press_slice = std.mem.sliceTo(&press, 0);
            const release_slice = std.mem.sliceTo(&release, 0);
            if (cpp) |*c| { try c.write(press_slice); try c.write(release_slice); }
            try zig_child.write(press_slice);
            try zig_child.write(release_slice);
            std.time.sleep(50 * std.time.ns_per_ms);
            if (cpp) |*c| try feedAndDrain(c, &cpp_screen, 100);
            try feedAndDrain(&zig_child, &zig_screen, 100);
        } else if (std.mem.eql(u8, cmd, "drag")) {
            const x1_str = parts.next() orelse continue;
            const y1_str = parts.next() orelse continue;
            const x2_str = parts.next() orelse continue;
            const y2_str = parts.next() orelse continue;
            const x1 = std.fmt.parseInt(u16, x1_str, 10) catch continue;
            const y1 = std.fmt.parseInt(u16, y1_str, 10) catch continue;
            const x2 = std.fmt.parseInt(u16, x2_str, 10) catch continue;
            const y2 = std.fmt.parseInt(u16, y2_str, 10) catch continue;
            var press = encodeMousePress(x1, y1, 0);
            var move = encodeMousePress(x2, y2, 32);
            var release = encodeMouseRelease(x2, y2, 0);
            if (cpp) |*c| { try c.write(std.mem.sliceTo(&press, 0)); try c.write(std.mem.sliceTo(&move, 0)); try c.write(std.mem.sliceTo(&release, 0)); }
            try zig_child.write(std.mem.sliceTo(&press, 0));
            try zig_child.write(std.mem.sliceTo(&move, 0));
            try zig_child.write(std.mem.sliceTo(&release, 0));
            std.time.sleep(50 * std.time.ns_per_ms);
            if (cpp) |*c| try feedAndDrain(c, &cpp_screen, 100);
            try feedAndDrain(&zig_child, &zig_screen, 100);
        } else if (std.mem.eql(u8, cmd, "scroll-up") or std.mem.eql(u8, cmd, "scroll-down")) {
            const x_str = parts.next() orelse continue;
            const y_str = parts.next() orelse continue;
            const x = std.fmt.parseInt(u16, x_str, 10) catch continue;
            const y = std.fmt.parseInt(u16, y_str, 10) catch continue;
            const button: u8 = if (std.mem.eql(u8, cmd, "scroll-up")) 64 else 65;
            var ev = encodeMousePress(x, y, button);
            if (cpp) |*c| try c.write(std.mem.sliceTo(&ev, 0));
            try zig_child.write(std.mem.sliceTo(&ev, 0));
            std.time.sleep(50 * std.time.ns_per_ms);
            if (cpp) |*c| try feedAndDrain(c, &cpp_screen, 100);
            try feedAndDrain(&zig_child, &zig_screen, 100);
        } else if (std.mem.eql(u8, cmd, "screenshot")) {
            const label = parts.next() orelse "unnamed";
            // Drain remaining output
            if (cpp) |*c| try feedAndDrain(c, &cpp_screen, 200);
            try feedAndDrain(&zig_child, &zig_screen, 200);

            if (dual_mode) {
                // Compare parsed screen buffers
                if (VtScreen.equals(&cpp_screen, &zig_screen)) {
                    try results.append(.{
                        .label = try allocator.dupe(u8, label),
                        .passed = true,
                        .detail = "",
                    });
                } else {
                    var detail_buf: [256]u8 = undefined;
                    const detail = if (VtScreen.firstDiff(&cpp_screen, &zig_screen)) |diff| blk: {
                        var row_buf_a: [256]u8 = undefined;
                        var row_buf_b: [256]u8 = undefined;
                        const row_a = cpp_screen.getRowText(diff.row, &row_buf_a);
                        const row_b = zig_screen.getRowText(diff.row, &row_buf_b);
                        break :blk std.fmt.bufPrint(&detail_buf, "row {d} col {d}\n    C++: {s}\n    Zig: {s}", .{
                            diff.row, diff.col, row_a, row_b,
                        }) catch "diff found";
                    } else "screens differ (unknown)";
                    try results.append(.{
                        .label = try allocator.dupe(u8, label),
                        .passed = false,
                        .detail = try allocator.dupe(u8, detail),
                    });
                }
            } else {
                // Single-app mode: just record a checkpoint (always passes)
                try results.append(.{
                    .label = try allocator.dupe(u8, label),
                    .passed = true,
                    .detail = "",
                });
            }
        } else if (std.mem.eql(u8, cmd, "assert-text")) {
            // assert-text <row> <col> "expected text"
            const row_str = parts.next() orelse continue;
            const col_str = parts.next() orelse continue;
            const row = std.fmt.parseInt(u16, row_str, 10) catch continue;
            const col = std.fmt.parseInt(u16, col_str, 10) catch continue;
            // Rest of line is the expected text (after row and col)
            const text_start = std.mem.indexOf(u8, line, "\"") orelse continue;
            const text_end = std.mem.lastIndexOf(u8, line, "\"") orelse continue;
            if (text_end <= text_start) continue;
            const expected = line[text_start + 1 .. text_end];

            // Drain output first
            try feedAndDrain(&zig_child, &zig_screen, 100);

            // Read screen content at position
            var screen_buf: [256]u8 = undefined;
            const actual = zig_screen.getTextBuf(row, col, col + @as(u16, @intCast(expected.len)), &screen_buf);

            if (std.mem.eql(u8, actual, expected)) {
                var label_buf: [128]u8 = undefined;
                const label = std.fmt.bufPrint(&label_buf, "assert-text({d},{d})", .{ row, col }) catch "assert-text";
                try results.append(.{
                    .label = try allocator.dupe(u8, label),
                    .passed = true,
                    .detail = "",
                });
            } else {
                var label_buf: [128]u8 = undefined;
                const label = std.fmt.bufPrint(&label_buf, "assert-text({d},{d})", .{ row, col }) catch "assert-text";
                var detail_buf: [256]u8 = undefined;
                const detail = std.fmt.bufPrint(&detail_buf, "expected \"{s}\", got \"{s}\"", .{ expected, actual }) catch "mismatch";
                try results.append(.{
                    .label = try allocator.dupe(u8, label),
                    .passed = false,
                    .detail = try allocator.dupe(u8, detail),
                });
            }
        }
    }

    return results.toOwnedSlice();
}

// ---- Main ----

pub fn main() !void {
    const allocator = std.heap.page_allocator;

    const args = try std.process.argsAlloc(allocator);
    defer std.process.argsFree(allocator, args);

    if (args.len < 3) {
        const stderr = std.io.getStdErr().writer();
        try stderr.print("Usage:\n", .{});
        try stderr.print("  pty_harness <script> <cpp_binary> <zig_binary>  # compare mode\n", .{});
        try stderr.print("  pty_harness <script> <binary>                   # assert mode\n", .{});
        try stderr.print("\nScript commands:\n", .{});
        try stderr.print("  wait <ms>                      - wait for output\n", .{});
        try stderr.print("  key <name>                     - send key (alt-x, f3, escape, etc.)\n", .{});
        try stderr.print("  type <text>                    - type literal text\n", .{});
        try stderr.print("  click <x> <y>                  - left-click (1-based)\n", .{});
        try stderr.print("  rclick <x> <y>                 - right-click\n", .{});
        try stderr.print("  drag <x1> <y1> <x2> <y2>      - mouse drag\n", .{});
        try stderr.print("  scroll-up/down <x> <y>         - scroll wheel\n", .{});
        try stderr.print("  screenshot <label>             - compare screens (compare mode)\n", .{});
        try stderr.print("  assert-text <row> <col> \"text\" - check screen content (assert mode)\n", .{});
        try stderr.print("  # comment\n", .{});
        std.process.exit(1);
    }

    const script_path = args[1];
    const stdout = std.io.getStdOut().writer();

    if (args.len >= 4) {
        // Compare mode: two binaries
        const cpp_binary = args[2];
        const zig_binary = args[3];
        try stdout.print("PTY Harness (compare): {s}\n", .{script_path});
        try stdout.print("  C++: {s}\n", .{cpp_binary});
        try stdout.print("  Zig: {s}\n\n", .{zig_binary});

        const test_results = runScript(script_path, cpp_binary, zig_binary, allocator) catch |err| {
            try stdout.print("Error: {}\n", .{err});
            std.process.exit(1);
        };
        var pass: u32 = 0;
        var fail_count: u32 = 0;
        for (test_results) |r| {
            if (r.passed) {
                try stdout.print("  {s}: PASS\n", .{r.label});
                pass += 1;
            } else {
                try stdout.print("  {s}: FAIL\n    {s}\n", .{ r.label, r.detail });
                fail_count += 1;
            }
        }
        try stdout.print("\n{d} passed, {d} failed\n", .{ pass, fail_count });
        if (fail_count > 0) std.process.exit(1);
    } else {
        // Assert mode: single binary
        const binary = args[2];
        try stdout.print("PTY Harness (assert): {s}\n", .{script_path});
        try stdout.print("  App: {s}\n\n", .{binary});

        const test_results = runScript(script_path, null, binary, allocator) catch |err| {
            try stdout.print("Error: {}\n", .{err});
            std.process.exit(1);
        };
        var pass: u32 = 0;
        var fail_count: u32 = 0;
        for (test_results) |r| {
            if (r.passed) {
                try stdout.print("  {s}: PASS\n", .{r.label});
                pass += 1;
            } else {
                try stdout.print("  {s}: FAIL\n    {s}\n", .{ r.label, r.detail });
                fail_count += 1;
            }
        }
        try stdout.print("\n{d} passed, {d} failed\n", .{ pass, fail_count });
        if (fail_count > 0) std.process.exit(1);
    }
}
