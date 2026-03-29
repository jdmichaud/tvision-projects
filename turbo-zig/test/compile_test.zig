const std = @import("std");
const Project = @import("project").Project;
const compile = @import("compile");

test "findRoot detects hello_project" {
    const allocator = std.testing.allocator;

    const root = Project.findRoot(allocator, "test/fixtures/hello_project/src/main.zig") orelse
        return error.ProjectNotFound;
    defer allocator.free(root);

    try std.testing.expect(std.mem.endsWith(u8, root, "hello_project"));
}

test "open project without eager discovery" {
    const allocator = std.testing.allocator;

    var proj = try Project.open(allocator, "test/fixtures/hello_project");
    defer proj.deinit();

    // Project opens without discovering build graph (lazy)
    try std.testing.expectEqual(@as(usize, 0), proj.steps.len);
    try std.testing.expectEqual(@as(usize, 0), proj.compile_steps.len);
    try std.testing.expectEqualStrings("test/fixtures/hello_project", proj.root_dir);
}

test "compile hello_project succeeds" {
    const allocator = std.testing.allocator;

    var proj = try Project.open(allocator, "test/fixtures/hello_project");
    defer proj.deinit();

    var result = try compile.buildHeadless(allocator, &proj);
    defer result.deinit();

    try std.testing.expect(result.success);
    try std.testing.expectEqual(@as(usize, 0), result.errors.len);
}

test "compile detects errors in broken project" {
    const allocator = std.testing.allocator;

    const tmp_dir = "test/fixtures/broken_project";
    try std.fs.cwd().makePath(tmp_dir ++ "/src");
    {
        const f = try std.fs.cwd().createFile(tmp_dir ++ "/src/main.zig", .{});
        defer f.close();
        try f.writeAll("pub fn main() void { this_is_broken; }\n");
    }
    try std.fs.cwd().copyFile("test/fixtures/hello_project/build.zig", std.fs.cwd(), tmp_dir ++ "/build.zig", .{});
    try std.fs.cwd().copyFile("test/fixtures/hello_project/build.zig.zon", std.fs.cwd(), tmp_dir ++ "/build.zig.zon", .{});
    defer std.fs.cwd().deleteTree(tmp_dir) catch {};

    var proj = try Project.open(allocator, tmp_dir);
    defer proj.deinit();

    var result = try compile.buildHeadless(allocator, &proj);
    defer result.deinit();

    try std.testing.expect(!result.success);
    try std.testing.expect(result.stderr.len > 0);
}
