# tvision-zig-pkg Developer Guide

Zig package that fetches and compiles the [magiblot/tvision](https://github.com/magiblot/tvision)
C++ library. Follows the [allyourcodebase](https://github.com/allyourcodebase) pattern.

## Files

```
tvision-zig-pkg/
  build.zig          # Compiles 206 C++ source files into libtvision.a
  build.zig.zon      # Fetches tvision sources from GitHub
  .github/workflows/
    ci.yml           # GitHub Actions: 3 Zig versions x 3 OSes x 2 optimizations
  .gitignore
  README.md
```

## Zig Version Compatibility

Supports **0.14.1**, **0.15.2**, and **master**. The build.zig uses a comptime
`@hasDecl(std.Build, "addStaticLibrary")` branch:

- **0.14.x**: `addStaticLibrary`, `linkLibCpp()`, `addCSourceFiles` on Compile
- **0.15+/master**: `addModule` + `addLibrary`, `linkSystemLibrary("c++")`, `addCSourceFiles` on Module

## Platform-Aware Build

C++ flags and include paths are target-dependent:

- **Linux**: `-DHAVE_NCURSES -D_GNU_SOURCE`, ncursesw system includes
- **macOS**: `-DHAVE_NCURSES`, malloc compat header
- **Windows**: `-D_CRT_NONSTDC_NO_WARNINGS -D_WIN32_WINNT=0x0600`, no ncurses

## Build & Test

```bash
zig build                              # native build
zig build -Doptimize=ReleaseSafe       # optimized
zig build -Dtarget=aarch64-macos       # cross-compile (headers only, no ncurses)
```

The CI runs on native GitHub runners for each OS (ncurses available on Linux/macOS,
Win32 SDK on Windows).

## Updating tvision

To update the upstream tvision commit:

1. Get the new commit hash from magiblot/tvision
2. Run `zig fetch "https://github.com/magiblot/tvision/archive/<hash>.tar.gz"`
3. Update the hash in `build.zig.zon`
4. Check if new source files were added — update `tvision_sources` in `build.zig`
5. Build and test on all 3 Zig versions
