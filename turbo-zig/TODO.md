# Turbo Zig — Remaining Work

## Functional Gaps

### High Priority (core debugging experience)

1. **Evaluate dialog live evaluation (Ctrl-F4)**
   Dialog opens but doesn't call GDB `data-evaluate-expression` or display
   results. Need to send the expression, wait for the result record, and
   update the Result field.

2. **Watch window live updates**
   Watches are created via GDB `-var-create` but values aren't fetched after
   each debugger stop. Need to call `-var-update *` on each `*stopped` event,
   parse the changelist, and call `watch_window.updateData()`.

3. **Call Stack live updates**
   Window exists but isn't populated. Need to auto-request
   `-stack-list-frames` on each `*stopped` event, parse the response via
   `gdbmi.parseStackFrames()`, and call `callstack_window.updateFrames()`.

4. **Execution bar highlighting** — PARTIALLY DONE
   `editor_bridge.setExecutionBar()` / `clearExecutionBar()` implemented.
   Uses TEditor selection mechanism (selStart/selEnd) to highlight the
   stopped line. Wired into idle callback (set on *stopped, clear on resume/
   step/reset). Needs tvision-zig ISSUES.md #6 (editorSetSelection,
   editorLineStart, editorLineEnd) to be resolved for the selection to
   actually render. The logic and tests are in place.

5. ~~**Error navigation after compilation**~~ DONE
   On failure, opens the first error's file at the error line via
   `editor_bridge.openFileAtLine()` before showing the message box.

### Medium Priority (completeness)

6. **Delete Watch / Edit Watch / Remove All Watches**
   Currently stubbed. Need to call `debugger.gdb.varDelete()` and update the
   watch window. Edit Watch should re-prompt with current expression.

7. **Clear All Breakpoints / View Next Breakpoint**
   Currently stubbed. Clear All needs to iterate `debugger.breakpoints` and
   call `breakDelete` for each. View Next should cycle through breakpoint
   locations and navigate to each.

8. ~~**Save All (cmSaveAll)**~~ DONE
   Iterates open editor windows via `tv.desktopForEach()`, sends `cmSave`
   to each EditWindow.

9. **Session persistence (breakpoints, watches, open files)**
   `config.zig` saves parameters but doesn't yet save/restore breakpoints,
   watches, or the list of open files. The structs are defined
   (`BreakpointEntry`, session.watches, session.open_files`) — just need to
   populate them from debugger state on save and restore on load.

10. **Options dialogs (Compiler, Linker, Environment, Directories)**
    All stubbed as "Not yet implemented". Need InputLine-based dialogs:
    - Compiler: optimization level dropdown, build mode
    - Linker: strip, link flags
    - Environment: tab size, auto-save preferences
    - Directories: source paths, output dir, zig executable path

### Low Priority (nice to have)

11. **Memory window (hex viewer)**
    From PLAN.md Phase 5.8. Uses `-data-read-memory-bytes` to display memory
    in hex+ASCII grid. Needs a custom View with draw callback.

12. **Syntax highlighting**
    tvision's TEditor doesn't support syntax highlighting natively. Would
    require either a custom editor view or upstream tvision changes. Major
    undertaking.

## Architectural Debt

13. ~~**Run command rebuilds unnecessarily**~~ DONE
    Now executes `./zig-out/bin/<exe>` directly using the first executable
    target from `project.compile_steps`.

14. ~~**`.gitignore` for `.turbo-zig/`**~~ DONE
    turbo-zig's own `.gitignore` excludes `.turbo-zig/`. Additionally,
    `config.save()` auto-creates `.turbo-zig/.gitignore` with `*` to
    ignore all contents in user projects.

15. **Build runner `-D` option handling**
    The custom build runner does basic `-D` passthrough but doesn't handle all
    option types (enums, paths, etc.) robustly. Should mirror the default
    build runner's option parsing more closely.

16. **Debugger token matching**
    `debugger.zig` sends GDB commands but doesn't match result tokens to
    specific requests. Should track pending command tokens to properly route
    responses (e.g., stack frames result → callstack window, var-update
    result → watch window).
