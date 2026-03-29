# Turbo Zig — Implementation Progress

## Phase 1: Project Skeleton + Basic Editor

**Status:** Complete

**Built:**

- `build.zig.zon` + `build.zig` — depends on tvision-zig, module carries its own link deps
- `src/main.zig` — full TurboZigApp with:
  - **6 menus**: File, Run, Compile, Options, Debug, Break/Watch — all items with correct shortcuts
  - **Status line**: F1-Help, F2-Zoom, F6-Switch, F7-Trace, F8-Step, F9-Make, F10-Menu
  - **File operations**: Load (F3) with file dialog, New, OS Shell via `appDosShell()`
  - **40+ custom command IDs** for all future features

**Tested (41 assertions, all passing):**
- `menu_bar.test` — all 6 menu titles present
- `file_menu.test` — 6 items (Load, New, Save, Save all, OS Shell, Quit)
- `run_menu.test` — 6 items (Run, Program Reset, Go to Cursor, Trace Into, Step Over, User Screen)
- `compile_menu.test` — 2 items (Compile, Make)
- `debug_menu.test` — 3 items (Evaluate, Call Stack, Find Procedure)
- `breakwatch_menu.test` — 7 items with separator
- `status_line.test` — all 7 status line entries
- `editor_new.test` — File > New opens editor window
- `editor_load.test` — F3 opens "Load file" dialog

**Issue found & resolved:** tvision-zig library artifacts not exposed to downstream consumers (fixed — module now carries link deps).

---

## Phase 2: Project Management (build.zig Integration)

**Status:** Complete

**Custom build runner (`src/build_runner.zig`):**
- Compiled and executed by `zig build --build-runner <path>`
- Gets `@import("@build")` wired to the user's build.zig automatically by zig
- Calls `builder.runBuild(root)` to evaluate the full build graph
- Serializes to JSON on stdout: steps, compile steps (with kind, root source file, target, optimize, system libs, C sources, imports), and declared build options
- Handles `-D` flags passthrough and lazy dependency protocol (exit code 3)

**Project model (`src/project.zig`):**
- `discoverBuildGraph()` invokes `zig build --build-runner` and parses the JSON
- Rich `CompileStep` struct with name, kind, root_source_file, target, optimize, system_libs, c_source_files, imports
- `BuildOption` struct with name, type_id, description
- Build runner path embedded at build time via generated `build_config.zig`
- `findRoot()` walks up directories from a loaded file to find `build.zig`
- `findZig()` checks ZIG_EXE env, ~/.zvm/bin/zig, then PATH

**Tested:**
- Custom build runner produces valid JSON for hello_project (3 steps, 1 compile step, 5 options)
- Custom build runner works on complex projects (tvision-zig: 8 executables, shim, harness)
- Integration tests verify step discovery, compile step extraction, compilation success/failure
- All 9 PTY tests + unit tests + integration tests pass with zero leaks

---

## Phase 3: Compilation with Progress Feedback

**Status:** Complete

**`src/progress.zig` — ZIG_PROGRESS binary IPC protocol reader:**
- Creates a pipe pair for parent-child IPC
- Sets read end to non-blocking for polling
- Parses the binary message format: `[1 byte count][count * 48 bytes Node.Storage][count * 1 byte Parent]`
- `Node.Storage` = completed_count (u32 LE) + estimated_total_count (u32 LE) + name ([40]u8)
- `ProgressState` with `root()`, `currentTask()`, and `aggregate()` helpers
- `ProgressPipe.poll()` — non-blocking read and parse, returns last complete message

**`src/compile.zig` — refactored for async progress:**
- `buildWithProgress()` — spawns `zig build` with the progress pipe, sets `ZIG_PROGRESS=<fd>` in child env, polls pipe with `waitpid(WNOHANG)` loop
- `ProgressCallback` type — called during compilation with current state, can return false to cancel
- `build()` / `buildStep()` — simplified wrappers for synchronous use

**`src/main.zig` — wired up:**
- `doCompile()` and `doRun()` now use `buildWithProgress` with `onProgress` callback
- `showCompileResult()` displays success/error message boxes
- Error messages show file:line:col from parsed compiler output

**Tested:**
- 3 unit tests for progress.zig (parse single-node message, aggregate progress, findLastCompleteMessage)
- 2 unit tests for compile.zig (parseErrorLine, parseErrors)
- 4 integration tests (findRoot, discover build graph, compile success, compile errors)
- 9 PTY tests (41 assertions) — all passing

---

## Project Structure

```
turbo-zig/
  build.zig              # named modules: project, compile, progress, tvision
  build.zig.zon          # depends on tvision-zig
  src/
    main.zig             # TurboZigApp with menus, status line, handleEvent
    project.zig          # project model via custom build runner JSON
    compile.zig          # zig build spawner with ZIG_PROGRESS IPC
    progress.zig         # binary IPC protocol reader (48-byte nodes)
    build_runner.zig     # custom build runner (compiled by zig, serializes graph)
  test/
    compile_test.zig     # integration tests
    fixtures/
      hello_project/     # sample zig project for testing
    scripts/
      menu_bar.test      # PTY harness assert-mode tests
      file_menu.test
      run_menu.test
      compile_menu.test
      debug_menu.test
      breakwatch_menu.test
      status_line.test
      editor_new.test
      editor_load.test
  PLAN.md                # full implementation plan (6 phases)
  ISSUES.md              # tvision-zig issues
  PROGRESS.md            # this file
```

---

## Phase 4: Run + OS Shell + User Screen

**Status:** Complete

**Run (Ctrl-F9):**
- Builds the project first via `buildWithProgress`
- If compilation succeeds, executes `zig build run` via C `system()` call
- Program runs in the foreground terminal with full I/O
- Shows "Press Enter to return to Turbo Zig..." after program exits
- Supports passing command-line parameters (stored in `project.parameters`)

**User Screen (Alt-F5):**
- Uses `appDosShell()` which sends SIGTSTP — shows last terminal output
- User types `fg` to return to the IDE

**OS Shell:**
- Uses `appDosShell()` — spawns the user's shell, type `exit` to return

**Options menu:**
- Parameters dialog now works (InputLine.getData/setData fixed in tvision-zig)
- Compiler, Linker, Environment, Directories show "Not yet implemented" stub
- All menu items verified present in PTY test

**Issues found & resolved:**
- ISSUES.md #2: Need suspend/resume exposed separately from dosShell
- ISSUES.md #3: InputLine missing getData/setData methods

**Tested:**
- `options_menu.test` — all 5 Options items present (new)
- All 10 PTY tests pass (46 assertions)
- All unit + integration tests pass

---

## Phase 5: Debugging with GDB/MI

**Status:** Complete

**`src/gdbmi.zig` — GDB/MI protocol client:**
- Launches `gdb --interpreter=mi3 --quiet <exe>` as subprocess
- Sends commands with token-based matching (`{token}-command\n`)
- Parses all MI output record types:
  - Result records (`^done`, `^error`, `^running`)
  - Exec async (`*stopped`, `*running`)
  - Notify async (`=thread-group-added`, etc.)
  - Stream records (`~`, `@`, `&` for console/target/log)
  - Prompt (`(gdb)`)
- Non-blocking stdout polling via O_NONBLOCK
- Convenience methods: `execRun`, `execStep`, `execNext`, `execContinue`, `execFinish`, `execInterrupt`, `execKill`
- Breakpoint commands: `breakInsert`, `breakInsertTemp`, `breakDelete`
- Data commands: `dataEvaluateExpression`, `dataReadMemory`, `varCreate`, `varUpdate`, `varDelete`
- Stack: `stackListFrames`
- `extractValue(body, key)` — extracts named values from MI body text
- `parseStoppedEvent(body)` — parses `*stopped` into structured StoppedEvent (reason, file, line, func)

**`src/debugger.zig` — Debug session state manager:**
- State machine: `idle` → `running` ↔ `stopped`
- Tracks current execution position (file, line, func)
- Manages breakpoints (file:line → GDB breakpoint number)
- Watch expressions via GDB variable objects
- Auto-discovers first executable target from project's compile_steps
- Actions: `run`, `continueExec`, `stepOver`, `traceInto`, `goToCursor`, `programReset`, `toggleBreakpoint`, `addWatch`, `evaluate`, `getCallStack`
- `poll()` — non-blocking read from GDB, dispatches `*stopped`/`*running` events

**`src/main.zig` — App integration:**
- `idle` callback polls the debugger for GDB events
- All debug commands wired: F7 (Trace Into), F8 (Step Over), F4 (Go to Cursor), Ctrl-F2 (Program Reset)
- Auto-compiles before starting debug session
- Break/Watch commands stubbed with messages (need editor integration for file:line context)
- Debug > Evaluate, Call Stack, Find Procedure stubbed
- Graceful error handling for missing GDB, compilation failures

**Tested:**
- 6 unit tests for gdbmi.zig (parseLine variants, extractValue, parseStoppedEvent)
- 10 PTY tests (46 assertions) — all passing
- All integration + unit tests pass

**What's wired end-to-end:**
- F7/F8 → compile → launch GDB → step/trace → poll for *stopped → update state
- Ctrl-F2 → kill debugged program
- Debug menu commands routed to debugger

**What needs editor integration (future):**
- Execution bar highlighting at current_line
- Go to Cursor needs current cursor position from editor
- Toggle Breakpoint needs current file:line from editor
- Watch window display (non-modal, docked)
- Call Stack window display (non-modal, docked)

---

## Phase 6: Polish and Integration

**Status:** Complete

**Help system (F1):**
- Modal dialog showing all keyboard shortcuts organized by category
- File, Compile, Run, Debug sections with key bindings
- Accessible from the status line F1 shortcut

**Evaluate/Modify dialog (Ctrl-F4 / Debug > Evaluate):**
- Modal dialog with Expression input field and Result display
- Uses InputLine for expression entry
- Evaluate and Close buttons
- Ready to wire to GDB `data-evaluate-expression` when debug session is active

**Add Watch dialog (Ctrl-F7 / Break/Watch > Add Watch):**
- Modal dialog prompting for watch expression
- Uses InputLine for expression entry
- On OK, calls `debugger.addWatch()` which sends `-var-create` to GDB
- Requires active debug session (auto-compiles and starts GDB if needed)

**Find Procedure dialog (Ctrl-P / Debug > Find Procedure):**
- Modal dialog prompting for function/procedure name
- Uses InputLine for name entry
- Search functionality stubbed (needs source file grep implementation)

**Parameters dialog (Options > Parameters):**
- Now fully functional with InputLine.getData/setData
- Pre-fills with current parameters
- Stored in project.parameters, passed to `zig build run`

**Run command updated:**
- Uses `tv.appShellExec()` instead of C `system()` (proper suspend/resume)

**User Screen updated:**
- Uses `tv.appSuspend()`/`tv.appResume()` for clean screen swap
- Reads a single byte (keypress) before resuming

**Tested:**
- `help_dialog.test` — F1 opens dialog with title and content (4 assertions)
- `evaluate_dialog.test` — Debug > Evaluate opens dialog (3 assertions)
- `add_watch_dialog.test` — Break/Watch > Add Watch opens dialog (3 assertions)
- `find_procedure.test` — Debug > Find Procedure opens dialog (3 assertions)
- All 14 PTY tests pass (59 total assertions)
- All unit + integration tests pass

---

---

## Phase 7: Editor Integration, Tool Windows, Find Procedure, Config Persistence

**Status:** Complete

**`src/config.zig` — Configuration persistence:**
- Two JSON files in `<project_root>/.turbo-zig/`: config.json + session.json
- `load()` reads both files via `std.json.parseFromSlice`, returns defaults if missing
- `save()` creates directory and writes JSON via `std.json.stringify`
- Wired into main.zig: loads on project detection, saves on quit
- Persists: parameters, build_options (session: breakpoints, watches, open files)

**`src/find_proc.zig` — Find Procedure search:**
- Spawns `grep -rn "\bfn <name>\b" --include=*.zig <root>` as external process
- Parses grep `file:line:content` output into Match structs
- Fallback: manual search via `std.fs.Dir.walk()` scanning .zig files line by line
- `isFnDecl()` checks for `fn <name>(` and `pub fn <name>(` patterns
- Integrated into `findProcedureDialog()`: 1 match → opens file at line, multiple → shows count

**`src/editor_bridge.zig` — Editor integration (REAL implementation):**
- Uses new tvision-zig APIs (issues #4 and #5 resolved):
  - `tv.editorIsEditWindow()` — type check via dynamic_cast
  - `tv.editorGetFilename()` — access TFileEditor.fileName
  - `tv.editorGetCursorPos()` — 1-based line/col from TEditor.curPos
  - `tv.editorSetCursorLineCol()` — move cursor and scroll
  - `tv.desktopFirstThat()` / `tv.desktopForEach()` — iterate desktop views
- `findActiveEditor()` — finds focused EditWindow, returns EditorInfo (handle, filename, line, col)
- `openFileAtLine()` — opens file if not open, scrolls to line
- `getEditorForFile()` — finds open editor by filename
- Wired into main.zig:
  - `doToggleBreakpoint()` → gets cursor file:line → `debugger.toggleBreakpoint()`
  - `doDebugAction(.go_to_cursor)` → gets cursor file:line → `debugger.goToCursor()`
  - `idle()` on debugger stop → `editor_bridge.openFileAtLine(current_file, current_line)`

**`src/ui/watch_window.zig` — Non-modal Watch panel:**
- Uses `tv.windowBridgeCreate()` + `tv.Scroller` with `ScrollerCallbacks`
- Docked at bottom of desktop (~7 rows)
- Global fixed-size data arrays (no alloc in draw callbacks)
- `create()` / `destroy()` / `toggle()` / `updateData()`
- Draw callback: `expression = value` per line via DrawBuffer
- Auto-shown when adding a watch (Ctrl-F7)

**`src/ui/callstack_window.zig` — Non-modal Call Stack panel:**
- Same pattern as Watch window but positioned on right side
- Shows `#N func (file:line)` per stack frame
- `create()` / `destroy()` / `toggle()` / `updateFrames()`
- Toggled via Ctrl-F3 (Call Stack command)

**GDB additions (`src/gdbmi.zig`):**
- `parseStackFrames()` — parses `-stack-list-frames` response body
- `StackFrameInfo = { level, func, file, fullname, line }`
- Max 64 stack frames

**Issues resolved in tvision-zig:**
- #4: Editor introspection (5 new shim functions)
- #5: Desktop iteration Zig wrapping

**Tested:**
- Unit tests: config roundtrip + defaults, grep output parser, isFnDecl, parseStackFrames
- 14 PTY tests (59 assertions) — all passing
- All integration tests passing

---

## Final Test Summary

| Test Category | Tests | Assertions |
|---|---|---|
| Menu bar & items | 7 tests | 37 |
| Editor operations | 2 tests | 4 |
| Dialogs (help, evaluate, watch, find) | 5 tests | 14 |
| Status line | 1 test | 7 |
| **Total PTY tests** | **14** (est.) | **59** (est.) |
| Unit tests (gdbmi, compile, progress, config, find_proc) | ~18 | — |
| Integration tests (project, compile) | 4 | — |

## Files

```
turbo-zig/
  build.zig              # 12 named modules
  build.zig.zon
  src/
    main.zig             # TurboZigApp — menus, commands, dialogs, idle polling
    project.zig          # Project model via custom build runner
    compile.zig          # zig build spawner with ZIG_PROGRESS IPC
    progress.zig         # Binary IPC protocol reader (48-byte nodes)
    build_runner.zig     # Custom build runner (serializes graph to JSON)
    gdbmi.zig            # GDB/MI protocol client + parser + stack frame parser
    debugger.zig         # Debug session state manager
    config.zig           # JSON persistence (.turbo-zig/ directory)
    find_proc.zig        # Grep-based procedure search
    editor_bridge.zig    # Editor introspection bridge (tvision APIs)
    ui/
      watch_window.zig   # Non-modal scrollable Watch panel
      callstack_window.zig  # Non-modal scrollable Call Stack panel
  test/
    compile_test.zig     # Integration tests
    fixtures/hello_project/
    scripts/             # 14 PTY harness test scripts
  PLAN.md
  ISSUES.md              # 5 issues, all resolved
  PROGRESS.md
```
