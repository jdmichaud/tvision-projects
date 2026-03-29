# Turbo Zig

A Zig IDE inspired by Borland's Turbo Pascal 7.0, built on [tvision-zig](../tvision-zig).

## Building

```bash
zig build
```

## Running

```bash
zig build run
```

Or directly:

```bash
./zig-out/bin/turbo-zig
```

## Features

- **Editor**: Open, edit, save Zig source files (F3 Load, F2 Save)
- **Project detection**: Automatically finds `build.zig` when loading a file
- **Custom build runner**: Extracts build graph (targets, source files, options) via `zig build --build-runner`
- **Compilation**: In-app compile dialog with ZIG_PROGRESS IPC (Alt-F9 / F9)
- **Run**: Execute compiled program with terminal suspend/resume (Ctrl-F9)
- **GDB/MI debugging**: Step (F7/F8), breakpoints (Ctrl-F8), watches (Ctrl-F7), call stack (Ctrl-F3), evaluate (Ctrl-F4)
- **Find Procedure**: Grep-based function search (Ctrl-P)
- **Configuration persistence**: Settings saved in `.turbo-zig/` directory
- **OS Shell**: Drop to shell and return (File > OS Shell)

## Keyboard Shortcuts

| Key | Action |
|-----|--------|
| F1 | Help |
| F2 | Save |
| F3 | Load file |
| F4 | Go to Cursor |
| F7 | Trace Into |
| F8 | Step Over |
| F9 | Make (compile) |
| F10 | Menu |
| Alt-F5 | User Screen |
| Alt-F9 | Compile |
| Alt-X | Quit |
| Ctrl-F2 | Program Reset |
| Ctrl-F3 | Call Stack |
| Ctrl-F4 | Evaluate |
| Ctrl-F7 | Add Watch |
| Ctrl-F8 | Toggle Breakpoint |
| Ctrl-F9 | Run |
| Ctrl-P | Find Procedure |

## Testing

```bash
# Unit + integration tests
zig build test

# PTY harness tests (requires tvision-zig pty_harness built)
for t in test/scripts/*.test; do
  ../tvision-zig/zig-out/bin/pty_harness "$t" ./zig-out/bin/turbo-zig
done
```

## Dependencies

- [tvision-zig](../tvision-zig) — TUI framework (path dependency)
- Zig 0.14.1+
- GDB (for debugging features)
- grep (for Find Procedure)

## Project Structure

```
src/
  main.zig             App entry, menus, commands, dialogs
  project.zig          Project model via custom build runner
  compile.zig          Compilation with progress dialog
  progress.zig         ZIG_PROGRESS binary IPC reader
  build_runner.zig     Custom build runner (serializes graph to JSON)
  gdbmi.zig            GDB/MI protocol client + parser
  debugger.zig         Debug session state manager
  config.zig           JSON persistence (.turbo-zig/ directory)
  find_proc.zig        Grep-based procedure search
  editor_bridge.zig    Editor introspection bridge
  ui/
    watch_window.zig   Non-modal watch panel
    callstack_window.zig  Non-modal call stack panel
test/
  scripts/             PTY harness test scripts
  fixtures/            Test projects
  compile_test.zig     Integration tests
```
