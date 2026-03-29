// Custom build runner for Turbo Zig.
//
// This file is compiled and executed by `zig build --build-runner <this_file>`.
// It evaluates the user's build.zig, walks the resulting build graph, and
// serializes it to JSON on stdout. It does NOT execute the build.
//
// The @import("@build") and @import("@dependencies") are wired in by the
// zig compiler parent process.

const std = @import("std");
const builtin = @import("builtin");
const mem = std.mem;
const process = std.process;
const Step = std.Build.Step;
const Compile = std.Build.Step.Compile;
const Module = std.Build.Module;

pub const root = @import("@build");
pub const dependencies = @import("@dependencies");

pub const std_options: std.Options = .{
    .side_channels_mitigations = .none,
    .http_disable_tls = true,
    .crypto_fork_safety = false,
};

pub fn main() !void {
    var single_threaded_arena = std.heap.ArenaAllocator.init(std.heap.page_allocator);
    defer single_threaded_arena.deinit();
    var thread_safe_arena: std.heap.ThreadSafeAllocator = .{
        .child_allocator = single_threaded_arena.allocator(),
    };
    const arena = thread_safe_arena.allocator();

    const args = try process.argsAlloc(arena);
    var arg_idx: usize = 1;

    const zig_exe = nextArg(args, &arg_idx) orelse fatal("missing zig compiler path");
    const zig_lib_dir = nextArg(args, &arg_idx) orelse fatal("missing zig lib directory path");
    const build_root = nextArg(args, &arg_idx) orelse fatal("missing build root directory path");
    const cache_root = nextArg(args, &arg_idx) orelse fatal("missing cache root directory path");
    const global_cache_root = nextArg(args, &arg_idx) orelse fatal("missing global cache root directory path");

    const zig_lib_directory: std.Build.Cache.Directory = .{
        .path = zig_lib_dir,
        .handle = try std.fs.cwd().openDir(zig_lib_dir, .{}),
    };
    const build_root_directory: std.Build.Cache.Directory = .{
        .path = build_root,
        .handle = try std.fs.cwd().openDir(build_root, .{}),
    };
    const local_cache_directory: std.Build.Cache.Directory = .{
        .path = cache_root,
        .handle = try std.fs.cwd().makeOpenPath(cache_root, .{}),
    };
    const global_cache_directory: std.Build.Cache.Directory = .{
        .path = global_cache_root,
        .handle = try std.fs.cwd().makeOpenPath(global_cache_root, .{}),
    };

    var graph: std.Build.Graph = .{
        .arena = arena,
        .cache = .{
            .gpa = arena,
            .manifest_dir = try local_cache_directory.handle.makeOpenPath("h", .{}),
        },
        .zig_exe = zig_exe,
        .env_map = try process.getEnvMap(arena),
        .global_cache_root = global_cache_directory,
        .zig_lib_directory = zig_lib_directory,
        .host = .{
            .query = .{},
            .result = try std.zig.system.resolveTargetQuery(.{}),
        },
    };

    graph.cache.addPrefix(.{ .path = null, .handle = std.fs.cwd() });
    graph.cache.addPrefix(build_root_directory);
    graph.cache.addPrefix(local_cache_directory);
    graph.cache.addPrefix(global_cache_directory);
    graph.cache.hash.addBytes(builtin.zig_version_string);

    const builder = try std.Build.create(
        &graph,
        build_root_directory,
        local_cache_directory,
        dependencies.root_deps,
    );

    // Skip -D options and other flags — just consume them
    while (nextArg(args, &arg_idx)) |arg| {
        if (mem.startsWith(u8, arg, "-D")) {
            const option_contents = arg[2..];
            if (option_contents.len == 0) {
                _ = nextArg(args, &arg_idx);
                continue;
            }
            if (mem.indexOfScalar(u8, option_contents, '=')) |name_end| {
                _ = builder.addUserInputOption(option_contents[0..name_end], option_contents[name_end + 1 ..]) catch {};
            } else {
                _ = builder.addUserInputFlag(option_contents) catch {};
            }
        } else if (mem.startsWith(u8, arg, "-Z")) {
            // output nonce — skip
        }
        // Ignore all other flags
    }

    builder.resolveInstallPrefix(null, .{});

    // === Configure phase: evaluate build.zig ===
    try builder.runBuild(root);

    // Handle lazy dependencies — write them and exit with code 3
    if (graph.needed_lazy_dependencies.entries.len != 0) {
        var buffer: std.ArrayListUnmanaged(u8) = .empty;
        for (graph.needed_lazy_dependencies.keys()) |k| {
            buffer.appendSlice(arena, k) catch @panic("OOM");
            buffer.append(arena, '\n') catch @panic("OOM");
        }
        // Find the -Z nonce to write the temp file
        var nonce: ?[16]u8 = null;
        for (args) |arg| {
            if (mem.startsWith(u8, arg, "-Z") and arg.len == 18) {
                nonce = arg[2..18].*;
                break;
            }
        }
        if (nonce) |n| {
            const sub_path = &n;
            local_cache_directory.handle.writeFile(.{
                .sub_path = "tmp" ++ std.fs.path.sep_str ++ sub_path,
                .data = buffer.items,
            }) catch {};
        }
        process.exit(3);
    }

    // === Serialize the build graph to JSON on stdout ===
    const stdout = std.io.getStdOut().writer();
    try serializeGraph(arena, builder, stdout);
}

fn serializeGraph(arena: std.mem.Allocator, builder: *std.Build, writer: anytype) !void {
    try writer.writeAll("{\"steps\":[");

    // Collect all top-level steps
    var first_step = true;
    var step_iter = builder.top_level_steps.iterator();
    while (step_iter.next()) |entry| {
        if (!first_step) try writer.writeAll(",");
        first_step = false;

        const tls = entry.value_ptr.*;
        try writer.writeAll("{\"name\":");
        try writeJsonString(writer, tls.step.name);
        try writer.writeAll(",\"description\":");
        try writeJsonString(writer, tls.description);
        try writer.writeAll("}");
    }

    try writer.writeAll("],\"compile_steps\":[");

    // Walk all steps to find Compile steps
    var all_steps: std.AutoArrayHashMapUnmanaged(*Step, void) = .empty;
    var next_step_idx: usize = 0;

    // Seed with top-level steps
    var iter2 = builder.top_level_steps.iterator();
    while (iter2.next()) |entry| {
        all_steps.put(arena, &entry.value_ptr.*.step, {}) catch {};
    }

    // BFS through the step graph
    while (next_step_idx < all_steps.count()) {
        const step = all_steps.keys()[next_step_idx];
        next_step_idx += 1;
        for (step.dependencies.items) |dep| {
            all_steps.put(arena, dep, {}) catch {};
        }
    }

    // Serialize Compile steps
    var first_compile = true;
    for (all_steps.keys()) |step| {
        if (step.id != .compile) continue;
        const cs: *Compile = @fieldParentPtr("step", step);

        if (!first_compile) try writer.writeAll(",");
        first_compile = false;

        try writer.writeAll("{\"name\":");
        try writeJsonString(writer, cs.name);

        try writer.writeAll(",\"kind\":");
        try writeJsonString(writer, @tagName(cs.kind));

        // Root source file
        try writer.writeAll(",\"root_source_file\":");
        if (cs.root_module.root_source_file) |lp| {
            try writeJsonString(writer, lazyPathToString(lp));
        } else {
            try writer.writeAll("null");
        }

        // Target
        try writer.writeAll(",\"target\":");
        if (cs.root_module.resolved_target) |rt| {
            try writeJsonString(writer, try rt.result.zigTriple(arena));
        } else {
            try writer.writeAll("\"native\"");
        }

        // Optimize mode
        try writer.writeAll(",\"optimize\":");
        if (cs.root_module.optimize) |opt| {
            try writeJsonString(writer, @tagName(opt));
        } else {
            try writer.writeAll("\"Debug\"");
        }

        // Linked system libraries
        try writer.writeAll(",\"system_libs\":[");
        var first_lib = true;
        for (cs.root_module.link_objects.items) |lo| {
            switch (lo) {
                .system_lib => |sl| {
                    if (!first_lib) try writer.writeAll(",");
                    first_lib = false;
                    try writeJsonString(writer, sl.name);
                },
                else => {},
            }
        }
        try writer.writeAll("]");

        // C source files
        try writer.writeAll(",\"c_source_files\":[");
        var first_c = true;
        for (cs.root_module.link_objects.items) |lo| {
            switch (lo) {
                .c_source_file => |csf| {
                    if (!first_c) try writer.writeAll(",");
                    first_c = false;
                    try writeJsonString(writer, lazyPathToString(csf.file));
                },
                .c_source_files => |csfs| {
                    for (csfs.files) |f| {
                        if (!first_c) try writer.writeAll(",");
                        first_c = false;
                        try writeJsonString(writer, f);
                    }
                },
                else => {},
            }
        }
        try writer.writeAll("]");

        // Module imports
        try writer.writeAll(",\"imports\":[");
        var first_import = true;
        var imp_iter = cs.root_module.import_table.iterator();
        while (imp_iter.next()) |imp| {
            if (!first_import) try writer.writeAll(",");
            first_import = false;
            try writeJsonString(writer, imp.key_ptr.*);
        }
        try writer.writeAll("]");

        try writer.writeAll("}");
    }

    // Build options
    try writer.writeAll("],\"options\":[");
    var first_opt = true;
    for (builder.available_options_list.items) |opt| {
        if (!first_opt) try writer.writeAll(",");
        first_opt = false;
        try writer.writeAll("{\"name\":");
        try writeJsonString(writer, opt.name);
        try writer.writeAll(",\"type\":");
        try writeJsonString(writer, @tagName(opt.type_id));
        try writer.writeAll(",\"description\":");
        try writeJsonString(writer, opt.description);
        try writer.writeAll("}");
    }

    try writer.writeAll("]}\n");
}

fn lazyPathToString(lp: std.Build.LazyPath) []const u8 {
    return switch (lp) {
        .src_path => |sp| sp.sub_path,
        .cwd_relative => |p| p,
        .generated => "generated",
        .dependency => |d| d.sub_path,
    };
}

fn writeJsonString(writer: anytype, s: []const u8) !void {
    try writer.writeByte('"');
    for (s) |c| {
        switch (c) {
            '"' => try writer.writeAll("\\\""),
            '\\' => try writer.writeAll("\\\\"),
            '\n' => try writer.writeAll("\\n"),
            '\r' => try writer.writeAll("\\r"),
            '\t' => try writer.writeAll("\\t"),
            else => {
                if (c < 0x20) {
                    try writer.print("\\u{x:0>4}", .{c});
                } else {
                    try writer.writeByte(c);
                }
            },
        }
    }
    try writer.writeByte('"');
}

fn nextArg(args: []const [:0]u8, idx: *usize) ?[:0]u8 {
    if (idx.* < args.len) {
        const arg = args[idx.*];
        idx.* += 1;
        return arg;
    }
    return null;
}

fn fatal(msg: []const u8) noreturn {
    std.debug.print("turbo-zig build runner: {s}\n", .{msg});
    process.exit(1);
}
