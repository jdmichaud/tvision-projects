# Turbo Zig — Implementation Plan

A Zig IDE inspired by Borland's Turbo Pascal 7.0, built on tvision-zig.

## Architecture Overview

```
turbo-zig/
  build.zig              # builds the IDE itself
  build.zig.zon          # depends on tvision-zig
  src/
    main.zig             # entry point, TurboZigApp
    app.zig              # Application definition (menus, status line, handleEvent)
    editor.zig            # source editor window management
    project.zig           # build.zig parsing and project model
    build_runner.zig      # custom build runner (separate executable)
    compile.zig           # compilation management + ZIG_PROGRESS IPC
    debugger.zig          # GDB/MI client
    ui/
      compile_dialog.zig  # compilation progress popup
      watch_window.zig    # watch expressions panel
      eval_dialog.zig     # Evaluate/Modify dialog (Ctrl-F4)
      callstack_window.zig # Call Stack window
      memory_window.zig   # hex memory viewer
      options_dialog.zig  # compiler/linker/env/dirs/params dialogs
  test/
    scripts/              # PTY harness test scripts (.test files)
    ...
  ISSUES.md              # tvision-zig issues found during development
```

---

## Phase 1: Project Skeleton + Basic Editor

**Goal:** A tvision-zig app with the Turbo Pascal menu structure, status line,
and the ability to open/edit/save files.

### 1.1 Project setup

- Create `build.zig.zon` depending on tvision-zig (path dependency for now)
- Create `build.zig` that builds the `turbo-zig` executable
- Verify it compiles and runs showing an empty desktop with menus

### 1.2 Menu bar

Menus match the Turbo Pascal layout:

```
File  Run  Compile  Options  Debug  Break/Watch
```

File menu:
- Load (F3) — opens a file dialog, loads file into an edit window
- New — opens a new unnamed edit window
- Save (F2) — saves the active edit window
- Save All — saves all modified edit windows
- OS Shell — spawns `$SHELL`, returns to IDE on `exit`
- Quit (Alt-X)

Run menu:
- Run (Ctrl-F9) — make + execute the program
- Program Reset (Ctrl-F2) — kill the debugged process, reset debug state
- Go to Cursor (F4) — run to the cursor line (temp breakpoint + continue)
- Trace Into (F7) — step into (GDB `-exec-step`)
- Step Over (F8) — step over (GDB `-exec-next`)
- User Screen (Alt-F5) — swap to the program's terminal output

Compile menu:
- Compile (Alt-F9) — build the current target
- Make (F9) — incremental build (equivalent to `zig build`)

Options menu:
- Compiler — optimization level, target triple, build mode
- Linker — link flags, strip, etc.
- Environment — editor preferences (tab size, syntax highlighting, auto-save)
- Directories — source dirs, output dir, zig executable path
- Parameters — command-line arguments passed to the program when Run

Debug menu:
- Evaluate (Ctrl-F4) — Evaluate/Modify dialog
- Call Stack (Ctrl-F3) — Call Stack window
- Find Procedure (Ctrl-P) — search for a function definition

Break/Watch menu:
- Add Watch (Ctrl-F7)
- Delete Watch
- Edit Watch
- Remove All Watches
- (separator)
- Toggle Breakpoint (Ctrl-F8)
- Clear All Breakpoints
- View Next Breakpoint

### 1.3 Status line

```
F1-Help  F2-Zoom  F6-Switch  F7-Trace  F8-Step  F9-Make  F10-Menu    1:1  Num
```

Right side shows: `line:col` of the cursor and `Num` lock indicator.
The status line should be context-sensitive (like Turbo Pascal), changing hints
based on the active window.

### 1.4 Editor windows

Use tvision's built-in `EditWindow` for now. Features needed:
- Multiple files open simultaneously (numbered windows, Alt+1..9 to switch)
- Modified indicator (asterisk in the window border)
- Line/column display in the lower-left corner of the window
- Window management: tile, cascade, zoom, resize, close (Alt-F3)

### 1.5 Tests for Phase 1

Using the PTY harness assert mode:
- `menu_structure.test` — verify all menu items exist and are accessible
- `status_line.test` — verify status line content
- `file_operations.test` — load a file, verify it appears, save it
- `editor_basic.test` — open new window, type text, verify it appears

---

## Phase 2: Project Management (build.zig Integration)

**Goal:** Open a Zig project (a directory with `build.zig`), extract build
targets, and present them in the IDE.

### 2.1 Approach: Custom Build Runner

**Recommendation:** Custom build runner is the most viable approach.

**Why not instrument std.Build?** Modifying std.Build would require forking
the Zig standard library and keeping it in sync — extremely fragile. It also
wouldn't help with the "write back" problem since std.Build's API is
builder-pattern (append-only), not bidirectional.

**Why custom build runner?** The zig build system has a clear two-phase
architecture:

1. **Configure phase**: `zig build` compiles and runs `build_runner.zig`, which
   imports the user's `build.zig` via `@import("@build")` and calls
   `root.build(builder)`. After this call, `builder` contains the complete
   build graph.

2. **Execute phase**: The build runner walks the graph and executes steps.

By providing a custom build runner (via `zig build --build-runner <path>`),
we can run only the configure phase and then serialize the graph to JSON
instead of executing it.

### 2.2 Build runner implementation

A separate Zig executable: `src/build_runner.zig`

After calling `root.build(builder)`, iterate all top-level steps and their
dependencies. For each `Step.Compile`, extract:

```zig
// Key fields from std.Build.Step.Compile:
name: []const u8,           // artifact name
kind: Kind,                 // .exe, .lib, .obj, .@"test"
root_module.root_source_file,  // main source file
// Plus: linked libraries, include paths, C source files, etc.
```

Serialize to JSON:
```json
{
  "steps": [
    {
      "name": "install",
      "id": "install",
      "dependencies": ["compile-myapp"]
    }
  ],
  "compile_steps": [
    {
      "name": "myapp",
      "kind": "exe",
      "root_source": "src/main.zig",
      "target": "native",
      "optimize": "Debug",
      "linked_libraries": ["ncursesw"],
      "c_source_files": [],
      "include_paths": []
    }
  ],
  "options": [
    { "name": "optimize", "type": "enum", "values": ["Debug", "ReleaseSafe", ...] }
  ]
}
```

### 2.3 The write-back problem

Modifying `build.zig` programmatically is harder than reading it. For v1, the
IDE should:

1. **Read-only integration**: Parse the build graph via the custom build runner.
   Display targets in the UI. Use this info to know which executable to run/debug.

2. **Options passthrough**: For things like optimization level and target, pass
   them as `-D` flags to `zig build` rather than modifying `build.zig`. The
   Options dialogs map to `-D` flags.

3. **Future**: For actual `build.zig` editing, we'd need a Zig AST
   parser/formatter (zig's `std.zig.Ast`) to do source-level transformations.
   This is a large undertaking and should be deferred.

### 2.4 Project model

```zig
const Project = struct {
    root_dir: []const u8,          // directory containing build.zig
    build_targets: []BuildTarget,  // parsed from custom build runner output
    active_target: ?usize,         // which target to run/debug
    build_options: StringMap,       // -D flags for zig build
    zig_exe: []const u8,           // path to zig compiler
    parameters: []const u8,        // command-line args for Run
};
```

### 2.5 Tests for Phase 2

- Create a minimal test Zig project (hello world with build.zig)
- Test that the custom build runner produces valid JSON
- Test that the IDE can parse the JSON and display targets
- Integration test: open project, verify compile menu items work

---

## Phase 3: Compilation with Progress Feedback

**Goal:** Compile the project and show a Turbo-Pascal-style progress popup.

### 3.1 Compilation popup

Like Turbo Pascal, a modal dialog pops up during compilation showing:

```
┌─ Compiling ──────────────┐
│                           │
│  Main file: src/main.zig  │
│  Status: Compiling...     │
│  Lines compiled: 1,234    │
│  Current: parsing         │
│                           │
│  ┌─ Progress ──────────┐  │
│  │████████░░░░░░░░░░░░│  │
│  └─────────────────────┘  │
│                           │
│      [ Cancel ]           │
└───────────────────────────┘
```

In Turbo Pascal, the box shows: main file name, compiling status, lines
compiled, total lines, memory used, and free memory. We adapt this to show
zig-relevant information from the progress IPC.

### 3.2 ZIG_PROGRESS IPC Protocol

The IDE acts as the parent process. Implementation:

1. Create a pipe: `pipe2()` with `O_NONBLOCK` on the read end
2. Fork/exec `zig build` with the write end as fd 3+
3. Set `ZIG_PROGRESS=<write_fd>` in the child's environment
4. In the IDE's `idle()` callback, poll the read end of the pipe

**Binary message format** (from `std.Progress`):
- 1 byte: `node_count` (u8)
- `node_count` * 128 bytes: `Node.Storage` per node
  - `completed_count: u32` (little-endian)
  - `estimated_total_count: u32` (little-endian, 0 = unknown)
  - `name: [120]u8` (zero-padded)
- `node_count` * 1 byte: `Node.Parent` (u8 index, 0xFE = unused)

Read the **last complete message** from the pipe (discard partial/older ones).
Parse the progress tree and display it in the compilation dialog.

### 3.3 Error handling

After compilation completes:
- Parse stderr for error messages (file:line:col: error: message format)
- Jump to the first error location in the editor
- Highlight the error line (like Turbo Pascal's execution bar but for errors)
- Show the error message in the status line or a message box

### 3.4 Make vs Compile

- **Compile** (Alt-F9): `zig build` — builds all install targets
- **Make** (F9): Same as Compile for now (zig build already does incremental)

In the future, Make could use `zig build --watch` mode for continuous
compilation.

### 3.5 Tests for Phase 3

- Test ZIG_PROGRESS IPC parser with known binary payloads
- Test compilation dialog appears and shows progress
- Test error navigation after a failed compile
- Test cancellation (Ctrl-Break kills the zig process)

---

## Phase 4: Run + OS Shell

**Goal:** Run the compiled program and manage its I/O.

### 4.1 Run (Ctrl-F9)

1. Make the project (implicit `zig build`)
2. If compilation succeeds, execute the built artifact
3. During execution, the IDE's screen is replaced by the program's output
   (like Turbo Pascal's screen swapping)
4. When the program exits, return to the IDE

Implementation:
- Fork/exec the program in the foreground
- Restore the terminal after it exits
- The tvision `suspend()` / `resume()` mechanism should handle this

### 4.2 User Screen (Alt-F5)

Swap to the terminal showing the last program output. Press any key to return.
This requires saving the program's terminal state separately from the IDE's.

### 4.3 OS Shell

Fork `$SHELL` (or `/bin/sh`), wait for it to exit, then resume the IDE.
Same mechanism as Run but with a shell instead of the built program.

### 4.4 Parameters

The Options > Parameters dialog stores command-line arguments. These are passed
to the program when using Run.

### 4.5 Tests for Phase 4

- Test Run executes the program and returns to IDE
- Test OS Shell works and returns
- Test User Screen shows last output
- Test Parameters are passed correctly

---

## Phase 5: Debugging with GDB/MI

**Goal:** Integrated debugging like Turbo Pascal — execution bar showing
current line, step/trace, watches, breakpoints, call stack.

### 5.1 GDB/MI Client

GDB Machine Interface (MI) is a line-based protocol designed for IDE
integration.

**Starting GDB:**
```
gdb --interpreter=mi3 --quiet ./zig-out/bin/myapp
```

**Command format:** `<token><command>\n` where token is an integer for
matching responses.

**Response types:**
- `^done,...` — command completed successfully
- `^error,...` — command failed
- `*stopped,...` — async: program stopped (breakpoint, step complete, etc.)
- `~"..."` — console stream output
- `@"..."` — target stream output (program stdout/stderr)

### 5.2 Architecture

```
┌─────────────┐     stdin/stdout pipes      ┌──────────┐
│  Turbo Zig  │ ◄──────────────────────────► │   GDB    │
│  (IDE)      │   MI commands/responses      │  --mi3   │
└──────┬──────┘                              └────┬─────┘
       │                                          │
       │  idle() callback                         │ ptrace
       │  polls GDB stdout                        │
       ▼                                          ▼
  Parse MI output                           Target program
  Update UI (execution bar,
  watch values, call stack)
```

The GDB subprocess is managed with stdin/stdout pipes. The IDE's `idle()`
callback reads GDB output non-blockingly and dispatches events.

### 5.3 Key GDB/MI commands

| IDE Action              | GDB/MI Command                          |
|-------------------------|-----------------------------------------|
| Run (Ctrl-F9)           | `-exec-run`                             |
| Program Reset (Ctrl-F2) | `-exec-abort` then `-file-exec-and-symbols` |
| Go to Cursor (F4)       | `-break-insert -t file:line` + `-exec-continue` |
| Trace Into (F7)         | `-exec-step`                            |
| Step Over (F8)          | `-exec-next`                            |
| Toggle Breakpoint       | `-break-insert file:line` / `-break-delete N` |
| Add Watch               | `-var-create - * <expr>`                |
| Evaluate                | `-data-evaluate-expression <expr>`      |
| Call Stack              | `-stack-list-frames`                    |
| Memory View             | `-data-read-memory <addr> x 1 <rows> <cols>` |

### 5.4 Execution bar

When GDB reports `*stopped`, the response includes `frame={file="...",line=N}`.
The IDE:
1. Opens the file if not already open
2. Scrolls to line N
3. Highlights line N with a distinct color (the "execution bar")

This matches Turbo Pascal's behavior exactly.

### 5.5 Watch window

A dockable window (typically at the bottom of the desktop) showing watched
expressions and their current values:

```
┌─ Watches ────────────────────────┐
│ ● x: i32 = 42                   │
│   buffer: []u8 = { 72, 101, ... │
│   ptr: *Node = 0x7fff4a20       │
└──────────────────────────────────┘
```

Updated after every stop by re-evaluating all watch expressions via
`-var-update *`.

### 5.6 Evaluate/Modify dialog (Ctrl-F4)

A modal dialog with:
- Expression input field (pre-filled with word under cursor)
- Result display field (read-only)
- New Value input field (for modifying variables)
- [Evaluate] [Modify] [Close] buttons

Uses `-data-evaluate-expression` to evaluate.
Uses `-var-assign` or `-gdb-set var=value` to modify.

### 5.7 Call Stack window (Ctrl-F3)

Shows the call stack after `-stack-list-frames`:

```
┌─ Call Stack ──────────────────────────┐
│ #0  main.processEvent (event.zig:142) │
│ #1  main.run (main.zig:87)            │
│ #2  main (main.zig:12)                │
└───────────────────────────────────────┘
```

Double-clicking a frame navigates to that location in the editor.

### 5.8 Memory window

A hex viewer window showing memory contents:

```
┌─ Memory ─────────────────────────────────────────┐
│ Address    00 01 02 03 04 05 06 07  ASCII         │
│ 0x7FFF4A20 48 65 6C 6C 6F 20 57 6F  Hello Wo     │
│ 0x7FFF4A28 72 6C 64 00 00 00 00 00  rld.....     │
└──────────────────────────────────────────────────┘
```

Uses `-data-read-memory` to fetch memory contents.

### 5.9 Zig-specific considerations

- Zig produces standard DWARF debug info, so GDB works
- Zig slices appear as `struct { ptr, len }` — display them nicely
- Zig optionals appear as `struct { value, is_null }` — format as `null` or the value
- Zig error unions: similar struct decomposition
- Alternative: lldb also works with Zig's DWARF. GDB is chosen for its
  established MI protocol. lldb-mi exists but is less mature.

### 5.10 Tests for Phase 5

- Test GDB/MI parser with known response strings
- Test breakpoint set/clear cycle
- Test step/trace moves the execution bar
- Test watch window updates values
- Test evaluate dialog returns correct results
- Test call stack shows correct frames

---

## Phase 6: Polish and Integration

### 6.1 Help system (F1)

Context-sensitive help. Initially, display a simple help dialog. Later, could
integrate with zig's documentation or std library docs.

### 6.2 Find Procedure (Ctrl-P)

Search for a function/procedure definition. Could leverage zig AST parsing
or simply grep through source files.

### 6.3 Syntax highlighting

The tvision editor may not support syntax highlighting natively. If not:
- File an issue in ISSUES.md
- Plan to contribute Zig syntax highlighting to tvision-zig

### 6.4 Configuration persistence

Save/restore IDE state:
- Open files and window positions
- Compiler options and -D flags
- Breakpoints (session only, like Turbo Pascal)
- Watch expressions
- Parameters

Store in a `.turbo-zig` directory in the project root.

---

## Dependency and Risk Notes

### tvision-zig dependencies

The IDE will need these tvision-zig features:
- `Application` with `idle` callback (exists: `app.zig`)
- `EditWindow` for editor (exists)
- `Dialog`, `Button`, `InputLine`, `Label`, `StaticText` (all exist)
- `FileDialog` (exists)
- `SubMenu` / `StatusDef` (exist)
- `Window` for custom windows (Watch, Call Stack, Memory) (exists)
- `Scroller` for scrollable content (exists)
- Non-blocking event integration for GDB/idle polling (via `idle` callback)
- **May need**: custom draw for execution bar highlighting, syntax highlighting,
  hex viewer. File in ISSUES.md if not available.

### Key risks

1. **tvision-zig maturity**: The binding layer may lack features needed for
   custom views (execution bar coloring, custom draw). Mitigated by filing
   issues in ISSUES.md.

2. **GDB/Zig interaction**: Zig's debug info may not perfectly represent all
   types. Mitigated by starting with basic types and iterating.

3. **Custom build runner stability**: The `--build-runner` flag and internal
   build graph API are not stable across Zig versions. Mitigated by pinning
   to a specific Zig version and tracking changes.

4. **ZIG_PROGRESS format**: The binary format is internal to std.Progress and
   may change. Mitigated by referencing the actual std.Progress source and
   updating when Zig is upgraded.

---

## Implementation Order Summary

| Phase | Deliverable                          | Depends on |
|-------|--------------------------------------|------------|
| 1     | Skeleton app + menus + editor        | tvision-zig |
| 2     | Project model + custom build runner  | Phase 1    |
| 3     | Compilation + progress IPC           | Phase 2    |
| 4     | Run + OS Shell + User Screen         | Phase 3    |
| 5     | Debugging (GDB/MI)                   | Phase 4    |
| 6     | Polish (help, find, config persist)  | Phase 5    |

Each phase includes its own tests using the PTY harness assert mode from
tvision-zig.

---

## Phase 7: Editor Integration, Tool Windows, Find Procedure, Config Persistence

**Goal:** Connect the debugger to the editor, add non-modal Watch and Call Stack
windows, implement grep-based Find Procedure, and persist IDE state across
sessions.

### 7.1 Configuration Persistence

**New file: `src/config.zig`**

Two JSON files in `<project_root>/.turbo-zig/`:
- `config.json` — build_options, parameters, zig_exe override
- `session.json` — breakpoints (file + line), watch expressions, open files

Functions:
- `load(allocator, project_root)` — read both files via `std.json.parseFromSlice`
- `save(allocator, project_root, config, session)` — create dir + write JSON via `std.json.stringify`

Wiring: call `load()` after `detectProject()`, call `save()` before `app.deinit()`.

### 7.2 Find Procedure

**New file: `src/find_proc.zig`**

Spawn `grep -rn "^pub fn <name>\|^fn <name>" <root>/src/` via
`std.process.Child` (same pattern as `compile.zig`). Parse `file:line:content`.
Fallback: manual search via `std.fs.Dir.walk()` scanning .zig files line by line.

Returns `[]Match` where `Match = { file, line, signature }`.

If one match → open file at line. If multiple → show first with count. If zero → "Not found".

### 7.3 Editor Bridge

**New file: `src/editor_bridge.zig`**

Bridge between the debugger and editor windows. Requires tvision-zig shim
functions (see ISSUES.md #4). API:

- `findActiveEditor() -> ?EditorInfo` — find focused EditWindow, get filename + cursor
- `openFileAtLine(filename, line)` — open file if not open, scroll to line
- `getEditorForFile(filename) -> ?*anyopaque` — find open editor by filename

Until tvision-zig issues are resolved, these return null/noop. The app
handles nulls gracefully (shows "No editor window focused" instead of crashing).

Wiring in `main.zig`:
- `doToggleBreakpoint()` → `findActiveEditor()` → `debugger.toggleBreakpoint(file, line)`
- `doDebugAction(.go_to_cursor)` → `findActiveEditor()` → `debugger.goToCursor(file, line)`
- `idle()` on debugger stop → `openFileAtLine(current_file, current_line)`

### 7.4 Watch Window

**New file: `src/ui/watch_window.zig`**

Non-modal window docked at bottom of desktop. Uses `tv.windowBridgeCreate()`
with `tv.Scroller` + `ScrollerCallbacks` for scrollable content.

Global fixed-size data arrays (no alloc in draw callbacks). Pattern from
`examples/tvdir` directory browser.

- `create()` / `destroy()` / `toggle()`
- `updateFromDebugger(watches)` → copy data + `tv.viewDrawView()` to redraw
- Draw callback: `expression = value` per line via `DrawBuffer.moveStr`
- handleEvent: Enter to edit, Delete to remove watch

### 7.5 Call Stack Window

**New file: `src/ui/callstack_window.zig`**

Same pattern as Watch Window but shows stack frames.

- `#0 func_name (file.zig:line)` per line
- Enter/double-click navigates to file:line via `editor_bridge.openFileAtLine()`
- Updated on each debugger `*stopped` event

**GDB additions (`src/gdbmi.zig`):**
- `parseStackFrames(body)` — parse `-stack-list-frames` response
- `StackFrameInfo = { level, func, file, fullname, line }`

**Debugger additions (`src/debugger.zig`):**
- `stack_frames` array + `stack_frame_count`
- On `*stopped`: auto-request stack frames + var-update

### 7.6 Implementation Order

```
Step 1: src/config.zig          (standalone)
Step 2: src/find_proc.zig       (standalone)
Step 3: src/editor_bridge.zig   (stubs + ISSUES.md)
Step 4: src/ui/watch_window.zig + src/ui/callstack_window.zig
        + gdbmi.zig parseStackFrames + debugger.zig frame storage
Step 5: Wire everything into main.zig + build.zig
```

### 7.7 Tests

- `test/config_test.zig` — JSON roundtrip, missing files, malformed JSON
- `test/find_proc_test.zig` — grep output parser, manual search, no-match case
- gdbmi.zig unit test for `parseStackFrames`
- PTY tests: Ctrl-P search, Ctrl-F3 behavior, watch window creation
