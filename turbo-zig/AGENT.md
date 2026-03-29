# Agent Instructions for Turbo Zig

## Project Overview

Turbo Zig is a Zig IDE modeled after Borland's Turbo Pascal 7.0. It uses
tvision-zig (`../tvision-zig`) as its TUI framework.

## Build Commands

```bash
# Build
~/.zvm/bin/zig build

# Run unit + integration tests
~/.zvm/bin/zig build test

# Run PTY harness tests
for t in test/scripts/*.test; do
  /home/jd/tvision-projects/tvision-zig/zig-out/bin/pty_harness "$t" ./zig-out/bin/turbo-zig
done
```

## Architecture

- **Named modules**: All source files are wired as named modules in `build.zig`
  (project, compile, progress, gdbmi, debugger, config, find_proc, editor_bridge,
  watch_window, callstack_window, tvision). Use `@import("module_name")` not
  `@import("file.zig")`.

- **tvision-zig dependency**: The `tvision` module provides the TUI framework.
  tvision-zig issues go in `ISSUES.md`, not fixed directly.

- **Custom command IDs**: Start from 1000 to avoid conflicts with tvision
  internal IDs (0-99, 500+).

- **Child processes**: Never use `readAllAlloc` + `wait` on piped stdout/stderr
  in the main thread — it blocks the tvision event loop. Use either:
  - `collectOutput` (uses `poll()` syscall, handles both pipes)
  - Non-blocking fd + `waitpid(WNOHANG)` polling from the `idle` callback
  - `buildHeadless` for test-only code (no TUI running)

- **Modal dialogs**: Use `tv.desktop().execView(dialog)` for modal. The `idle`
  callback fires during `execView`. Don't use `endModal` or `putEvent` from idle
  to close dialogs — it causes the app to exit. Use Escape (TDialog handles it).

- **fd 3 is reserved**: tvision uses fd 3 internally. Never `dup2` to fd 3.

## Testing

- PTY tests use the tvision-zig PTY harness in assert mode
- Test scripts are in `test/scripts/*.test`
- Use `assert-text row col "expected"` to verify screen content
- Use `key <keyname>` and `wait <ms>` for input
- Use `type <text>` to type text into input fields
- Timeouts: use `timeout 15` wrapper for tests that load files (project
  detection can be slow on first run)

## Key Files

| File | Purpose |
|------|---------|
| `PLAN.md` | Full implementation plan (7 phases) |
| `PROGRESS.md` | Phase-by-phase implementation log |
| `TODO.md` | Remaining work items |
| `ISSUES.md` | tvision-zig issues (upstream) |

## Known Issues

- Compile dialog: ZIG_PROGRESS IPC pipe cannot use fd 3 (tvision uses it).
  Progress data from zig compiler not yet displayed. See ISSUES.md and TODO.md.
- `.line()` menu separator: Fixed with sentinel string approach in tvision-zig
  shim (non-null name + cmCancel command + disabled).
- File dialog `type` + `enter` in PTY tests can be slow on first run
  (build runner compilation not cached).
