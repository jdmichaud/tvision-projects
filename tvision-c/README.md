# tvision-c

A C99 rewrite of [magiblot/tvision](https://github.com/magiblot/tvision), the modern port of Borland's Turbo Vision TUI framework. Builds text-mode user interfaces with windows, menus, dialogs, buttons, editors, and more.

Every character in this project has been produced by Claude Opus 4.6.

## Building

```bash
cmake -B build
cmake --build build
```

Debug mode (the default) enables AddressSanitizer and UndefinedBehaviorSanitizer automatically. For a release build without sanitizers:

```bash
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build
```

Tests run automatically as part of the build. To run manually:

```bash
ASAN_OPTIONS=detect_leaks=0 ./build/tvision-c-test
```

Build options:

```bash
cmake -B build -DTV_BUILD_EXAMPLES=OFF   # skip examples
cmake -B build -DTV_BUILD_TESTS=OFF      # skip tests
```

### Requirements

- C99 compiler (GCC or Clang)
- CMake 3.10+
- ncurses development headers (`libncursesw5-dev` or `ncurses-devel`)

### Running examples

```bash
./build/examples/hello                   # Hello World with menu bar
./build/examples/tvdemo/tvdemo           # Comprehensive demo app
./build/examples/tvedit/tvedit [files]   # Text editor (open files from CLI)
./build/examples/tvdir/tvdir             # Directory browser with tree view
```

- `Alt+letter` opens menus (e.g., Alt+F for File)
- `Alt+X` exits any example
- Mouse clicks work on menus, buttons, scrollbars, and window title bars
- Drag windows by clicking and holding the title bar
- Resize windows by dragging the bottom corners
- Mouse wheel scrolls in scrollable views

## What works

### tvdemo
- File menu: Open (file viewer), DOS Shell, Exit
- Menus: About dialog, Puzzle, Calendar, Calculator, ASCII Table, Event Viewer
- Dialogs: Mouse options, Background pattern chooser, Colors dialog (16-color palette editor)
- Window management: Tile, Cascade, Next, Previous, Close, Zoom, Size/Move
- Change Directory dialog

### tvedit
- Multi-file text editor with command-line file opening
- File I/O: Open (file dialog), New, Save, Save As
- Editing: Cut, Copy, Paste, Clear, Undo
- Find and Replace dialogs with case/whole-word options
- Change Directory, DOS Shell
- Window management: Tile, Cascade, Zoom, Size/Move

### tvdir
- Two-pane directory browser: tree view (left) + file list (right)
- Recursive directory scanning with "Please Wait" progress popup
- File details: name, size, date/time, permissions
- Keyboard and mouse navigation
- Multiple windows, scrolling with mouse wheel

## Project structure

```
include/tvision/          17 public headers
  tv.h                    Main umbrella header
  ttypes.h                Core types: TStringView, TPoint, TRect
  tkeys.h                 Key constants and TKey
  events.h                TEvent, KeyDownEvent, MouseEventType
  colors.h                Color types (RGB, BIOS, XTerm, TermColor)
  scrncell.h              TCellChar, TScreenCell (screen buffer cells)
  views.h                 TObject, TView, TGroup, TWindow, TFrame
  dialogs.h               TDialog, TButton, TInputLine, TLabel, TStaticText,
                           TScrollBar, TScroller, TCluster, TListViewer, TListBox
  collections.h           TCollection, TSortedCollection, TStringCollection
  editors.h               TEditor (gap-buffer text editor)
  textview.h              TTerminal (circular-buffer text viewer)
  menus.h                 TMenuItem, TMenu, TMenuView, TMenuBar, TMenuBox
  outline.h               TNode, TOutlineViewer (tree view widget)
  app.h                   TApplication, TProgram, TDeskTop, TStatusLine, TScreen
  drawbuf.h               TDrawBuffer, TPalette, TCommandSet
  ttext.h                 Text measurement, codepage translation, cell drawing
  internal/               Platform headers (terminal backend, UTF-8, base64)

source/
  platform/               31 files: ncurses input/display, ANSI output,
                           SGR mouse parsing, key parsing, clipboard, colors
  tvision/                91 files: application framework, views, windows,
                           frames, dialogs, buttons, input lines, scrollbars,
                           menus, status line, editor, file editor, outline
                           viewer, color selector/dialog, collections, file
                           dialog, change-dir dialog, message box

test/                     138 tests across 20 test files (~5000 lines)
examples/                 8 translated example applications + hello
```

## Statistics

- **24,000+** lines of C99 library source (122 files)
- **138** tests covering views, dialogs, menus, mouse, scrolling, editor, resize, window management, clusters, color, and more
- **8** example applications faithfully translated from C++

## Sanitizers

Debug builds (the default) automatically enable:

- **AddressSanitizer**: buffer overflows, use-after-free, double-free, heap/stack out-of-bounds
- **UndefinedBehaviorSanitizer**: signed overflow, null dereference, misaligned access

ASAN output is directed to `/tmp/tvision-asan.*` files to avoid corrupting the ncurses terminal display.

## C++ to C99 translation

| C++ | C99 |
|-----|-----|
| `class TView` | `struct TView` + `TViewVTable` function pointers |
| `new TDialog(...)` | `calloc` + `tdialog_init(...)` |
| `view.handleEvent(ev)` | `vtable->handleEvent(view, &ev)` |
| `virtual press(item)` | `self->press(self, item)` function pointer on struct |
| `TStringView` | `struct TStringView { const char *str; size_t len; }` |
| `operator+` (menus) | `tmenuitem_chain(a, b)` |
| Google Test | `TEST()`, `EXPECT_EQ()`, `ASSERT_TRUE()` |

See [tvision.md](tvision.md) for full API documentation.

## Tests

138 tests covering: base64, UTF-8, key codes, timer queue, signal handler,
terminal I/O (CSI/Kitty/Win32), Far2l, TText, endianness, screen cells,
TEditor (line endings, cursor, drawing, selection, double-width/combining chars),
TEditWindow (initialization, drawing, file loading), TMenuView, menu execution (14 tests),
palette chain (7 tests), mouse input/SGR parsing (13 tests), dialog rendering (8 tests),
scrollbar rendering/dispatch (8 tests), scroll integration (3 tests), wheel scrolling (4 tests),
window close/zoom (7 tests), resize overflow (2 tests), outline draw (3 tests),
file row formatting (4 tests), tvdemo components (11 tests), cluster virtual dispatch (4 tests).

## License

Same as the original tvision project. See the `COPYRIGHT` file in the parent
tvision directory.
