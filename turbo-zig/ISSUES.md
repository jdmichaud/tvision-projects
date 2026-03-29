# tvision-zig Issues

## ~~1. Library artifacts not exposed to downstream consumers~~ SOLVED

**Problem:** When turbo-zig depends on tvision-zig via `build.zig.zon`, it can
access `tv_dep.module("tvision")` but cannot access `tv_dep.artifact("tvision-shim")`
or the upstream tvision C++ library.

**Fix applied:** The tvision module now carries its link dependencies via
`tv_module.linkLibrary(shim_lib)`, `tv_module.linkLibrary(tv_artifact)`,
`tv_module.linkSystemLibrary("ncursesw", .{})`, and `tv_module.linkSystemLibrary("c++", .{})`.

Downstream consumers only need:
```zig
exe.root_module.addImport("tvision", tv_dep.module("tvision"));
```

No manual `linkLibrary` or `linkSystemLibrary` calls required.

## ~~2. Need suspend/resume and shell-exec exposed in tvision-zig~~ SOLVED

**Problem:** To implement Run (execute the user's compiled program in the
foreground terminal), the IDE needs to suspend the TUI, execute a command,
and resume.

**Fix applied:** Three new functions added to tvision-zig:
- `tv.appSuspend()` — suspend the TUI (calls `TApplication::suspend()`)
- `tv.appResume()` — resume the TUI (calls `TApplication::resume()`)
- `tv.appShellExec(cmd)` — suspend, `system(cmd)`, resume, redraw; returns exit code

## ~~3. InputLine missing getData/setData methods~~ SOLVED

**Problem:** `tv.InputLine` only has `init()` — no way to read/write content.

**Fix applied:**
- `tv.InputLine.getData(il)` — returns `[*:0]const u8` pointing to the field's content
- `tv.InputLine.setData(il, text)` — sets the field's text, selects all, and redraws

## ~~4. Editor introspection APIs needed for debugger integration~~ SOLVED

**Problem:** The debugger needs to interact with editor windows (open files,
scroll to lines, read cursor position, check if a view is an EditWindow).

**Fix applied:** Five new functions in tvision-zig:
- `tv.editorIsEditWindow(view)` — returns `bool`, uses `dynamic_cast` internally
- `tv.editorGetFilename(ew)` — returns `?[*:0]const u8` (the `TFileEditor::fileName`)
- `tv.editorGetCursorPos(ew)` — returns `Point` with 1-based `.y` (line) and `.x` (col)
- `tv.editorSetCursorLineCol(ew, line, col)` — moves cursor (1-based), scrolls to make visible
- `tv.editorGetLineCount(ew)` — returns total lines in editor buffer

## ~~5. Desktop iteration not exposed in Zig API~~ SOLVED

**Problem:** The C shim had `tv_desktop_for_each` and `tv_desktop_first_that`
but they weren't wrapped in the Zig API.

**Fix applied:**
- `tv.ForEachFunc` — callback type `*const fn (?*anyopaque, ?*anyopaque) callconv(.c) c_int`
- `tv.desktopForEach(callback, arg)` — iterate all desktop views
- `tv.desktopFirstThat(pred, arg)` — find first view matching predicate

## ~~6. Editor selection/line-pointer APIs for execution bar highlighting~~ SOLVED

**Problem:** Debugger needs to highlight the current execution line via selection.

**Fix applied:**
- `tv.editorSetSelection(ew, sel_start, sel_end)` — set selection range (clears when start == end), auto-redraws
- `tv.editorLineStart(ew, line)` — buffer position of line start (0-based line number)
- `tv.editorLineEnd(ew, line)` — buffer position of line end

## ~~7. SubMenu `.line()` separator causes crash in chained menus~~ SOLVED

**Root cause:** tvision's `newLine()` creates a `TMenuItem` with
`name = nullptr`. When compiled with Zig's Clang toolchain, null name
pointers in the menu item linked list cause memory corruption during menu
interaction in chained submenus.

**Fix applied:** `tv_menu_newline()` in `tvision_shim.cpp` now creates
separators with a non-null empty string name (`""`), `command = 0xFFFF`,
and `disabled = true`. Separators render as blank lines instead of
horizontal rules — menu functionality is fully preserved.

## ~~8. StaticText needs setText for dynamic content updates~~ SOLVED

**Problem:** `TStaticText` had no way to change content after creation.

**Fix applied:**
- `tv.StaticText.setText(st, text)` — updates the text content and redraws
- Uses a derived accessor class to bypass the `protected` member access
