const std = @import("std");

pub fn build(b: *std.Build) void {
    const target = b.standardTargetOptions(.{});
    const optimize = b.standardOptimizeOption(.{});

    // Get tvision dependency (provides static lib + headers)
    const tv_dep = b.dependency("tvision", .{
        .target = target,
        .optimize = optimize,
    });
    const tv_artifact = tv_dep.artifact("tvision");

    // Get the upstream tvision source for include paths
    const upstream = tv_dep.builder.dependency("tvision", .{});

    // Compile the C++ shim
    const shim_lib = b.addStaticLibrary(.{
        .name = "tvision-shim",
        .target = target,
        .optimize = optimize,
        .link_libc = true,
    });

    shim_lib.linkLibCpp();
    shim_lib.addCSourceFiles(.{
        .root = b.path("src/shim"),
        .files = &.{
            "tvision_shim.cpp",
        },
        .flags = &.{
            "-std=c++14",
            "-DTVISION_NO_STL",
            "-DHAVE_NCURSES",
            "-D_GNU_SOURCE",
            "-Wno-deprecated",
            "-Wno-unknown-pragmas",
            "-Wno-pragmas",
        },
    });

    // Shim needs its own header + tvision headers
    shim_lib.addIncludePath(b.path("src/shim"));
    shim_lib.addIncludePath(upstream.path("include"));
    shim_lib.addIncludePath(upstream.path("include/tvision"));
    shim_lib.addIncludePath(upstream.path("include/tvision/compat/borland"));
    shim_lib.addIncludePath(upstream.path("include/tvision/compat/windows"));
    shim_lib.addSystemIncludePath(.{ .cwd_relative = "/usr/include/ncursesw" });
    shim_lib.addSystemIncludePath(.{ .cwd_relative = "/usr/include" });

    // Create the Zig tvision module.
    // Link dependencies are attached to the module so downstream consumers
    // only need addImport("tvision", ...) — no manual linkLibrary calls.
    const tv_module = b.addModule("tvision", .{
        .root_source_file = b.path("src/tvision.zig"),
        .target = target,
        .optimize = optimize,
    });
    tv_module.addIncludePath(b.path("src/shim"));
    tv_module.linkLibrary(shim_lib);
    tv_module.linkLibrary(tv_artifact);
    tv_module.linkSystemLibrary("ncursesw", .{});
    tv_module.linkSystemLibrary("c++", .{});

    // Build all examples
    const examples: []const struct { []const u8, []const u8 } = &.{
        .{ "hello", "examples/hello.zig" },
        .{ "palette", "examples/palette/main.zig" },
        .{ "mmenu", "examples/mmenu/main.zig" },
        .{ "tvdemo", "examples/tvdemo/main.zig" },
        .{ "tvedit", "examples/tvedit/main.zig" },
        .{ "tvdir", "examples/tvdir/main.zig" },
        .{ "tvforms", "examples/tvforms/main.zig" },
        .{ "tvhc", "examples/tvhc/main.zig" },
    };

    for (examples) |entry| {
        const name, const path = entry;
        const exe = b.addExecutable(.{
            .name = name,
            .root_source_file = b.path(path),
            .target = target,
            .optimize = optimize,
        });
        exe.root_module.addImport("tvision", tv_module);

        b.getInstallStep().dependOn(&b.addInstallArtifact(exe, .{}).step);
    }

    // PTY test harness (standalone, no tvision dependency)
    {
        const harness = b.addExecutable(.{
            .name = "pty_harness",
            .root_source_file = b.path("test/pty_harness.zig"),
            .target = target,
            .optimize = optimize,
            .link_libc = true,
        });
        const install_harness = b.addInstallArtifact(harness, .{});
        const step = b.step("test-harness", "Build the PTY test harness");
        step.dependOn(&install_harness.step);
    }
}
