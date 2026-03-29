# Agent Instructions for tvision-c

C99 rewrite of Borland's Turbo Vision TUI framework. See [tvision.md](tvision.md) for API docs.

## Build

```bash
cmake -B build && cmake --build build       # Debug (default) — ASAN + UBSan enabled
cmake -B build -DCMAKE_BUILD_TYPE=Release   # Release — no sanitizers
ASAN_OPTIONS=detect_leaks=0 ./build/tvision-c-test   # 138 tests
./build/examples/hello                                # Hello World TUI
./build/examples/tvdir/tvdir                          # Directory browser
./build/examples/tvdemo/tvdemo                        # Comprehensive demo
./build/examples/tvedit/tvedit [file ...]             # Text editor
```

## Sanitizers

Debug builds automatically enable AddressSanitizer + UndefinedBehaviorSanitizer.
All examples and tests get sanitizers via linking against the library.
ASAN output goes to `/tmp/tvision-asan.*` files (to avoid corrupting the ncurses terminal).
Leak detection is disabled for the test runner. To check leaks:
```bash
ASAN_OPTIONS=detect_leaks=1 ./build/tvision-c-test
```

## Project layout

- `include/tvision/` — 17 public headers
- `source/platform/` — 31 files: terminal backend (ncurses, ANSI output, SGR mouse, key parsing)
- `source/tvision/` — 91 files: core library (views, windows, dialogs, menus, editor, outline viewer, color selector)
- `test/` — 138 tests across 20 test files, custom framework in test.h + main.c
- `examples/` — 8 translated examples (tvdemo, tvedit, tvdir, tvforms, tvhc, mmenu, palette, avscolor) + hello.c

## C99 conventions

**Inheritance**: embed base struct as first member:
```c
struct TDialog { TWindow window; };      // TDialog "extends" TWindow
struct TWindow { TGroup group; ... };    // TWindow "extends" TGroup
struct TGroup  { TView view; ... };      // TGroup "extends" TView
struct TView   { TObject base; ... };    // TView "extends" TObject
```

**Virtual dispatch**: vtable struct of function pointers, assigned in init:
```c
static TViewVTable my_vtable;
// Copy base vtable, override specific functions
memcpy(&my_vtable, base_vtable, sizeof(TViewVTable));
my_vtable.draw = my_draw_dispatch;
my_vtable.handleEvent = my_handle_event_dispatch;
self->view.base.vtable = (const TObjectVTable *)&my_vtable;
```

**Subclass virtual methods** (for C++ virtual methods not in the vtable):
Use function pointers directly on the struct. E.g. TCluster has:
```c
struct TCluster {
    TView view;
    ...
    void (*press)(TCluster *self, int item);     // overridden by TCheckBoxes, TRadioButtons
    Boolean (*mark)(TCluster *self, int item);
    void (*movedTo)(TCluster *self, int item);
};
```
TListViewer uses the same pattern for `getText`, `focusItemCb`, `isSelectedCb`, `handleEventCb`.

**Construction**: `calloc` + init function (init does NOT return pointer):
```c
TDialog *d = (TDialog *)calloc(1, sizeof(TDialog));
tdialog_init(d, tv_rect(10, 5, 50, 20), "Title");
// ... use ...
tdialog_destroy(d);
free(d);
```

**getColor convention**: C++ `getColor(0xHHLL)` → `lo=mapColor(LL)`, `hi=mapColor(HH)`.
The `.lo` attribute is for normal text fill, `.hi` is for shortcut/highlight characters.

## Key types

- `TColorAttr` is a struct wrapping `uint64_t` (use `tv_colorattr(idx)`, access `.value`)
- `TRect` is passed by value: `tv_rect(ax, ay, bx, by)`
- `Boolean` is `int` (True=1, False=0)
- `TAttrPair` has `.lo` and `.hi` — both `TColorAttr`

## Palette chain

Each view type has a palette (array of bytes) that maps local color indices to parent indices. `tview_map_color(view, index)` walks the chain:
1. Look up `index` in view's palette → get parent index
2. Chain to owner's `mapColor` with the parent index
3. At TProgram level, look up `cpAppColor[index-1]` for the BIOS color byte

## Mouse handling

- SGR mouse protocol (`\x1B[<btn;x;yM/m`) is enabled via `termio_mouse_on()`
- ncurses `mousemask()` is NOT used — ncurses intercepts SGR sequences and loses button state
- When ncurses returns `KEY_MOUSE` and `getmouse()` fails, the fallback parser reads remaining SGR bytes directly
- For ncurses CLICKED events (instant press+release), a pending mouse-up is scheduled for the next cycle
- Mouse events go through `teventqueue_get_mouse_event` → `convert_raw_mouse_event` → specific types (evMouseDown, evMouseUp, evMouseMove)

## Screen resize

- `SIGWINCH` sets `g_sigwinch_received` flag
- On next flush, new dimensions are stored in `g_pending_width/height` (NOT applied to `tscreen_screen_width/height`)
- `cmScreenChanged` event is emitted
- `tprogram_set_screen_mode(smUpdate)` → `tscreen_set_video_mode(smUpdate)` applies dimensions AND reallocates buffer atomically
- This prevents buffer overflow from size/buffer mismatch during the resize window

## Debug logging

`TV_LOG(fmt, ...)` macro in `include/tvision/internal/debuglog.h` writes to `/tmp/tvkeys.log`.
Called from tevent.c (key/mouse events), tprogram.c (mouse dispatch), terminal.c (SGR parsing).
Opened/closed by `tv_debug_log_open()`/`tv_debug_log_close()` in terminal init/destroy.

## Test framework

```c
TEST(Suite, Name) {
    EXPECT_EQ(actual, expected);       // cast to long long
    EXPECT_SV_EQ(sv1, sv2);           // TStringView compare
    ASSERT_TRUE(cond);                 // abort on fail
}
```
- Auto-registers via `__attribute__((constructor))`
- Globals in `test/main.c` — do NOT add `main()` to test files
- Tests run with `ASAN_OPTIONS=detect_leaks=0` in the build

## Reference

Original C++ source: `/home/jd/tvision-projects/tvision/`
