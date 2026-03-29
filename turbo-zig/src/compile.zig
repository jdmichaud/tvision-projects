const std = @import("std");
const posix = std.posix;
const tv = @import("tvision");
const Project = @import("project").Project;
const progress_mod = @import("progress");

pub const CompileResult = struct {
    allocator: std.mem.Allocator,
    success: bool,
    stderr: []const u8,
    errors: []const CompileError,

    pub fn deinit(self: *CompileResult) void {
        if (self.stderr.len > 0) self.allocator.free(self.stderr);
        for (self.errors) |err| {
            self.allocator.free(err.file);
            self.allocator.free(err.message);
        }
        if (self.errors.len > 0) self.allocator.free(self.errors);
    }
};

pub const CompileError = struct {
    file: []const u8,
    line: u32,
    column: u32,
    message: []const u8,
};

pub const ProgressCallback = *const fn (state: *const progress_mod.ProgressState) bool;

// ---- Active compilation state ----

var active_pid: ?posix.pid_t = null;
var active_pipe: ?progress_mod.ProgressPipe = null;
var active_stderr_fd: ?posix.fd_t = null;
var active_stderr_data: ?*std.ArrayList(u8) = null;
var active_exit_code: ?u32 = null;
var active_dialog: ?*anyopaque = null;
var active_done_notified: bool = false;

// Dialog fields updated in real-time
var field_status: ?*anyopaque = null;
var field_progress: ?*anyopaque = null;
var field_result: ?*anyopaque = null;

var done_ticks: u32 = 0;

/// Called from the app's idle callback.
pub fn pollCompilation() bool {
    const pid = active_pid orelse return false;

    if (active_done_notified) return false;

    var changed = false;

    // Drain stderr
    if (active_stderr_fd) |fd| {
        if (active_stderr_data) |data| {
            drainFd(fd, data);
        }
    }

    // Poll ZIG_PROGRESS and update status field
    if (active_pipe) |*pipe| {
        if (pipe.poll()) {
            changed = true;
            if (field_status) |st| {
                var buf: [46]u8 = undefined;
                if (pipe.state.currentTask()) |task| {
                    const name = task.nameSlice();
                    const agg = pipe.state.aggregate();
                    if (agg.total > 0) {
                        const text = std.fmt.bufPrint(&buf, "[{d}/{d}] {s}\x00", .{
                            agg.completed, agg.total, name[0..@min(name.len, 25)],
                        }) catch "Compiling...";
                        tv.StaticText.setText(st, @ptrCast(text.ptr));
                    } else if (name.len > 0) {
                        const text = std.fmt.bufPrint(&buf, "{s}\x00", .{
                            name[0..@min(name.len, 40)],
                        }) catch "Compiling...";
                        tv.StaticText.setText(st, @ptrCast(text.ptr));
                    }
                }
            }
        }
    }

    // Check if child exited
    if (active_exit_code == null) {
        const wait_result = posix.waitpid(pid, posix.W.NOHANG);
        if (wait_result.pid != 0) {
            active_exit_code = @as(u32, @bitCast(wait_result.status)) >> 8 & 0xFF;
            if (active_stderr_fd) |fd| {
                if (active_stderr_data) |data| {
                    drainFd(fd, data);
                }
            }
            // Update dialog fields
            if (field_status) |st| {
                tv.StaticText.setText(st, "Done.");
            }
            if (field_result) |st| {
                if (active_exit_code.? == 0) {
                    tv.StaticText.setText(st, "Compile successful: Press any key");
                } else {
                    tv.StaticText.setText(st, "Compile FAILED: Press any key");
                }
            }
            active_done_notified = true;
            changed = true;
        }
    }

    return changed;
}

/// Run `zig build` with a Turbo-Pascal-style progress dialog.
pub fn buildWithProgress(
    allocator: std.mem.Allocator,
    project: *const Project,
    extra_args: []const []const u8,
    on_progress: ?ProgressCallback,
) !CompileResult {
    _ = on_progress;

    // Spawn zig build
    var argv = std.ArrayList([]const u8).init(allocator);
    defer argv.deinit();
    try argv.append(project.zig_exe);
    try argv.append("build");
    try argv.append("--color");
    try argv.append("off");
    for (extra_args) |arg| try argv.append(arg);
    for (project.build_options.items) |opt| try argv.append(opt);

    var child = std.process.Child.init(argv.items, allocator);
    child.cwd = project.root_dir;
    child.stdin_behavior = .Ignore;
    child.stdout_behavior = .Ignore;
    child.stderr_behavior = .Ignore;

    try child.spawn();

    // Set up global state for idle polling
    active_pid = child.id;
    active_pipe = null;
    active_stderr_fd = null;
    active_stderr_data = null;
    active_exit_code = null;
    active_done_notified = false;

    // Build the main file name for display
    var main_file_buf: [40]u8 = undefined;
    const main_file = if (project.compile_steps.len > 0)
        if (project.compile_steps[0].root_source_file) |f|
            f
        else
            "build.zig"
    else
        "build.zig";
    const main_file_display = std.fmt.bufPrint(&main_file_buf, "Main file: {s}\x00", .{
        main_file[0..@min(main_file.len, 28)],
    }) catch "Main file: build.zig";

    // Turbo-Pascal-style compile dialog (centered)
    // Use Dialog with a Cancel button that only works after compilation.
    const dlg = tv.Dialog.init(tv.Rect.init(15, 6, 65, 17), "Compiling");

    // Row 2: Main file
    dlg.insert(tv.StaticText.init(tv.Rect.init(3, 2, 46, 3), @ptrCast(main_file_display.ptr)));
    // Row 3: Status (updated dynamically)
    const status_st = tv.StaticText.init(tv.Rect.init(3, 3, 46, 4), "Compiling...");
    dlg.insert(status_st);
    field_status = status_st;
    // Row 5: Progress info (updated dynamically)
    const progress_st = tv.StaticText.init(tv.Rect.init(3, 5, 46, 6), "");
    dlg.insert(progress_st);
    field_progress = progress_st;
    // Row 8: Result (shown after completion)
    const result_st = tv.StaticText.init(tv.Rect.init(3, 8, 46, 9), "");
    dlg.insert(result_st);
    field_result = result_st;
    // No button — user presses Escape to close the dialog (standard TDialog behavior).
    active_dialog = dlg.asView();

    // Modal dialog — tvision event loop drives idle() which calls pollCompilation().
    // When compilation finishes, pollCompilation sends cmCancel to close the dialog.
    _ = tv.desktop().execView(dlg.asView());
    dlg.destroy();

    // Cleanup
    const exit_code = active_exit_code orelse 1;
    const was_running = active_exit_code == null;
    active_pid = null;
    active_pipe = null;
    active_stderr_fd = null;
    active_stderr_data = null;
    active_dialog = null;
    active_exit_code = null;
    active_done_notified = false;
    done_ticks = 0;
    field_status = null;
    field_progress = null;
    field_result = null;

    if (was_running) {
        _ = posix.kill(child.id, posix.SIG.TERM) catch {};
        _ = posix.waitpid(child.id, 0);
    }

    const stderr = try allocator.dupe(u8, "");
    const success = exit_code == 0;
    const errors = if (!success) parseErrors(allocator, stderr) catch &.{} else &.{};

    return CompileResult{
        .allocator = allocator,
        .success = success,
        .stderr = stderr,
        .errors = errors,
    };
}

pub fn build(allocator: std.mem.Allocator, project: *const Project) !CompileResult {
    return buildWithProgress(allocator, project, &.{}, null);
}

pub fn buildStep(allocator: std.mem.Allocator, project: *const Project, step: []const u8) !CompileResult {
    return buildWithProgress(allocator, project, &.{step}, null);
}

/// Headless build for unit tests (no tvision).
pub fn buildHeadless(allocator: std.mem.Allocator, project: *const Project) !CompileResult {
    var argv = std.ArrayList([]const u8).init(allocator);
    defer argv.deinit();
    try argv.append(project.zig_exe);
    try argv.append("build");

    var child = std.process.Child.init(argv.items, allocator);
    child.cwd = project.root_dir;
    child.stdin_behavior = .Ignore;
    child.stdout_behavior = .Ignore;
    child.stderr_behavior = .Pipe;

    try child.spawn();
    const stderr = if (child.stderr) |stream|
        stream.reader().readAllAlloc(allocator, 4 * 1024 * 1024) catch try allocator.dupe(u8, "")
    else
        try allocator.dupe(u8, "");
    const term = child.wait() catch return CompileResult{
        .allocator = allocator, .success = false, .stderr = stderr, .errors = &.{},
    };
    const success = term.Exited == 0;
    const errors = if (!success) parseErrors(allocator, stderr) catch &.{} else &.{};
    return CompileResult{ .allocator = allocator, .success = success, .stderr = stderr, .errors = errors };
}

fn drainFd(fd: posix.fd_t, buf: *std.ArrayList(u8)) void {
    var tmp: [4096]u8 = undefined;
    while (true) {
        const n = posix.read(fd, &tmp) catch |err| switch (err) {
            error.WouldBlock => return,
            else => return,
        };
        if (n == 0) return;
        buf.appendSlice(tmp[0..n]) catch return;
    }
}

fn parseErrors(allocator: std.mem.Allocator, stderr: []const u8) ![]CompileError {
    var errors = std.ArrayList(CompileError).init(allocator);
    errdefer { for (errors.items) |err| { allocator.free(err.file); allocator.free(err.message); } errors.deinit(); }
    var lines = std.mem.splitScalar(u8, stderr, '\n');
    while (lines.next()) |line| { if (parseErrorLine(allocator, line)) |err| { try errors.append(err); } else |_| {} }
    return errors.toOwnedSlice();
}

fn parseErrorLine(allocator: std.mem.Allocator, line: []const u8) !CompileError {
    const first_colon = std.mem.indexOfScalar(u8, line, ':') orelse return error.NotAnError;
    if (first_colon == 1 and line.len > 2 and (line[2] == '\\' or line[2] == '/')) return error.NotAnError;
    const file = line[0..first_colon];
    const after_file = line[first_colon + 1 ..];
    const second_colon = std.mem.indexOfScalar(u8, after_file, ':') orelse return error.NotAnError;
    const line_num = std.fmt.parseInt(u32, after_file[0..second_colon], 10) catch return error.NotAnError;
    const after_line = after_file[second_colon + 1 ..];
    const third_colon = std.mem.indexOfScalar(u8, after_line, ':') orelse return error.NotAnError;
    const col_num = std.fmt.parseInt(u32, after_line[0..third_colon], 10) catch return error.NotAnError;
    const after_col = std.mem.trimLeft(u8, after_line[third_colon + 1 ..], " ");
    if (!std.mem.startsWith(u8, after_col, "error:")) return error.NotAnError;
    const message = std.mem.trimLeft(u8, after_col["error:".len..], " ");
    return CompileError{
        .file = try allocator.dupe(u8, file),
        .line = line_num, .column = col_num,
        .message = try allocator.dupe(u8, message),
    };
}

test "parseErrorLine" {
    const allocator = std.testing.allocator;
    const err = try parseErrorLine(allocator, "src/main.zig:42:5: error: expected ';'");
    defer { allocator.free(err.file); allocator.free(err.message); }
    try std.testing.expectEqualStrings("src/main.zig", err.file);
    try std.testing.expectEqual(@as(u32, 42), err.line);
    try std.testing.expectEqual(@as(u32, 5), err.column);
    try std.testing.expectEqualStrings("expected ';'", err.message);
}

test "parseErrors" {
    const allocator = std.testing.allocator;
    const stderr = "src/main.zig:10:5: error: unused variable\nsrc/main.zig:10:5: note: see declaration here\nsrc/other.zig:3:1: error: file not found\n";
    const errors = try parseErrors(allocator, stderr);
    defer { for (errors) |err| { allocator.free(err.file); allocator.free(err.message); } allocator.free(errors); }
    try std.testing.expectEqual(@as(usize, 2), errors.len);
}
