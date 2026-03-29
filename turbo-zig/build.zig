const std = @import("std");

pub fn build(b: *std.Build) void {
    const target = b.standardTargetOptions(.{});
    const optimize = b.standardOptimizeOption(.{});

    // Get tvision-zig dependency (provides the tvision Zig module)
    const tv_dep = b.dependency("tvision_zig", .{
        .target = target,
        .optimize = optimize,
    });

    // Resolve the absolute path to the custom build runner at build time
    const build_runner_path = b.path("src/build_runner.zig").getPath2(b, null);
    const config_content = std.fmt.allocPrint(b.graph.arena,
        \\pub const build_runner_path: []const u8 = "{s}";
        \\
    , .{build_runner_path}) catch @panic("OOM");

    // Shared internal modules
    const proj_mod = b.createModule(.{
        .root_source_file = b.path("src/project.zig"),
    });
    proj_mod.addAnonymousImport("build_config", .{
        .root_source_file = blk: {
            var wf = b.addWriteFiles();
            break :blk wf.add("build_config.zig", config_content);
        },
    });

    const progress_mod = b.createModule(.{
        .root_source_file = b.path("src/progress.zig"),
    });

    const compile_mod = b.createModule(.{
        .root_source_file = b.path("src/compile.zig"),
        .link_libc = true,
    });
    compile_mod.addImport("project", proj_mod);
    compile_mod.addImport("progress", progress_mod);
    compile_mod.addImport("tvision", tv_dep.module("tvision"));

    const gdbmi_mod = b.createModule(.{
        .root_source_file = b.path("src/gdbmi.zig"),
    });

    const debugger_mod = b.createModule(.{
        .root_source_file = b.path("src/debugger.zig"),
    });
    debugger_mod.addImport("gdbmi", gdbmi_mod);
    debugger_mod.addImport("project", proj_mod);

    const config_mod = b.createModule(.{
        .root_source_file = b.path("src/config.zig"),
    });

    const find_proc_mod = b.createModule(.{
        .root_source_file = b.path("src/find_proc.zig"),
    });

    const editor_bridge_mod = b.createModule(.{
        .root_source_file = b.path("src/editor_bridge.zig"),
    });
    editor_bridge_mod.addImport("tvision", tv_dep.module("tvision"));

    const watch_window_mod = b.createModule(.{
        .root_source_file = b.path("src/ui/watch_window.zig"),
    });
    watch_window_mod.addImport("tvision", tv_dep.module("tvision"));

    const callstack_window_mod = b.createModule(.{
        .root_source_file = b.path("src/ui/callstack_window.zig"),
    });
    callstack_window_mod.addImport("tvision", tv_dep.module("tvision"));
    callstack_window_mod.addImport("gdbmi", gdbmi_mod);

    // Main executable
    const exe = b.addExecutable(.{
        .name = "turbo-zig",
        .root_source_file = b.path("src/main.zig"),
        .target = target,
        .optimize = optimize,
    });
    exe.root_module.addImport("tvision", tv_dep.module("tvision"));
    exe.root_module.addImport("project", proj_mod);
    exe.root_module.addImport("compile", compile_mod);
    exe.root_module.addImport("progress", progress_mod);
    exe.root_module.addImport("gdbmi", gdbmi_mod);
    exe.root_module.addImport("debugger", debugger_mod);
    exe.root_module.addImport("config", config_mod);
    exe.root_module.addImport("find_proc", find_proc_mod);
    exe.root_module.addImport("editor_bridge", editor_bridge_mod);
    exe.root_module.addImport("watch_window", watch_window_mod);
    exe.root_module.addImport("callstack_window", callstack_window_mod);
    b.installArtifact(exe);

    // Run step
    const run_cmd = b.addRunArtifact(exe);
    run_cmd.step.dependOn(b.getInstallStep());
    if (b.args) |args| {
        run_cmd.addArgs(args);
    }
    const run_step = b.step("run", "Run Turbo Zig");
    run_step.dependOn(&run_cmd.step);

    // Unit tests
    const test_step = b.step("test", "Run unit tests");
    // progress.zig unit test (standalone)
    {
        const t = b.addTest(.{
            .root_source_file = b.path("src/progress.zig"),
            .target = target,
            .optimize = optimize,
        });
        test_step.dependOn(&b.addRunArtifact(t).step);
    }

    // compile.zig unit test (needs progress module)
    {
        const t = b.addTest(.{
            .root_source_file = b.path("src/compile.zig"),
            .target = target,
            .optimize = optimize,
            .link_libc = true,
        });
        t.root_module.addImport("project", proj_mod);
        t.root_module.addImport("progress", progress_mod);
        t.root_module.addImport("tvision", tv_dep.module("tvision"));
        test_step.dependOn(&b.addRunArtifact(t).step);
    }

    // gdbmi.zig unit test (standalone)
    {
        const t = b.addTest(.{
            .root_source_file = b.path("src/gdbmi.zig"),
            .target = target,
            .optimize = optimize,
        });
        test_step.dependOn(&b.addRunArtifact(t).step);
    }

    // project.zig unit test (needs build_config)
    {
        const t = b.addTest(.{
            .root_source_file = b.path("src/project.zig"),
            .target = target,
            .optimize = optimize,
        });
        t.root_module.addAnonymousImport("build_config", .{
            .root_source_file = blk: {
                var wf = b.addWriteFiles();
                break :blk wf.add("build_config.zig", config_content);
            },
        });
        test_step.dependOn(&b.addRunArtifact(t).step);
    }

    // config.zig unit test (standalone)
    {
        const t = b.addTest(.{
            .root_source_file = b.path("src/config.zig"),
            .target = target,
            .optimize = optimize,
        });
        test_step.dependOn(&b.addRunArtifact(t).step);
    }

    // find_proc.zig unit test (standalone)
    {
        const t = b.addTest(.{
            .root_source_file = b.path("src/find_proc.zig"),
            .target = target,
            .optimize = optimize,
        });
        test_step.dependOn(&b.addRunArtifact(t).step);
    }

    // Integration tests
    {
        const t = b.addTest(.{
            .root_source_file = b.path("test/compile_test.zig"),
            .target = target,
            .optimize = optimize,
        });
        t.root_module.addImport("project", proj_mod);
        t.root_module.addImport("compile", compile_mod);
        test_step.dependOn(&b.addRunArtifact(t).step);
    }
}
