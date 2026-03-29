const std = @import("std");

pub const Config = struct {
    build_options: []const []const u8 = &.{},
    parameters: []const u8 = "",
};

pub const BreakpointEntry = struct {
    file: []const u8,
    line: u32 = 0,
};

pub const Session = struct {
    breakpoints: []const BreakpointEntry = &.{},
    watches: []const []const u8 = &.{},
    open_files: []const []const u8 = &.{},
    last_active_file: ?[]const u8 = null,
};

pub const LoadResult = struct {
    config: Config,
    session: Session,
    config_parsed: ?std.json.Parsed(Config) = null,
    session_parsed: ?std.json.Parsed(Session) = null,

    pub fn deinit(self: *LoadResult) void {
        if (self.config_parsed) |*p| p.deinit();
        if (self.session_parsed) |*p| p.deinit();
    }
};

const config_dir_name = ".turbo-zig";
const config_file = "config.json";
const session_file = "session.json";

/// Load configuration and session from `<project_root>/.turbo-zig/`.
/// Returns defaults if files don't exist or are malformed.
pub fn load(allocator: std.mem.Allocator, project_root: []const u8) LoadResult {
    var result = LoadResult{
        .config = .{},
        .session = .{},
    };

    const config_path = std.fs.path.join(allocator, &.{ project_root, config_dir_name, config_file }) catch return result;
    defer allocator.free(config_path);
    const session_path = std.fs.path.join(allocator, &.{ project_root, config_dir_name, session_file }) catch return result;
    defer allocator.free(session_path);

    if (readFile(allocator, config_path)) |data| {
        if (std.json.parseFromSlice(Config, allocator, data, .{
            .ignore_unknown_fields = true,
            .allocate = .alloc_always,
        })) |parsed| {
            result.config = parsed.value;
            result.config_parsed = parsed;
        } else |_| {}
        allocator.free(data);
    }

    if (readFile(allocator, session_path)) |data| {
        if (std.json.parseFromSlice(Session, allocator, data, .{
            .ignore_unknown_fields = true,
            .allocate = .alloc_always,
        })) |parsed| {
            result.session = parsed.value;
            result.session_parsed = parsed;
        } else |_| {}
        allocator.free(data);
    }

    return result;
}

/// Save configuration and session to `<project_root>/.turbo-zig/`.
pub fn save(allocator: std.mem.Allocator, project_root: []const u8, config: Config, session: Session) !void {
    const dir_path = try std.fs.path.join(allocator, &.{ project_root, config_dir_name });
    defer allocator.free(dir_path);
    std.fs.cwd().makePath(dir_path) catch {};

    // Ensure .gitignore exists so the config dir is ignored by version control
    {
        const gitignore_path = try std.fs.path.join(allocator, &.{ dir_path, ".gitignore" });
        defer allocator.free(gitignore_path);
        std.fs.cwd().access(gitignore_path, .{}) catch {
            writeFile(gitignore_path, "# Turbo Zig IDE configuration — auto-generated\n*\n") catch {};
        };
    }

    // Write config.json
    {
        const path = try std.fs.path.join(allocator, &.{ dir_path, config_file });
        defer allocator.free(path);
        const json = try std.json.stringifyAlloc(allocator, config, .{ .whitespace = .indent_2 });
        defer allocator.free(json);
        try writeFile(path, json);
    }

    // Write session.json
    {
        const path = try std.fs.path.join(allocator, &.{ dir_path, session_file });
        defer allocator.free(path);
        const json = try std.json.stringifyAlloc(allocator, session, .{ .whitespace = .indent_2 });
        defer allocator.free(json);
        try writeFile(path, json);
    }
}

fn readFile(allocator: std.mem.Allocator, path: []const u8) ?[]const u8 {
    const file = std.fs.cwd().openFile(path, .{}) catch return null;
    defer file.close();
    return file.readToEndAlloc(allocator, 1024 * 1024) catch null;
}

fn writeFile(path: []const u8, data: []const u8) !void {
    const file = try std.fs.cwd().createFile(path, .{});
    defer file.close();
    try file.writeAll(data);
}

// ---- Tests ----

test "save and load roundtrip" {
    const allocator = std.testing.allocator;
    const tmp_dir = "/tmp/turbo-zig-config-test";
    std.fs.cwd().makePath(tmp_dir) catch {};
    defer std.fs.cwd().deleteTree(tmp_dir) catch {};

    const config = Config{
        .parameters = "arg1 arg2",
    };
    const session = Session{
        .breakpoints = &.{
            .{ .file = "src/main.zig", .line = 42 },
        },
        .watches = &.{"my_var"},
    };

    try save(allocator, tmp_dir, config, session);

    var result = load(allocator, tmp_dir);
    defer result.deinit();

    try std.testing.expectEqualStrings("arg1 arg2", result.config.parameters);
    try std.testing.expectEqual(@as(usize, 1), result.session.breakpoints.len);
    try std.testing.expectEqualStrings("src/main.zig", result.session.breakpoints[0].file);
    try std.testing.expectEqual(@as(u32, 42), result.session.breakpoints[0].line);
    try std.testing.expectEqual(@as(usize, 1), result.session.watches.len);
    try std.testing.expectEqualStrings("my_var", result.session.watches[0]);
}

test "load returns defaults for missing files" {
    const allocator = std.testing.allocator;
    var result = load(allocator, "/tmp/nonexistent-turbo-zig-test");
    defer result.deinit();

    try std.testing.expectEqualStrings("", result.config.parameters);
    try std.testing.expectEqual(@as(usize, 0), result.session.breakpoints.len);
}
