const std = @import("std");

pub const Match = struct {
    file: []const u8,
    line: u32,
    signature: []const u8,
};

/// Search for a function/procedure definition in the project.
/// Uses grep to find `fn <name>` patterns in .zig files.
pub fn findProcedure(allocator: std.mem.Allocator, project_root: []const u8, name: []const u8) ![]Match {
    // Try grep first, fall back to manual search
    return grepSearch(allocator, project_root, name) catch
        manualSearch(allocator, project_root, name);
}

fn grepSearch(allocator: std.mem.Allocator, project_root: []const u8, name: []const u8) ![]Match {
    var pattern_buf: [256]u8 = undefined;
    const pattern = std.fmt.bufPrint(&pattern_buf, "\\bfn {s}\\b", .{name}) catch return error.PatternTooLong;

    var child = std.process.Child.init(
        &.{ "grep", "-rn", pattern, "--include=*.zig", project_root },
        allocator,
    );
    child.stdout_behavior = .Pipe;
    child.stderr_behavior = .Pipe;

    try child.spawn();
    const stdout = child.stdout.?.reader().readAllAlloc(allocator, 1024 * 1024) catch "";
    defer allocator.free(stdout);
    _ = child.wait() catch {};

    return parseGrepOutput(allocator, stdout);
}

fn manualSearch(allocator: std.mem.Allocator, project_root: []const u8, name: []const u8) ![]Match {
    var matches = std.ArrayList(Match).init(allocator);
    errdefer {
        for (matches.items) |m| {
            allocator.free(m.file);
            allocator.free(m.signature);
        }
        matches.deinit();
    }

    var dir = std.fs.cwd().openDir(project_root, .{ .iterate = true }) catch return matches.toOwnedSlice();
    defer dir.close();

    var walker = try dir.walk(allocator);
    defer walker.deinit();

    while (try walker.next()) |entry| {
        if (entry.kind != .file) continue;
        if (!std.mem.endsWith(u8, entry.path, ".zig")) continue;

        const full_path = try std.fs.path.join(allocator, &.{ project_root, entry.path });
        defer allocator.free(full_path);

        const file = dir.openFile(entry.path, .{}) catch continue;
        defer file.close();

        const content = file.readToEndAlloc(allocator, 4 * 1024 * 1024) catch continue;
        defer allocator.free(content);

        var line_num: u32 = 1;
        var lines = std.mem.splitScalar(u8, content, '\n');
        while (lines.next()) |line| {
            if (isFnDecl(line, name)) {
                try matches.append(.{
                    .file = try allocator.dupe(u8, full_path),
                    .line = line_num,
                    .signature = try allocator.dupe(u8, std.mem.trimRight(u8, line, " \t\r")),
                });
            }
            line_num += 1;
        }
    }

    return matches.toOwnedSlice();
}

fn isFnDecl(line: []const u8, name: []const u8) bool {
    const trimmed = std.mem.trimLeft(u8, line, " \t");
    // Match "fn <name>(" or "pub fn <name>("
    const prefix = if (std.mem.startsWith(u8, trimmed, "pub fn "))
        trimmed["pub fn ".len..]
    else if (std.mem.startsWith(u8, trimmed, "fn "))
        trimmed["fn ".len..]
    else
        return false;

    if (!std.mem.startsWith(u8, prefix, name)) return false;
    if (prefix.len <= name.len) return false;
    // Next char must be '(' or whitespace
    const next = prefix[name.len];
    return next == '(' or next == ' ' or next == '\t';
}

/// Parse grep output: "file:line:content"
pub fn parseGrepOutput(allocator: std.mem.Allocator, output: []const u8) ![]Match {
    var matches = std.ArrayList(Match).init(allocator);
    errdefer {
        for (matches.items) |m| {
            allocator.free(m.file);
            allocator.free(m.signature);
        }
        matches.deinit();
    }

    var lines = std.mem.splitScalar(u8, output, '\n');
    while (lines.next()) |line| {
        if (line.len == 0) continue;
        const colon1 = std.mem.indexOfScalar(u8, line, ':') orelse continue;
        const rest = line[colon1 + 1 ..];
        const colon2 = std.mem.indexOfScalar(u8, rest, ':') orelse continue;
        const line_num = std.fmt.parseInt(u32, rest[0..colon2], 10) catch continue;
        const content = rest[colon2 + 1 ..];

        try matches.append(.{
            .file = try allocator.dupe(u8, line[0..colon1]),
            .line = line_num,
            .signature = try allocator.dupe(u8, std.mem.trimRight(u8, content, " \t\r")),
        });
    }

    return matches.toOwnedSlice();
}

pub fn freeMatches(allocator: std.mem.Allocator, matches: []Match) void {
    for (matches) |m| {
        allocator.free(m.file);
        allocator.free(m.signature);
    }
    allocator.free(matches);
}

// ---- Tests ----

test "parseGrepOutput" {
    const allocator = std.testing.allocator;
    const output = "src/main.zig:42:pub fn doCompile() void {\nsrc/project.zig:100:fn findZig(allocator: std.mem.Allocator) ![]const u8 {\n";
    const matches = try parseGrepOutput(allocator, output);
    defer freeMatches(allocator, matches);

    try std.testing.expectEqual(@as(usize, 2), matches.len);
    try std.testing.expectEqualStrings("src/main.zig", matches[0].file);
    try std.testing.expectEqual(@as(u32, 42), matches[0].line);
    try std.testing.expectEqualStrings("src/project.zig", matches[1].file);
}

test "isFnDecl" {
    try std.testing.expect(isFnDecl("pub fn main() void {", "main"));
    try std.testing.expect(isFnDecl("fn helper(x: i32) i32 {", "helper"));
    try std.testing.expect(isFnDecl("    pub fn init() Self {", "init"));
    try std.testing.expect(!isFnDecl("// fn main is not a declaration", "main"));
    try std.testing.expect(!isFnDecl("pub fn mainLoop() void {", "main"));
}
