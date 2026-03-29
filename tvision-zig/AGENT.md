# tvision-zig Developer Guide

## Project Structure

```
tvision-zig/
  build.zig              # Build: examples + PTY test harness
  build.zig.zon          # Depends on tvision-zig-pkg (local path)
  README.md              # User-facing documentation
  src/
    shim/
      tvision_shim.h     # C API header (extern "C" wrappers for tvision C++)
      tvision_shim.cpp   # Bridge classes + wrapper implementations
    tvision.zig          # Root Zig module — all public API exports
    c.zig                # @cImport of tvision_shim.h (PRIVATE)
    app.zig              # Application comptime generic, desktop, app helpers
    view.zig             # View comptime generic (custom draw/handleEvent)
    window.zig           # Window comptime generic (custom getPalette/sizeLimits)
    rect.zig             # Rect, Point
    event.zig            # Event opaque type (what, command, infoInt, clear)
    menu.zig             # SubMenu, MenuItem, Menu, MenuBarBridge
    statusline.zig       # StatusDef builder
    controls.zig         # Button, StaticText, InputLine, Label, CheckBoxes, etc.
    dialog.zig           # Dialog wrapper
    drawbuf.zig          # DrawBuffer (moveStr, moveChar)
    scrollbar.zig        # ScrollBar, Scroller, ScrollerCallbacks
    outline.zig          # Node, Outline (tree view)
    stddlg.zig           # FileDialog, ChDirDialog, FileWindow
    colorsel.zig         # ColorItem, ColorGroup, ColorDialog
    msgbox.zig           # messageBox
    keys.zig             # Key code constants (kbAltX, kbF3, etc.)
    commands.zig         # Command/event constants (cmQuit, evCommand, etc.)
  examples/
    hello.zig            # Menu, status line, modal dialog
    palette/main.zig     # Custom color palettes
    mmenu/main.zig       # Dynamic multi-menu switching
    tvdemo/main.zig      # Full demo: puzzle, calendar, calc, ASCII, colors, file viewer
    tvedit/main.zig      # Text editor
    tvdir/main.zig       # Directory browser (outline tree + file list)
    tvforms/main.zig     # Form data entry (input fields, checkboxes, radio buttons)
    tvhc/main.zig        # Help file compiler (CLI)
  test/
    compare.sh           # Level 1: idle-state byte comparison vs C++ originals
    pty_harness.zig      # Level 2+3: PTY harness (compare + assert modes)
    vt_screen.zig        # Minimal VT100 parser (80x25 screen buffer)
    run_pty_tests.sh     # Runs all PTY tests (auto-detects mode)
    README.md            # Testing documentation
    scripts/
      hello.test                # Compare: menu open, dialog, exit
      hello_assert.test         # Assert: menu items, dialog buttons, text
      palette.test              # Compare: about, palette window
      tvedit.test               # Compare: file menu, new editor, typing
      tvedit_editor_api.test    # Assert: open editor, type text, verify
      tvdemo.test               # Compare: full tvdemo walkthrough
      tvdemo_colors.test        # Compare: color dialog navigation
      tvdemo_colors_assert.test # Assert: all 7 color groups present
      tvdemo_shell.test         # Assert: DOS Shell, menus, Event Viewer
      tvforms_inputline.test    # Assert: form labels (Name, Company, Phone)
```

## Hard Rules

- **Examples must NEVER use `tv.c.*`** — the `c` module is private. All tvision
  functionality goes through the Zig wrappers in `src/tvision.zig` and submodules.

- If a C shim function has no Zig wrapper yet, **add the wrapper first**, then
  use it from the example.

- **Downstream consumers** (like turbo-zig) file issues in their own ISSUES.md
  when they need new tvision-zig APIs. Changes to tvision-zig are made here only.

## Build & Test

```bash
zig build                        # build all examples
zig build test-harness           # build PTY test harness

bash test/compare.sh             # idle-state comparison vs C++ originals
bash test/run_pty_tests.sh       # all PTY tests (compare + assert)
bash test/run_pty_tests.sh hello # tests matching "hello"

# Direct harness usage:
./zig-out/bin/pty_harness test/scripts/hello.test cpp_bin zig_bin  # compare
./zig-out/bin/pty_harness test/scripts/hello_assert.test zig_bin   # assert
```

## Testing

Three levels — see `test/README.md` for full documentation.

1. **Idle-state** (`compare.sh`) — fast byte comparison of initial screen
2. **Compare mode** (`pty_harness <script> <cpp> <zig>`) — VT100-parsed screen comparison after interactions
3. **Assert mode** (`pty_harness <script> <app>`) — check specific text at screen positions, no C++ reference needed

## Architecture

```
Zig app  →  Zig wrapper (src/*.zig)  →  @cImport C shim  →  C++ bridge  →  tvision
```

Bridge classes (`TVAppBridge`, `TVWindowBridge`, `TVViewBridge`, etc.) store
Zig function pointers and delegate virtual calls. The bridge **always calls
the base class after the Zig callback** for proper event routing.

### Adding a new tvision feature

1. Add `extern "C"` function to `tvision_shim.h` + implement in `tvision_shim.cpp`
2. Add Zig wrapper in the appropriate `src/*.zig` module
3. Export from `src/tvision.zig`
4. Add a PTY assert test in `test/scripts/`

### Module carries link deps

The tvision module carries its link dependencies (`shim_lib`, `tv_artifact`,
`ncursesw`, `c++`) via `linkLibrary`/`linkSystemLibrary` on the module.
Downstream consumers only need:

```zig
exe.root_module.addImport("tvision", tv_dep.module("tvision"));
```
