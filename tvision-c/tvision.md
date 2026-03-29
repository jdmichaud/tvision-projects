# tvision-c Developer Guide

A comprehensive guide to building text-mode user interfaces with tvision-c, the C99 port of Borland's Turbo Vision framework.

## Table of contents

- [Quick start](#quick-start)
- [Core concepts](#core-concepts)
- [Application framework](#application-framework)
- [Views and the view hierarchy](#views-and-the-view-hierarchy)
- [Events](#events)
- [Windows and dialogs](#windows-and-dialogs)
- [Menus](#menus)
- [Status line](#status-line)
- [Widgets](#widgets)
- [Collections](#collections)
- [Text editor](#text-editor)
- [Colors and palettes](#colors-and-palettes)
- [Screen cells and text rendering](#screen-cells-and-text-rendering)
- [Timer queue](#timer-queue)
- [Terminal I/O internals](#terminal-io-internals)
- [Porting from C++ tvision](#porting-from-c-tvision)
- [API reference index](#api-reference-index)

---

## Quick start

### Minimal application

```c
#include <tvision/tv.h>
#include <stdlib.h>

int main(void)
{
    TApplication app;
    tapplication_init(&app);
    tapplication_run(&app);
    tapplication_destroy(&app);
    return 0;
}
```

This opens a terminal TUI with an empty desktop and exits on `Alt-X`.

### Hello World with menus

```c
#include <tvision/tv.h>
#include <stdlib.h>

enum { cmGreet = 100 };

static TMenuBar *my_menu_bar(TRect r)
{
    r.b.y = r.a.y + 1;
    TMenuBar *mb = (TMenuBar *)calloc(1, sizeof(TMenuBar));
    tmenubar_init(mb, r, tmenu_create(
        tmenuitem_create_submenu("~H~ello", kbAltH, 0,
            tmenu_create(
                tmenuitem_chain(
                    tmenuitem_create("~G~reet", cmGreet, kbAltG, 0, NULL),
                    tmenuitem_create("E~x~it", cmQuit, kbAltX, 0, "Alt-X")
                )
            )
        )
    ));
    return mb;
}

static TStatusLine *my_status_line(TRect r)
{
    r.a.y = r.b.y - 1;
    TStatusDef *def = tstatusdef_create(0, 0xFFFF, NULL);
    tstatusdef_add_item(def, tstatusitem_create("~Alt-X~ Exit", kbAltX, cmQuit));
    TStatusLine *sl = (TStatusLine *)calloc(1, sizeof(TStatusLine));
    tstatusline_init(sl, r, def);
    return sl;
}

int main(void)
{
    TApplication app;
    tapplication_init_ex(&app, my_status_line, my_menu_bar, NULL);
    tapplication_run(&app);
    tapplication_destroy(&app);
    return 0;
}
```

Build with:
```bash
gcc -std=c99 -o hello hello.c -I/path/to/tvision-c/include -L/path/to/tvision-c/build -ltvision-c -lncursesw -ltinfo
```

Or add to the CMake build system by placing the file in `examples/` and adding it to CMakeLists.txt.

---

## Core concepts

### Object model

tvision-c translates C++ classes to C structs using composition for inheritance:

```
TObject          Base with vtable pointer
  TView          Rectangular region on screen
    TGroup       Container of child views
      TWindow    Movable, resizable framed window
        TDialog  Modal dialog window
      TDeskTop   Application desktop
    TFrame       Window frame decoration
    TButton      Clickable button
    TInputLine   Text input field
    TStaticText  Static label
    TScrollBar   Scroll bar
    TMenuView    Menu display
      TMenuBar   Horizontal menu bar
      TMenuBox   Vertical dropdown menu
    TStatusLine  Status bar at bottom
    TEditor      Full text editor
    TTerminal    Scrolling text viewer
```

Each struct embeds its parent as the **first member**, so pointers are safely castable:

```c
TDialog *d = /* ... */;
TWindow *w = &d->window;          // upcast to TWindow
TGroup  *g = &d->window.group;    // upcast to TGroup
TView   *v = &d->window.group.view; // upcast to TView
```

### Construction and destruction

All views are allocated with `calloc` and initialized with a type-specific init function:

```c
TButton *btn = (TButton *)calloc(1, sizeof(TButton));
tbutton_init(btn, tv_rect(10, 5, 25, 7), "OK", cmOK, bfDefault);

// When done:
tbutton_destroy(btn);
free(btn);
```

Init functions take `TRect` **by value** (not pointer). They do NOT return the pointer.

When a view is inserted into a group, the group owns it and will destroy it:

```c
tgroup_insert(&dialog->window.group, (TView *)btn);
// btn is now owned by the dialog - don't free it separately
```

### Virtual dispatch

Polymorphism uses vtable structs. Each "class" has a vtable type and a static vtable instance:

```c
typedef struct TViewVTable {
    TObjectVTable base;
    void (*handleEvent)(TView *self, TEvent *event);
    void (*draw)(TView *self);
    TColorAttr (*mapColor)(TView *self, uchar index);
    void (*setState)(TView *self, ushort aState, Boolean enable);
    void (*changeBounds)(TView *self, TRect bounds);
    void (*shutDown)(TView *self);
    ushort (*getHelpCtx)(TView *self);
    Boolean (*valid)(TView *self, ushort command);
    void (*getEvent)(TView *self, TEvent *event);
    void (*putEvent)(TView *self, TEvent *event);
    void *(*getMessage)(TView *self, ushort what, ushort command, void *infoPtr);
    void (*sizeLimits)(TView *self, TPoint *minP, TPoint *maxP);
} TViewVTable;
```

To override behavior, create a custom vtable and assign it during init:

```c
static const TViewVTable my_vtable = {
    .base.destroy = (void(*)(TObject*))my_destroy,
    .handleEvent = (void(*)(TView*,TEvent*))my_handle_event,
    .draw = (void(*)(TView*))my_draw,
    // NULL entries use default behavior
};

void my_view_init(MyView *self, TRect bounds)
{
    tview_init(&self->view, bounds);
    self->view.base.vtable = (const TObjectVTable *)&my_vtable;
}
```

---

## Application framework

### TApplication

The top-level object. Initializes the terminal, creates the desktop, menu bar, and status line, then runs the event loop.

```c
TApplication app;

// Default init (empty menu bar, empty status line, default desktop):
tapplication_init(&app);

// Custom init with factory callbacks:
tapplication_init_ex(&app,
    my_status_line_factory,   // TStatusLine *(*)(TRect)
    my_menu_bar_factory,      // TMenuBar *(*)(TRect)
    NULL                      // TDeskTop *(*)(TRect), or NULL for default
);

tapplication_run(&app);       // enters the event loop
tapplication_destroy(&app);   // tears down terminal
```

### TProgram

The base of TApplication. Manages the event loop and global pointers:

```c
// Global pointers (read-only from application code):
extern TProgram    *tprogram_application;
extern TDeskTop    *tprogram_desktop;
extern TMenuBar    *tprogram_menu_bar;
extern TStatusLine *tprogram_status_line;
```

### TDeskTop

The main client area that fills the screen between the menu bar and status line. Windows and dialogs are inserted into the desktop:

```c
tgroup_insert(&tprogram_desktop->group, (TView *)my_window);
```

### TScreen

Static screen management. No instance needed — all functions and globals are module-level:

```c
extern ushort tscreen_screen_width;
extern ushort tscreen_screen_height;
extern TScreenCell *tscreen_screen_buffer;

void tscreen_init(void);       // opens terminal, raw mode, alt screen
void tscreen_destroy(void);    // restores terminal
void tscreen_flush_screen(void); // writes buffer to terminal
```

---

## Views and the view hierarchy

### TView

The base for all visible elements. Key fields:

```c
struct TView {
    TObject base;       // vtable pointer
    TView *next;        // circular linked list in parent group
    TView *owner;       // parent TGroup
    TPoint origin;      // position relative to owner
    TPoint size;        // width and height
    TPoint cursor;      // cursor position within view
    ushort state;       // sfVisible, sfFocused, sfSelected, etc.
    ushort options;     // ofSelectable, ofPreProcess, etc.
    ushort growMode;    // gfGrowHiX, gfGrowHiY, etc.
    ushort eventMask;   // which events this view accepts
    ushort helpCtx;     // help context code
};
```

Key functions:

```c
tview_init(view, bounds);              // initialize with bounding rectangle
tview_draw_view(view);                 // trigger redraw
tview_set_state(view, sfVisible, True); // change state flags
tview_hide(view);                      // hide the view
tview_show(view);                      // show the view
tview_focus(view);                     // give focus
tview_set_cursor(view, x, y);         // position cursor
tview_write_str(view, x, y, "text", color); // write text to screen
tview_write_char(view, x, y, ch, color, count); // write repeated char
```

### TGroup

A container view that holds child views in a circular linked list:

```c
tgroup_init(group, bounds);
tgroup_insert(group, child_view);     // add a child (becomes owner)
tgroup_remove(group, child_view);     // remove without destroying
tgroup_for_each(group, callback, args); // iterate all children
tgroup_first_that(group, pred, args); // find first matching child

// Modal execution:
ushort result = tgroup_exec_view(group, modal_view);
```

### TWindow

A framed, movable window with a title bar:

```c
TWindow *w = (TWindow *)calloc(1, sizeof(TWindow));
twindow_init(w, tv_rect(5, 3, 45, 18), "My Window", wnNoNumber);
// flags: wfMove | wfGrow | wfClose | wfZoom (set automatically)

tgroup_insert(&tprogram_desktop->group, (TView *)w);
```

Window fields:

```c
struct TWindow {
    TGroup group;
    TFrame *frame;       // frame decoration (auto-created)
    const char *title;   // title bar text
    short number;        // window number (0 = none)
    ushort flags;        // wfMove, wfClose, wfZoom, wfGrow
    ushort palette;      // wpBlueWindow, wpCyanWindow, wpGrayWindow
};
```

### TFrame

Auto-created by TWindow. Draws the border, title, close/zoom icons, and handles drag-to-move/resize. You rarely interact with TFrame directly.

---

## Events

### TEvent structure

```c
struct TEvent {
    ushort what;              // event type
    union {
        KeyDownEvent keyDown;  // keyboard events
        MouseEventType mouse;  // mouse events
        MessageEvent message;  // commands and broadcasts
    };
};
```

### Event types

```c
// Keyboard
evKeyDown    = 0x0010    // key press

// Mouse
evMouseDown  = 0x0001    // button press
evMouseUp    = 0x0002    // button release
evMouseMove  = 0x0004    // movement
evMouseAuto  = 0x0008    // auto-repeat
evMouseWheel = 0x0020    // scroll wheel

// Messages
evCommand    = 0x0100    // directed command
evBroadcast  = 0x0200    // broadcast to all views

// Masks
evNothing    = 0x0000
evMouse      = 0x002F
evKeyboard   = 0x0010
evMessage    = 0xFF00
```

### KeyDownEvent

```c
struct KeyDownEvent {
    union {
        ushort keyCode;            // combined scan+char code
        CharScanType charScan;     // separate char and scan codes
    };
    ushort controlKeyState;        // kbShift, kbCtrlShift, kbAltShift
    char text[4];                  // UTF-8 text (NOT null-terminated)
    uchar textLength;              // length of text
};
```

### Handling events

```c
void my_handle_event(MyView *self, TEvent *event)
{
    // Call parent handler first
    tview_handle_event(&self->view, event);

    switch (event->what) {
    case evKeyDown:
        if (event->keyDown.keyCode == kbEnter) {
            do_something();
            event->what = evNothing; // consume the event
        }
        break;

    case evCommand:
        switch (event->message.command) {
        case cmMyCommand:
            handle_my_command();
            event->what = evNothing;
            break;
        }
        break;
    }
}
```

### Sending messages

```c
// Send a command to a specific view:
void *result = tv_message(target_view, evCommand, cmMyCmd, data_ptr);

// Broadcast to all views in a group:
void *result = tv_message(group_view, evBroadcast, cmMyBroadcast, data_ptr);
```

### Key constants

All Turbo Vision key constants are available:

```c
kbCtrlA .. kbCtrlZ     // Ctrl+letter
kbAltA .. kbAltZ       // Alt+letter
kbF1 .. kbF12          // function keys
kbEnter, kbEsc, kbTab  // special keys
kbUp, kbDown, kbLeft, kbRight  // arrows
kbIns, kbDel, kbHome, kbEnd   // navigation
kbShiftF1 .. kbAltF12  // modified function keys
```

Modifier masks: `kbShift`, `kbCtrlShift`, `kbAltShift`, `kbLeftCtrl`, `kbRightCtrl`, `kbLeftAlt`, `kbRightAlt`.

### TKey

Normalized key representation for hotkey matching:

```c
TKey key = tkey_create(kbCtrlA, 0);
// Normalizes: tkey_create('a', kbCtrlShift) == tkey_create(kbCtrlA, 0)
```

---

## Windows and dialogs

### TDialog

A modal dialog window. Typically created, populated, executed, then destroyed:

```c
TDialog *d = (TDialog *)calloc(1, sizeof(TDialog));
tdialog_init(d, tv_rect(20, 5, 60, 15), "Settings");

// Add widgets:
TButton *ok = (TButton *)calloc(1, sizeof(TButton));
tbutton_init(ok, tv_rect(10, 7, 22, 9), "OK", cmOK, bfDefault);
tgroup_insert(&d->window.group, (TView *)ok);

TButton *cancel = (TButton *)calloc(1, sizeof(TButton));
tbutton_init(cancel, tv_rect(24, 7, 36, 9), "Cancel", cmCancel, bfNormal);
tgroup_insert(&d->window.group, (TView *)cancel);

// Execute modally:
ushort result = tgroup_exec_view(&tprogram_desktop->group, (TView *)d);
if (result == cmOK) {
    // user pressed OK
}

// Clean up:
tdialog_destroy(d);
free(d);
```

### Message box

Quick modal messages:

```c
ushort result = tv_message_box("File saved.", mfInformation | mfOKButton);

// With formatting:
ushort result = tv_message_box_fmt(mfConfirmation | mfYesNoCancel,
                                    "Delete %s?", filename);
```

Flags: `mfWarning`, `mfError`, `mfInformation`, `mfConfirmation`, `mfYesButton`, `mfNoButton`, `mfOKButton`, `mfCancelButton`.

---

## Menus

### Building menus

Menus are built from `TMenuItem` chains using `tmenuitem_create()` and `tmenuitem_chain()`:

```c
TMenu *file_menu = tmenu_create(
    tmenuitem_chain(
        tmenuitem_create("~N~ew",    cmNew,    kbCtrlN, 0, "Ctrl-N"),
    tmenuitem_chain(
        tmenuitem_create("~O~pen",   cmOpen,   kbCtrlO, 0, "Ctrl-O"),
    tmenuitem_chain(
        tmenuitem_create("~S~ave",   cmSave,   kbCtrlS, 0, "Ctrl-S"),
        tmenuitem_create("E~x~it",   cmQuit,   kbAltX,  0, "Alt-X")
    )))
);
```

The `~X~` syntax marks the shortcut character (shown underlined).

### Submenus

```c
TMenu *menu_bar_menu = tmenu_create(
    tmenuitem_chain(
        tmenuitem_create_submenu("~F~ile", kbAltF, 0, file_menu),
    tmenuitem_chain(
        tmenuitem_create_submenu("~E~dit", kbAltE, 0, edit_menu),
        tmenuitem_create_submenu("~H~elp", kbAltH, 0, help_menu)
    ))
);
```

### TMenuBar factory

The menu bar is created by a factory callback passed to `tapplication_init_ex`:

```c
static TMenuBar *my_menu_bar(TRect r)
{
    r.b.y = r.a.y + 1;
    TMenuBar *mb = (TMenuBar *)calloc(1, sizeof(TMenuBar));
    tmenubar_init(mb, r, menu_bar_menu);
    return mb;
}
```

---

## Status line

The status line shows context-sensitive hints and keyboard shortcuts:

```c
static TStatusLine *my_status_line(TRect r)
{
    r.a.y = r.b.y - 1;

    TStatusDef *def = tstatusdef_create(0, 0xFFFF, NULL);
    tstatusdef_add_item(def, tstatusitem_create("~Alt-X~ Exit", kbAltX, cmQuit));
    tstatusdef_add_item(def, tstatusitem_create("~F10~ Menu", kbF10, cmMenu));
    tstatusdef_add_item(def, tstatusitem_create("~Alt-F3~ Close", kbAltF3, cmClose));

    TStatusLine *sl = (TStatusLine *)calloc(1, sizeof(TStatusLine));
    tstatusline_init(sl, r, def);
    return sl;
}
```

Multiple `TStatusDef` ranges can be chained for context-sensitive status lines:

```c
TStatusDef *editor_def = tstatusdef_create(hcEditor, hcEditor, NULL);
tstatusdef_add_item(editor_def, tstatusitem_create("~F2~ Save", kbF2, cmSave));

TStatusDef *default_def = tstatusdef_create(0, 0xFFFF, NULL);
tstatusdef_add_item(default_def, tstatusitem_create("~Alt-X~ Exit", kbAltX, cmQuit));

tstatusdef_chain(editor_def, default_def);
```

---

## Widgets

### TButton

```c
TButton *btn = (TButton *)calloc(1, sizeof(TButton));
tbutton_init(btn, tv_rect(x, y, x+12, y+2), "~O~K", cmOK, bfDefault);
tgroup_insert(owner, (TView *)btn);
```

Flags: `bfNormal`, `bfDefault` (responds to Enter), `bfLeftJust`, `bfBroadcast`.

### TInputLine

Single-line text input:

```c
TInputLine *input = (TInputLine *)calloc(1, sizeof(TInputLine));
tinputline_init(input, tv_rect(10, 5, 40, 6), 128); // 128 = max length
tgroup_insert(owner, (TView *)input);

// Get/set data:
char buffer[129];
tinputline_get_data(input, buffer);
```

### TStaticText

Read-only text label:

```c
TStaticText *st = (TStaticText *)calloc(1, sizeof(TStaticText));
tstatictext_init(st, tv_rect(2, 3, 30, 4), "Enter your name:");
tgroup_insert(owner, (TView *)st);
```

### TLabel

A label linked to another view — clicking the label focuses the linked view:

```c
TLabel *lbl = (TLabel *)calloc(1, sizeof(TLabel));
tlabel_init(lbl, tv_rect(2, 4, 15, 5), "~N~ame", (TView *)input);
tgroup_insert(owner, (TView *)lbl);
```

### TScrollBar

```c
TScrollBar *sb = (TScrollBar *)calloc(1, sizeof(TScrollBar));
tscrollbar_init(sb, tv_rect(40, 1, 41, 15)); // vertical
tscrollbar_set_range(sb, 0, 100);
tscrollbar_set_step(sb, 10, 1);
tgroup_insert(owner, (TView *)sb);
```

### TCluster, TRadioButtons, TCheckBoxes

Radio buttons and checkboxes use `TSItem` linked lists for labels:

```c
TRadioButtons *rb = (TRadioButtons *)calloc(1, sizeof(TRadioButtons));
tradiobuttons_init(rb, tv_rect(3, 3, 20, 6),
    tsitem_create("Option ~A~",
    tsitem_create("Option ~B~",
    tsitem_create("Option ~C~", NULL))));
tgroup_insert(owner, (TView *)rb);

// Get selected index (0-based):
uint32_t selected;
tcluster_get_data(&rb->cluster, &selected);
```

### TListBox

```c
TScrollBar *sb = /* create scroll bar */;
TListBox *lb = (TListBox *)calloc(1, sizeof(TListBox));
tlistbox_init(lb, tv_rect(2, 2, 30, 10), 1, sb);

// Populate with a string collection:
TStringCollection *items = /* ... */;
tlistbox_new_list(lb, (TCollection *)items);
```

### TScroller

A scrollable view with attached scrollbars:

```c
TScroller *sc = (TScroller *)calloc(1, sizeof(TScroller));
tscroller_init(sc, tv_rect(1, 1, 39, 14), hScrollBar, vScrollBar);
tscroller_set_limit(sc, 200, 1000); // virtual size
```

---

## Collections

### TCollection

A dynamic array of `void*` pointers:

```c
TCollection col;
tcollection_init(&col, 10, 5); // initial size 10, grow by 5
tcollection_insert(&col, item);
void *item = tcollection_at(&col, index);
tcollection_for_each(&col, callback, args);
tcollection_destroy(&col);
```

### TSortedCollection

Sorted collection with binary search:

```c
TSortedCollection sorted;
tsortedcollection_init(&sorted, 10, 5, my_compare_func);
tsortedcollection_insert(&sorted, item);
Boolean found = tsortedcollection_search(&sorted, key, &index);
```

### TStringCollection

Sorted collection of strings (manages memory):

```c
TStringCollection strings;
tstringcollection_init(&strings, 10, 5);
tcollection_insert((TCollection *)&strings, tv_new_str("Hello"));
tcollection_insert((TCollection *)&strings, tv_new_str("World"));
```

---

## Text editor

### TEditor

A full-featured text editor component using a gap buffer:

```c
TEditor *ed = (TEditor *)calloc(1, sizeof(TEditor));
teditor_init(ed, bounds, hScrollBar, vScrollBar, indicator, 4096);

teditor_insert_text(ed, "Hello, world!\n", 14, False);
teditor_new_line(ed);
teditor_scroll_to(ed, 0, 0);
```

Key fields:

```c
struct TEditor {
    TView view;
    char *buffer;              // gap buffer
    uint bufSize, bufLen;      // buffer capacity and content length
    uint curPtr;               // cursor position in buffer
    TPoint curPos, delta;      // cursor screen position, scroll offset
    uint selStart, selEnd;     // selection range
    TEditorLineEndingType lineEndingType; // eolLf, eolCrLf, eolCr
    Boolean encoding;          // 0=UTF-8, 1=single-byte
    // ...
};
```

The editor handles:
- Cursor movement (arrows, Home, End, PgUp, PgDn)
- Text selection (Shift+arrows)
- Insert/delete/backspace
- Copy/paste (clipboard integration)
- Undo
- Find/replace
- Line ending detection and conversion
- UTF-8 and single-byte encoding modes
- Tab rendering
- Double-width characters and combining marks

---

## Colors and palettes

### Color types

```c
TColorRGB rgb = tv_rgb(0xFF8000);           // 24-bit RGB
TColorBIOS bios = tv_bios(0x0E);            // 4-bit BIOS (yellow)
TColorXTerm xterm = tv_xterm(196);          // xterm-256 index
TColorAttr attr = tv_colorattr(0x1F);       // legacy attribute byte

// Access RGB components:
uint8_t r = tv_rgb_r(rgb);
uint8_t g = tv_rgb_g(rgb);
uint8_t b = tv_rgb_b(rgb);
```

### Palette system

Views use palette indices that are mapped through the owner chain. The application holds the master palette (cpAppColor). When a view calls `tview_map_color(view, index)`, the index walks up through each owner's palette to resolve the final color attribute.

---

## Screen cells and text rendering

### TScreenCell

Each screen position is a `TScreenCell` (24 bytes):

```c
struct TScreenCell {
    TColorAttr attr;   // 8 bytes - color attribute
    TCellChar _ch;     // 16 bytes - character content (up to 15 bytes UTF-8)
};
```

### TText drawing functions

```c
// Draw UTF-8 text into screen cells:
size_t cols = ttext_draw_str(cells, cellCount, indent, text, textIndent);

// With explicit color attribute:
size_t cols = ttext_draw_str_attr(cells, cellCount, indent, text, textIndent, attr);

// Measure text width in columns:
size_t w = ttext_width(tv_sv("Hello 世界"));  // returns 9

// Code page translation (CP437):
char cp = ttext_to_codepage(tv_sv("≡"));      // returns 0xF0
TStringView utf8 = ttext_from_codepage('\xF0'); // returns "≡"
```

---

## Timer queue

```c
TTimerQueue queue;
ttimerqueue_init(&queue, my_time_func);

// Single-shot timer (1000ms):
TTimerId id = ttimerqueue_set_timer(&queue, 1000, -1);

// Periodic timer (1000ms initial, 500ms repeat):
TTimerId id = ttimerqueue_set_timer(&queue, 1000, 500);

// Check and collect:
int32_t ms = ttimerqueue_time_until_next(&queue);
ttimerqueue_collect_expired(&queue, callback, args);

// Cancel:
ttimerqueue_kill_timer(&queue, id);

ttimerqueue_destroy(&queue);
```

---

## Terminal I/O internals

### Key parsing

The terminal backend reads raw bytes and parses escape sequences:

```c
InputGetter getter = { .get = my_get_func, .unget = my_unget_func };
GetChBuf buf;
getchbuf_init(&buf, &getter);

InputState state = {0};
TEvent ev;
ParseResult result = termio_parse_event(&buf, &ev, &state);
// result: ParseResult_Accepted, ParseResult_Rejected, ParseResult_Ignored
```

Supports: ANSI/VT escape sequences, xterm modifiers, Kitty keyboard protocol, Win32 input mode, Far2l protocol, SGR mouse encoding.

### Key normalization

```c
termio_normalize_key(&ev.keyDown);
// Ensures consistent key codes regardless of terminal quirks
```

### Base64

```c
TStringView encoded = tv_encode_base64(input, output_buf);
TStringView decoded = tv_decode_base64(input, output_buf);
```

### UTF-8

```c
size_t bytes = tv_utf8_encode(codepoint, output);   // 1-4 bytes
size_t consumed = tv_utf8_decode(input, length, &codepoint);
size_t written = tv_utf16_to_utf8(u16_input, u16_len, output);
```

### Signal handler

```c
tv_signal_handler_enable(my_callback);  // installs for SIGINT, SIGTERM, etc.
tv_signal_handler_disable();
```

The callback receives `Boolean enter` — `True` when entering signal handler, `False` when leaving. Used to suspend/resume the TUI around signal delivery.

---

## Porting from C++ tvision

| C++ pattern | C99 equivalent |
|---|---|
| `class MyView : public TView` | `struct MyView { TView view; ... };` |
| `MyView::MyView(TRect r) : TView(r)` | `void myview_init(MyView *s, TRect r) { tview_init(&s->view, r); }` |
| `new MyView(r)` | `calloc(1, sizeof(MyView)); myview_init(...)` |
| `delete view` | `myview_destroy(v); free(v);` |
| `virtual void draw()` | vtable with `.draw` function pointer |
| `TView::handleEvent(event)` | `tview_handle_event(&self->view, event);` |
| `clearEvent(event)` | `event->what = evNothing;` |
| `message(view, cmd, data)` | `tv_message(view, evBroadcast, cmd, data)` |
| `*new TSubMenu("~F~ile", kbAltF) + *new TMenuItem(...)` | `tmenuitem_create_submenu(...)` + `tmenuitem_chain(...)` |
| `*new TStatusDef(0,0xFFFF) + *new TStatusItem(...)` | `tstatusdef_create(...)` + `tstatusdef_add_item(...)` |
| `deskTop->execView(dialog)` | `tgroup_exec_view(&tprogram_desktop->group, (TView *)dialog)` |
| `setState(sfActive, True)` | `tview_set_state(&self->view, sfActive, True)` |
| `TStringView` | `tv_sv("text")` or `tv_svn(ptr, len)` |

---

## API reference index

### Core types (ttypes.h)
`TStringView`, `TPoint`, `TRect`, `Boolean`, `ushort`, `uchar`, `uint`, `TTimerId`

### Constructors
`tv_sv(str)`, `tv_svn(ptr,len)`, `tv_sv_eq(a,b)`, `tv_rect(ax,ay,bx,by)`, `tv_point(x,y)`, `tv_colorattr(idx)`, `tv_rgb(val)`, `tv_bios(val)`, `tkey_create(code,mods)`

### Application (app.h)
`tapplication_init`, `tapplication_init_ex`, `tapplication_destroy`, `tapplication_run`, `tapplication_handle_event`, `tapplication_suspend`, `tapplication_resume`

### Views (views.h)
`tview_init`, `tview_destroy`, `tview_draw_view`, `tview_handle_event`, `tview_set_state`, `tview_write_str`, `tview_write_char`, `tview_write_buf`, `tview_focus`, `tview_select`, `tview_hide`, `tview_show`, `tview_set_cursor`, `tview_get_bounds`, `tview_get_extent`

### Groups (views.h)
`tgroup_init`, `tgroup_destroy`, `tgroup_insert`, `tgroup_remove`, `tgroup_for_each`, `tgroup_first_that`, `tgroup_exec_view`, `tgroup_execute`, `tgroup_end_modal`

### Windows (views.h)
`twindow_init`, `twindow_destroy`, `twindow_close`, `twindow_zoom`, `twindow_handle_event`

### Dialogs (dialogs.h)
`tdialog_init`, `tdialog_destroy`, `tdialog_handle_event`, `tv_message_box`, `tv_message_box_fmt`

### Menus (menus.h)
`tmenuitem_create`, `tmenuitem_create_submenu`, `tmenuitem_chain`, `tmenu_create`, `tmenubar_init`, `tmenuview_select`, `tmenuview_handle_event`

### Status line (dialogs.h)
`tstatusitem_create`, `tstatusdef_create`, `tstatusdef_add_item`, `tstatusdef_chain`, `tstatusline_init`, `tstatusline_draw`

### Widgets (dialogs.h)
`tbutton_init`, `tinputline_init`, `tstatictext_init`, `tlabel_init`, `tscrollbar_init`, `tscroller_init`, `tcluster_init`, `tradiobuttons_init`, `tcheckboxes_init`, `tlistviewer_init`, `tlistbox_init`

### Collections (collections.h)
`tcollection_init`, `tcollection_insert`, `tcollection_at`, `tcollection_for_each`, `tsortedcollection_init`, `tstringcollection_init`

### Editor (editors.h)
`teditor_init`, `teditor_destroy`, `teditor_insert_text`, `teditor_new_line`, `teditor_handle_event`, `teditor_draw`, `teditor_scroll_to`, `teditor_undo`

### Text (ttext.h)
`ttext_width`, `ttext_draw_str`, `ttext_draw_str_attr`, `ttext_to_codepage`, `ttext_from_codepage`, `ttext_next_index_width`

### Timer (system.h)
`ttimerqueue_init`, `ttimerqueue_set_timer`, `ttimerqueue_kill_timer`, `ttimerqueue_collect_expired`, `ttimerqueue_time_until_next`

### Terminal I/O (internal/)
`termio_normalize_key`, `termio_parse_event`, `tv_parse_far2l_input`, `tv_encode_base64`, `tv_decode_base64`, `tv_utf8_encode`, `tv_utf8_decode`, `tv_utf16_to_utf8`, `tv_signal_handler_enable`, `tv_signal_handler_disable`
