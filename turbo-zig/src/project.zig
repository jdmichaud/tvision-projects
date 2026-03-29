const std = @import("std");

/// A Zig project rooted at a directory containing build.zig.
pub const Project = struct {
    allocator: std.mem.Allocator,
    /// Absolute path to the project root (directory containing build.zig).
    root_dir: []const u8,
    /// Path to the zig executable.
    zig_exe: []const u8,
    /// Path to the custom build runner source file.
    build_runner_path: []const u8,
    /// Named build steps discovered from the build graph.
    steps: []Step,
    /// Compile steps (artifacts) discovered from the build graph.
    compile_steps: []CompileStep,
    /// Build options declared by the project.
    declared_options: []BuildOption,
    /// Command-line parameters passed to the program on Run.
    parameters: []const u8,
    /// -D options to pass to zig build.
    build_options: std.ArrayList([]const u8),
    /// Raw JSON from the last build runner invocation.
    raw_json: []const u8,
    /// Parsed JSON data (owns allocated strings within steps/compile_steps/declared_options).
    parsed_json: ?std.json.Parsed(BuildGraph) = null,

    pub const Step = struct {
        name: []const u8,
        description: []const u8,
    };

    pub const CompileStep = struct {
        name: []const u8,
        kind: []const u8,
        root_source_file: ?[]const u8,
        target: []const u8,
        optimize: []const u8,
        system_libs: []const []const u8,
        c_source_files: []const []const u8,
        imports: []const []const u8,
    };

    pub const BuildOption = struct {
        name: []const u8,
        type_id: []const u8,
        description: []const u8,
    };

    /// Find the project root by walking up from `start_path` looking for build.zig.
    pub fn findRoot(allocator: std.mem.Allocator, start_path: []const u8) ?[]const u8 {
        var dir = std.fs.path.dirname(start_path) orelse return null;
        while (true) {
            const build_path = std.fs.path.join(allocator, &.{ dir, "build.zig" }) catch return null;
            defer allocator.free(build_path);
            std.fs.cwd().access(build_path, .{}) catch {
                const parent = std.fs.path.dirname(dir) orelse return null;
                if (std.mem.eql(u8, parent, dir)) return null;
                dir = parent;
                continue;
            };
            return allocator.dupe(u8, dir) catch null;
        }
    }

    /// Open a project at the given root directory.
    pub fn open(allocator: std.mem.Allocator, root_dir: []const u8) !Project {
        return Project{
            .allocator = allocator,
            .root_dir = try allocator.dupe(u8, root_dir),
            .zig_exe = try findZig(allocator),
            .build_runner_path = try findBuildRunner(allocator),
            .steps = &.{},
            .compile_steps = &.{},
            .declared_options = &.{},
            .parameters = "",
            .build_options = std.ArrayList([]const u8).init(allocator),
            .raw_json = "",
            .parsed_json = null,
        };
        // Note: discoverBuildGraph is called lazily on first compile,
        // not here, to avoid blocking the tvision event loop.
    }

    pub fn deinit(self: *Project) void {
        self.allocator.free(self.root_dir);
        self.allocator.free(self.zig_exe);
        self.allocator.free(self.build_runner_path);
        self.freeGraphData();
        for (self.build_options.items) |opt| {
            self.allocator.free(opt);
        }
        self.build_options.deinit();
        if (self.parameters.len > 0) {
            self.allocator.free(self.parameters);
        }
    }

    fn freeGraphData(self: *Project) void {
        if (self.parsed_json) |*p| {
            p.deinit();
            self.parsed_json = null;
        }
        if (self.steps.len > 0) self.allocator.free(self.steps);
        if (self.compile_steps.len > 0) self.allocator.free(self.compile_steps);
        if (self.declared_options.len > 0) self.allocator.free(self.declared_options);
        if (self.raw_json.len > 0) self.allocator.free(self.raw_json);
        self.steps = &.{};
        self.compile_steps = &.{};
        self.declared_options = &.{};
        self.raw_json = "";
    }

    /// Discover build graph by running the custom build runner.
    /// This blocks briefly — call from within a modal dialog context
    /// (e.g., the compile dialog) rather than from the main event loop.
    pub fn discoverBuildGraph(self: *Project) !void {
        self.freeGraphData();

        var argv = std.ArrayList([]const u8).init(self.allocator);
        defer argv.deinit();
        try argv.append(self.zig_exe);
        try argv.append("build");
        try argv.append("--color");
        try argv.append("off");
        try argv.append("--build-runner");
        try argv.append(self.build_runner_path);
        for (self.build_options.items) |opt| {
            try argv.append(opt);
        }

        var child = std.process.Child.init(argv.items, self.allocator);
        child.cwd = self.root_dir;
        child.stdin_behavior = .Ignore;
        child.stdout_behavior = .Pipe;
        child.stderr_behavior = .Pipe;

        try child.spawn();

        var stdout_buf: std.ArrayListUnmanaged(u8) = .{};
        var stderr_buf: std.ArrayListUnmanaged(u8) = .{};
        child.collectOutput(self.allocator, &stdout_buf, &stderr_buf, 4 * 1024 * 1024) catch return;
        _ = child.wait() catch return;

        if (stderr_buf.items.len > 0) self.allocator.free(stderr_buf.items);
        const stdout = stdout_buf.items;
        if (stdout.len == 0) return;
        self.raw_json = stdout;

        self.parseGraphJson() catch {
            // If parsing fails, keep the raw JSON for debugging
            self.steps = &.{};
            self.compile_steps = &.{};
            self.declared_options = &.{};
        };
    }

    fn parseGraphJson(self: *Project) !void {
        self.parsed_json = try std.json.parseFromSlice(BuildGraph, self.allocator, self.raw_json, .{
            .ignore_unknown_fields = true,
            .allocate = .alloc_always,
        });
        const graph = self.parsed_json.?.value;

        // Steps
        var steps = try std.ArrayList(Step).initCapacity(self.allocator, graph.steps.len);
        for (graph.steps) |s| {
            try steps.append(.{ .name = s.name, .description = s.description });
        }
        self.steps = try steps.toOwnedSlice();

        // Compile steps
        var cs_list = try std.ArrayList(CompileStep).initCapacity(self.allocator, graph.compile_steps.len);
        for (graph.compile_steps) |cs| {
            try cs_list.append(.{
                .name = cs.name,
                .kind = cs.kind,
                .root_source_file = cs.root_source_file,
                .target = cs.target,
                .optimize = cs.optimize,
                .system_libs = cs.system_libs,
                .c_source_files = cs.c_source_files,
                .imports = cs.imports,
            });
        }
        self.compile_steps = try cs_list.toOwnedSlice();

        // Options
        var opts = try std.ArrayList(BuildOption).initCapacity(self.allocator, graph.options.len);
        for (graph.options) |o| {
            try opts.append(.{ .name = o.name, .type_id = o.type, .description = o.description });
        }
        self.declared_options = try opts.toOwnedSlice();
    }

    // JSON schema matching the custom build runner output
    const BuildGraph = struct {
        steps: []const JsonStep = &.{},
        compile_steps: []const JsonCompileStep = &.{},
        options: []const JsonOption = &.{},
    };
    const JsonStep = struct {
        name: []const u8 = "",
        description: []const u8 = "",
    };
    const JsonCompileStep = struct {
        name: []const u8 = "",
        kind: []const u8 = "",
        root_source_file: ?[]const u8 = null,
        target: []const u8 = "native",
        optimize: []const u8 = "Debug",
        system_libs: []const []const u8 = &.{},
        c_source_files: []const []const u8 = &.{},
        imports: []const []const u8 = &.{},
    };
    const JsonOption = struct {
        name: []const u8 = "",
        type: []const u8 = "",
        description: []const u8 = "",
    };
};

/// Find the zig executable. Checks ZIG_EXE env, then ~/.zvm/bin/zig, then PATH.
fn findZig(allocator: std.mem.Allocator) ![]const u8 {
    if (std.process.getEnvVarOwned(allocator, "ZIG_EXE")) |path| {
        return path;
    } else |_| {}

    if (std.process.getEnvVarOwned(allocator, "HOME")) |home| {
        defer allocator.free(home);
        const zvm_path = try std.fs.path.join(allocator, &.{ home, ".zvm/bin/zig" });
        std.fs.cwd().access(zvm_path, .{}) catch {
            allocator.free(zvm_path);
            return try allocator.dupe(u8, "zig");
        };
        return zvm_path;
    } else |_| {}

    return try allocator.dupe(u8, "zig");
}

const build_config = @import("build_config");

/// Get the path to the custom build runner source file (embedded at build time).
fn findBuildRunner(allocator: std.mem.Allocator) ![]const u8 {
    // Allow override via environment variable
    if (std.process.getEnvVarOwned(allocator, "TURBO_ZIG_BUILD_RUNNER")) |path| {
        return path;
    } else |_| {}

    return try allocator.dupe(u8, build_config.build_runner_path);
}

test "findRoot" {
    const allocator = std.testing.allocator;
    const root = Project.findRoot(allocator, "src/main.zig");
    if (root) |r| {
        defer allocator.free(r);
        const build_path = try std.fs.path.join(allocator, &.{ r, "build.zig" });
        defer allocator.free(build_path);
        try std.fs.cwd().access(build_path, .{});
    }
}
