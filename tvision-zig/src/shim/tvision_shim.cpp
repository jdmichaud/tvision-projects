#define Uses_TKeys
#define Uses_TApplication
#define Uses_TEvent
#define Uses_TRect
#define Uses_TDialog
#define Uses_TStaticText
#define Uses_TButton
#define Uses_TMenuBar
#define Uses_TSubMenu
#define Uses_TMenuItem
#define Uses_TStatusLine
#define Uses_TStatusItem
#define Uses_TStatusDef
#define Uses_TDeskTop
#define Uses_TMenu
#define Uses_TGroup
#define Uses_TView
#define Uses_TObject
#define Uses_TProgram
#define Uses_TWindow
#define Uses_TFrame
#define Uses_TDrawBuffer
#define Uses_TPalette
#define Uses_MsgBox
#define Uses_TScroller
#define Uses_TScrollBar
#define Uses_TInputLine
#define Uses_TLabel
#define Uses_TCheckBoxes
#define Uses_TRadioButtons
#define Uses_THistory
#define Uses_TParamText
#define Uses_TColorDialog
#define Uses_TColorGroup
#define Uses_TColorItem
#define Uses_TEditWindow
#define Uses_TEditor
#define Uses_TFileEditor
#define Uses_TMemo
#define Uses_TTerminal
#define Uses_TFileDialog
#define Uses_TChDirDialog
#define Uses_TCommandSet
#define Uses_TScreen
#define Uses_TDisplay
#define Uses_TSItem
#define Uses_TOutline
#define Uses_TOutlineViewer
#define Uses_fpstream
#define Uses_TIndicator
#define Uses_TCollection
#define Uses_TStreamableClass
#include <tvision/tv.h>
#include <tvision/helpbase.h>
#include <tvision/help.h>
#include <string.h>
#include <cstdio>
#include "tvision_shim.h"

// ---- Conversion helpers ----

static TRect toTRect(TVRect r) {
    return TRect(r.ax, r.ay, r.bx, r.by);
}

static TVRect toTVRect(const TRect& r) {
    TVRect tv;
    tv.ax = r.a.x;
    tv.ay = r.a.y;
    tv.bx = r.b.x;
    tv.by = r.b.y;
    return tv;
}

// ---- Application bridge ----
// Unified bridge class supporting all callbacks including optional getPalette.

static TVAppCallbacksEx g_pendingCbs;

class TVAppBridge : public TApplication {
public:
    void* zigSelf;
    TVAppCallbacksEx cbs;
    TPalette* cachedPalette;

    TVAppBridge(TVAppCallbacksEx callbacks, void* self);
    virtual ~TVAppBridge() { delete cachedPalette; }
    virtual void handleEvent(TEvent& event) override;
    virtual void idle() override;
    virtual void getEvent(TEvent& event) override;
    virtual TPalette& getPalette() const override;

    static TMenuBar* bridgeInitMenuBar(TRect r) {
        if (g_pendingCbs.initMenuBar)
            return (TMenuBar*)g_pendingCbs.initMenuBar(toTVRect(r));
        return TProgram::initMenuBar(r);
    }

    static TStatusLine* bridgeInitStatusLine(TRect r) {
        if (g_pendingCbs.initStatusLine)
            return (TStatusLine*)g_pendingCbs.initStatusLine(toTVRect(r));
        return TProgram::initStatusLine(r);
    }

    static TDeskTop* bridgeInitDeskTop(TRect r) {
        if (g_pendingCbs.initDeskTop)
            return (TDeskTop*)g_pendingCbs.initDeskTop(toTVRect(r));
        return TProgram::initDeskTop(r);
    }
};

TVAppBridge::TVAppBridge(TVAppCallbacksEx callbacks, void* self) :
    TProgInit(
        callbacks.initStatusLine ? &TVAppBridge::bridgeInitStatusLine : &TProgram::initStatusLine,
        callbacks.initMenuBar    ? &TVAppBridge::bridgeInitMenuBar    : &TProgram::initMenuBar,
        callbacks.initDeskTop    ? &TVAppBridge::bridgeInitDeskTop    : &TProgram::initDeskTop
    ),
    zigSelf(self),
    cbs(callbacks),
    cachedPalette(nullptr)
{
}

void TVAppBridge::handleEvent(TEvent& event) {
    if (cbs.handleEvent) {
        // Call Zig callback first, then always call super for
        // desktop/menu/statusline event routing
        cbs.handleEvent(zigSelf, &event);
    }
    TApplication::handleEvent(event);
}

void TVAppBridge::idle() {
    if (cbs.idle) {
        cbs.idle(zigSelf);
    } else {
        TApplication::idle();
    }
}

void TVAppBridge::getEvent(TEvent& event) {
    TApplication::getEvent(event);
    if (cbs.getEvent) {
        cbs.getEvent(zigSelf, &event);
    }
}

TPalette& TVAppBridge::getPalette() const {
    if (cbs.getPalette) {
        const unsigned char* data = nullptr;
        unsigned short len = 0;
        if (cbs.getPalette(zigSelf, &data, &len) && data && len > 0) {
            TVAppBridge* mutableThis = const_cast<TVAppBridge*>(this);
            delete mutableThis->cachedPalette;
            mutableThis->cachedPalette = new TPalette((const char*)data, len);
            return *mutableThis->cachedPalette;
        }
    }
    return TApplication::getPalette();
}

// ---- extern "C" implementations ----

extern "C" {

// ---- Application lifecycle ----

void* tv_app_create(TVAppCallbacks cbs, void* zig_self) {
    // Convert to extended callbacks (with getPalette = null)
    TVAppCallbacksEx ex;
    ex.handleEvent = cbs.handleEvent;
    ex.initMenuBar = cbs.initMenuBar;
    ex.initStatusLine = cbs.initStatusLine;
    ex.initDeskTop = cbs.initDeskTop;
    ex.idle = cbs.idle;
    ex.getEvent = cbs.getEvent;
    ex.getPalette = nullptr;
    g_pendingCbs = ex;
    TVAppBridge* app = new TVAppBridge(ex, zig_self);
    return app;
}

void tv_app_run(void* app) {
    ((TVAppBridge*)app)->run();
}

void tv_app_destroy(void* app) {
    TVAppBridge* a = (TVAppBridge*)app;
    a->shutDown();
    delete a;
}

// ---- Base class calls ----

void tv_app_handle_event_super(void* app, void* event) {
    ((TApplication*)app)->TApplication::handleEvent(*(TEvent*)event);
}

// ---- Event access ----

unsigned short tv_event_what(void* event) {
    return ((TEvent*)event)->what;
}

unsigned short tv_event_command(void* event) {
    return ((TEvent*)event)->message.command;
}

void tv_event_clear(void* event) {
    ((TEvent*)event)->what = evNothing;
}

// ---- Dialog ----

void* tv_dialog_create(TVRect bounds, const char* title) {
    return new TDialog(toTRect(bounds), title);
}

void tv_group_insert(void* group, void* view) {
    ((TGroup*)group)->insert((TView*)view);
}

void* tv_dialog_as_view(void* dialog) {
    return (TView*)((TDialog*)dialog);
}

// ---- Controls ----

void* tv_button_create(TVRect bounds, const char* title,
                        unsigned short cmd, unsigned short flags) {
    return new TButton(toTRect(bounds), title, cmd, flags);
}

void* tv_static_text_create(TVRect bounds, const char* text) {
    return new TStaticText(toTRect(bounds), text);
}

// TStaticText::text is protected, so we use a derived accessor.
class TStaticTextAccessor : public TStaticText {
public:
    void setTextContent(const char* t) {
        delete[] text;
        text = newStr(t);
        drawView();
    }
};

void tv_static_text_set_text(void* static_text, const char* t) {
    ((TStaticTextAccessor*)static_text)->setTextContent(t);
}

// ---- Desktop ----

void* tv_get_desktop(void) {
    return TProgram::deskTop;
}

unsigned short tv_desktop_exec_view(void* desktop, void* view) {
    return ((TGroup*)desktop)->execView((TView*)view);
}

// ---- Object destruction ----

void tv_object_destroy(void* obj) {
    TObject::destroy((TObject*)obj);
}

void tv_view_end_modal(void* view, unsigned short command) {
    ((TView*)view)->endModal(command);
}

void tv_app_put_event(void* app, unsigned short what, unsigned short command) {
    TEvent event;
    event.what = what;
    event.message.command = command;
    ((TProgram*)app)->putEvent(event);
}

// ---- Menu building ----

void* tv_submenu_create(const char* name, unsigned short key, unsigned short helpCtx) {
    TSubMenu* sub = new TSubMenu(name, TKey(key), helpCtx);
    return sub;
}

void* tv_menu_item_create(const char* name, unsigned short cmd,
                           unsigned short key, unsigned short helpCtx,
                           const char* param) {
    TMenuItem* mi = new TMenuItem(name, cmd, TKey(key), helpCtx, param);
    return mi;
}

// Separator line rendered as menu item text (name=nullptr crashes with Clang).
// Use a string of box-drawing dashes that visually looks like a separator.
static const char tv_separator_line[] = "\xC4\xC4\xC4\xC4\xC4\xC4\xC4\xC4\xC4\xC4"
                                        "\xC4\xC4\xC4\xC4\xC4\xC4\xC4\xC4\xC4\xC4"
                                        "\xC4\xC4\xC4\xC4\xC4\xC4\xC4\xC4\xC4\xC4"
                                        "\xC4\xC4\xC4\xC4\xC4\xC4\xC4\xC4\xC4\xC4";

void* tv_menu_newline(void) {
    return &newLine();
}

void* tv_submenu_add_line(void* sub) {
    // command must be non-zero: findHotKey treats command==0 && name!=nullptr
    // as a submenu item and dereferences subMenu, which is nullptr for separators.
    // cmCancel is a safe inert value; the item is disabled so it won't be invoked.
    TMenuItem* sep = new TMenuItem(tv_separator_line, cmCancel, kbNoKey, hcNoContext, TStringView(), nullptr);
    sep->disabled = True;
    TSubMenu& s = *(TSubMenu*)sub;
    TSubMenu& result = s + *sep;
    return &result;
}

void* tv_submenu_add_item(void* sub, void* item) {
    TSubMenu& s = *(TSubMenu*)sub;
    TMenuItem& i = *(TMenuItem*)item;
    TSubMenu& result = s + i;
    return &result;
}

void* tv_submenu_chain(void* sub1, void* sub2) {
    TSubMenu& s1 = *(TSubMenu*)sub1;
    TSubMenu& s2 = *(TSubMenu*)sub2;
    TSubMenu& result = s1 + s2;
    return &result;
}

void* tv_menubar_create(TVRect r, void* submenu) {
    return new TMenuBar(toTRect(r), *(TSubMenu*)submenu);
}

// ---- StatusLine building ----

void* tv_status_item_create(const char* text, unsigned short key, unsigned short cmd) {
    return new TStatusItem(text, TKey(key), cmd);
}

void* tv_status_def_create(unsigned short min_val, unsigned short max_val) {
    return new TStatusDef(min_val, max_val);
}

void* tv_status_def_add_item(void* def, void* item) {
    TStatusDef& d = *(TStatusDef*)def;
    TStatusItem& i = *(TStatusItem*)item;
    return &(d + i);
}

void* tv_statusline_create(TVRect r, void* defs) {
    return new TStatusLine(toTRect(r), *(TStatusDef*)defs);
}

// ---- View bridge ----

class TVViewBridge : public TView {
public:
    void* zigSelf;
    TVViewCallbacks cbs;
    TPalette* cachedPalette;

    TVViewBridge(const TRect& bounds, TVViewCallbacks callbacks, void* self)
        : TView(bounds), zigSelf(self), cbs(callbacks), cachedPalette(nullptr) {}

    ~TVViewBridge() { delete cachedPalette; }

    virtual void draw() override {
        if (cbs.draw) cbs.draw(zigSelf);
        else TView::draw();
    }

    virtual void handleEvent(TEvent& event) override {
        if (cbs.handleEvent) cbs.handleEvent(zigSelf, &event);
        TView::handleEvent(event);
    }

    virtual void sizeLimits(TPoint& minP, TPoint& maxP) override {
        if (cbs.sizeLimits) {
            TVPoint mn, mx;
            cbs.sizeLimits(zigSelf, &mn, &mx);
            minP.x = mn.x; minP.y = mn.y;
            maxP.x = mx.x; maxP.y = mx.y;
        } else {
            TView::sizeLimits(minP, maxP);
        }
    }

    virtual TPalette& getPalette() const override {
        if (cbs.getPalette) {
            const unsigned char* data = nullptr;
            unsigned short len = 0;
            if (cbs.getPalette(zigSelf, &data, &len) && data && len > 0) {
                // Cache the palette
                TVViewBridge* mutableThis = const_cast<TVViewBridge*>(this);
                delete mutableThis->cachedPalette;
                mutableThis->cachedPalette = new TPalette((const char*)data, len);
                return *mutableThis->cachedPalette;
            }
        }
        return TView::getPalette();
    }
};

void* tv_view_bridge_create(TVRect bounds, TVViewCallbacks cbs, void* zig_self) {
    return new TVViewBridge(toTRect(bounds), cbs, zig_self);
}

void tv_view_draw_super(void* view) {
    ((TVViewBridge*)view)->TView::draw();
}

void tv_view_handle_event_super(void* view, void* event) {
    ((TVViewBridge*)view)->TView::handleEvent(*(TEvent*)event);
}

unsigned int tv_view_get_color(void* view, unsigned char index) {
    return ((TView*)view)->mapColor(index);
}

void tv_view_write_line(void* view, short x, short y, short w, short h, void* buf) {
    ((TView*)view)->writeLine(x, y, w, h, *(TDrawBuffer*)buf);
}

void tv_view_set_options(void* view, unsigned short opts) {
    ((TView*)view)->options = opts;
}

void tv_view_or_options(void* view, unsigned short opts) {
    ((TView*)view)->options |= opts;
}

// ---- DrawBuffer ----

void* tv_drawbuf_create(void) {
    return new TDrawBuffer;
}

void tv_drawbuf_destroy(void* buf) {
    delete (TDrawBuffer*)buf;
}

void tv_drawbuf_move_str(void* buf, unsigned short indent, const char* str, unsigned int attr) {
    ((TDrawBuffer*)buf)->moveStr(indent, str, TColorAttr(attr));
}

void tv_drawbuf_move_char(void* buf, unsigned short indent, char c, unsigned int attr, unsigned short count) {
    ((TDrawBuffer*)buf)->moveChar(indent, c, TColorAttr(attr), count);
}

// ---- Window bridge ----

class TVWindowBridge : public TWindow {
public:
    void* zigSelf;
    TVWindowCallbacks cbs;
    TPalette* cachedPalette;

    TVWindowBridge(const TRect& bounds, const char* title, short number,
                   TVWindowCallbacks callbacks, void* self)
        : TWindowInit(&TWindow::initFrame),
          TWindow(bounds, title, number),
          zigSelf(self), cbs(callbacks), cachedPalette(nullptr) {}

    ~TVWindowBridge() { delete cachedPalette; }

    virtual void handleEvent(TEvent& event) override {
        // Always call Zig callback first (it can inspect/clear events),
        // then always call TWindow::handleEvent for window management
        // (selection, dragging, focusing, etc.)
        if (cbs.handleEvent) cbs.handleEvent(zigSelf, &event);
        TWindow::handleEvent(event);
    }

    virtual void sizeLimits(TPoint& minP, TPoint& maxP) override {
        if (cbs.sizeLimits) {
            TVPoint mn, mx;
            cbs.sizeLimits(zigSelf, &mn, &mx);
            minP.x = mn.x; minP.y = mn.y;
            maxP.x = mx.x; maxP.y = mx.y;
        } else {
            TWindow::sizeLimits(minP, maxP);
        }
    }

    virtual TPalette& getPalette() const override {
        if (cbs.getPalette) {
            const unsigned char* data = nullptr;
            unsigned short len = 0;
            if (cbs.getPalette(zigSelf, &data, &len) && data && len > 0) {
                TVWindowBridge* mutableThis = const_cast<TVWindowBridge*>(this);
                delete mutableThis->cachedPalette;
                mutableThis->cachedPalette = new TPalette((const char*)data, len);
                return *mutableThis->cachedPalette;
            }
        }
        return TWindow::getPalette();
    }
};

void* tv_window_bridge_create(TVRect bounds, const char* title, short number,
                                TVWindowCallbacks cbs, void* zig_self) {
    return new TVWindowBridge(toTRect(bounds), title, number, cbs, zig_self);
}

void tv_window_handle_event_super(void* win, void* event) {
    ((TVWindowBridge*)win)->TWindow::handleEvent(*(TEvent*)event);
}

void tv_window_set_flags(void* win, unsigned char flags) {
    ((TWindow*)win)->flags = flags;
}

TVRect tv_window_get_extent(void* win) {
    TRect r = ((TView*)win)->getExtent();
    return toTVRect(r);
}

void tv_window_insert(void* win, void* view) {
    ((TGroup*)win)->insert((TView*)view);
}

// ---- MenuBar bridge ----

class TVMenuBarBridge : public TMenuBar {
public:
    void* zigSelf;
    TVMenuBarCallbacks cbs;

    TVMenuBarBridge(const TRect& r, TMenu* aMenu, TVMenuBarCallbacks callbacks, void* self)
        : TMenuBar(r, aMenu), zigSelf(self), cbs(callbacks) {}

    virtual void handleEvent(TEvent& event) override {
        if (cbs.handleEvent) cbs.handleEvent(zigSelf, &event);
        TMenuBar::handleEvent(event);
    }

    void setMenu(TMenu* m) { menu = m; }
};

void* tv_menubar_bridge_create(TVRect r, void* aMenu, TVMenuBarCallbacks cbs, void* zig_self) {
    return new TVMenuBarBridge(toTRect(r), (TMenu*)aMenu, cbs, zig_self);
}

void tv_menubar_handle_event_super(void* mb, void* event) {
    ((TVMenuBarBridge*)mb)->TMenuBar::handleEvent(*(TEvent*)event);
}

void tv_menubar_set_menu(void* mb, void* menu) {
    ((TVMenuBarBridge*)mb)->setMenu((TMenu*)menu);
}

void tv_view_draw_view(void* view) {
    ((TView*)view)->drawView();
}

// ---- Menu creation ----

void* tv_menu_create(void* items) {
    return new TMenu(*(TMenuItem*)items);
}

void* tv_menubar_create_from_menu(TVRect r, void* menu) {
    return new TMenuBar(toTRect(r), (TMenu*)menu);
}

void* tv_menu_item_create_with_next(const char* name, unsigned short cmd,
                                     unsigned short key, unsigned short helpCtx,
                                     const char* param, void* next) {
    return new TMenuItem(name, cmd, TKey(key), helpCtx, param, (TMenuItem*)next);
}

void* tv_menu_item_submenu(const char* name, unsigned short key,
                            void* submenu, unsigned short helpCtx, void* next) {
    return new TMenuItem(name, TKey(key), (TMenu*)submenu, helpCtx, (TMenuItem*)next);
}

void* tv_menu_item_chain(void* item1, void* item2) {
    TMenuItem& i1 = *(TMenuItem*)item1;
    TMenuItem& i2 = *(TMenuItem*)item2;
    return &(i1 + i2);
}

void* tv_get_menubar(void) {
    return TProgram::menuBar;
}

// ---- Event info ----

int tv_event_info_int(void* event) {
    return (int)(intptr_t)((TEvent*)event)->message.infoPtr;
}

// ---- Messaging ----

void* tv_message(void* receiver, unsigned short what, unsigned short command, void* info_ptr) {
    return message((TView*)receiver, what, command, info_ptr);
}

// ---- Desktop ----

void tv_desktop_insert(void* desktop, void* view) {
    ((TGroup*)desktop)->insert((TView*)view);
}

void* tv_valid_view(void* app, void* view) {
    return ((TProgram*)app)->validView((TView*)view);
}

// ---- Rect operations ----

TVRect tv_rect_grow(TVRect r, int dx, int dy) {
    TRect tr = toTRect(r);
    tr.grow(dx, dy);
    return toTVRect(tr);
}

// ---- View size access ----

TVPoint tv_view_get_size(void* view) {
    TPoint s = ((TView*)view)->size;
    TVPoint p;
    p.x = s.x;
    p.y = s.y;
    return p;
}

// tv_app_create_ex just forwards to the unified TVAppBridge

void* tv_app_create_ex(TVAppCallbacksEx cbs, void* zig_self) {
    g_pendingCbs = cbs;
    TVAppBridge* app = new TVAppBridge(cbs, zig_self);
    return app;
}

unsigned short tv_app_exec_view(void* app, void* view) {
    return ((TGroup*)app)->execView((TView*)view);
}

void* tv_app_valid_view(void* app, void* view) {
    return ((TProgram*)app)->validView((TView*)view);
}

// ---- sprintf helper ----

int tv_snprintf(char* buf, int bufsize, const char* fmt, int i, int attr) {
    return snprintf(buf, (size_t)bufsize, fmt, i, attr);
}

// ---- Scroller bridge ----

class TVScrollerBridge : public TScroller {
public:
    void* zigSelf;
    TVScrollerCallbacks cbs;

    TVScrollerBridge(const TRect& bounds, TScrollBar* hSB, TScrollBar* vSB,
                     TVScrollerCallbacks callbacks, void* self)
        : TScroller(bounds, hSB, vSB), zigSelf(self), cbs(callbacks) {}

    virtual void draw() override {
        if (cbs.draw) cbs.draw(zigSelf);
        else TScroller::draw();
    }
    virtual void handleEvent(TEvent& event) override {
        if (cbs.handleEvent) cbs.handleEvent(zigSelf, &event);
        TScroller::handleEvent(event);
    }
    virtual void scrollDraw() override {
        if (cbs.scrollDraw) cbs.scrollDraw(zigSelf);
        else TScroller::scrollDraw();
    }

    TPoint getLimit() const { return limit; }
};

void* tv_scroller_bridge_create(TVRect bounds, void* hSB, void* vSB,
                                  TVScrollerCallbacks cbs, void* zig_self) {
    return new TVScrollerBridge(toTRect(bounds), (TScrollBar*)hSB, (TScrollBar*)vSB, cbs, zig_self);
}

void tv_scroller_draw_super(void* scroller) {
    ((TVScrollerBridge*)scroller)->TScroller::draw();
}

void tv_scroller_handle_event_super(void* scroller, void* event) {
    ((TVScrollerBridge*)scroller)->TScroller::handleEvent(*(TEvent*)event);
}

void tv_scroller_set_limit(void* scroller, int x, int y) {
    ((TScroller*)scroller)->setLimit(x, y);
}

TVPoint tv_scroller_get_delta(void* scroller) {
    TPoint d = ((TScroller*)scroller)->delta;
    TVPoint p; p.x = d.x; p.y = d.y; return p;
}

TVPoint tv_scroller_get_limit(void* scroller) {
    TVScrollerBridge* s = (TVScrollerBridge*)scroller;
    TPoint l = s->getLimit();
    TVPoint p; p.x = l.x; p.y = l.y; return p;
}

// ---- ScrollBar ----

void* tv_scrollbar_create(TVRect bounds) {
    return new TScrollBar(toTRect(bounds));
}

void tv_scrollbar_set_params(void* sb, int value, int min, int max, int pgStep, int arStep) {
    ((TScrollBar*)sb)->setParams(value, min, max, pgStep, arStep);
}

void tv_scrollbar_set_value(void* sb, int value) {
    ((TScrollBar*)sb)->setValue(value);
}

int tv_scrollbar_get_value(void* sb) {
    return ((TScrollBar*)sb)->value;
}

void tv_view_set_grow_mode(void* view, unsigned short mode) {
    ((TView*)view)->growMode = mode;
}

// ---- Window methods ----

void* tv_window_standard_scrollbar(void* win, unsigned short options) {
    return ((TWindow*)win)->standardScrollBar(options);
}

// ---- TFileDialog ----

void* tv_file_dialog_create(const char* wildcard, const char* title,
                              const char* inputName, unsigned short flags,
                              unsigned short histId) {
    return new TFileDialog(wildcard, title, inputName, flags, histId);
}

int tv_file_dialog_get_filename(void* dlg, char* buf, int bufsize) {
    char tmpBuf[MAXPATH];
    ((TFileDialog*)dlg)->getFileName(tmpBuf);
    strncpy(buf, tmpBuf, (size_t)bufsize);
    buf[bufsize-1] = '\0';
    return (int)strlen(buf);
}

// ---- TChDirDialog ----

void* tv_chdir_dialog_create(unsigned short opts, unsigned short histId) {
    return new TChDirDialog(opts, histId);
}

// ---- messageBox ----

unsigned short tv_message_box(const char* msg, unsigned short flags) {
    return messageBox(msg, flags);
}

unsigned short tv_message_box_fmt(unsigned short flags, const char* fmt, ...) {
    va_list args;
    va_start(args, fmt);
    char buf[256];
    vsnprintf(buf, sizeof(buf), fmt, args);
    va_end(args);
    return messageBox(buf, flags);
}

// ---- TInputLine ----

void* tv_input_line_create(TVRect bounds, int maxLen) {
    return new TInputLine(toTRect(bounds), maxLen);
}

const char* tv_input_line_get_data(void* il) {
    return ((TInputLine*)il)->data;
}

void tv_input_line_set_data(void* il, const char* text) {
    TInputLine* inp = (TInputLine*)il;
    strncpy(inp->data, text, (size_t)inp->maxLen);
    inp->data[inp->maxLen] = '\0';
    inp->selectAll(True);
    inp->drawView();
}

// ---- TLabel ----

void* tv_label_create(TVRect bounds, const char* text, void* link) {
    return new TLabel(toTRect(bounds), text, (TView*)link);
}

// ---- TSItem / TCheckBoxes / TRadioButtons ----

void* tv_sitem_create(const char* text, void* next) {
    return new TSItem(text, (TSItem*)next);
}

void* tv_checkboxes_create(TVRect bounds, void* sitem) {
    return new TCheckBoxes(toTRect(bounds), (TSItem*)sitem);
}

void* tv_radiobuttons_create(TVRect bounds, void* sitem) {
    return new TRadioButtons(toTRect(bounds), (TSItem*)sitem);
}

// ---- THistory ----

void* tv_history_create(TVRect bounds, void* inputLine, unsigned short histId) {
    return new THistory(toTRect(bounds), (TInputLine*)inputLine, histId);
}

// ---- TParamText ----

void* tv_param_text_create(TVRect bounds, const char* text, int paramCount) {
    return new TParamText(toTRect(bounds));
}

void tv_param_text_set_text(void* pt, const char* fmt, ...) {
    // TParamText::setText is variadic - simplified to just the format string
    ((TParamText*)pt)->setText(fmt);
}

// ---- THelpFile / THelpWindow ----

void* tv_help_file_create(const char* filename) {
    fpstream* s = new fpstream(filename, std::ios::in | std::ios::binary);
    if (!s->good()) { delete s; return nullptr; }
    return new THelpFile(*s);
}

void* tv_help_window_create(void* helpFile, unsigned short ctx) {
    if (!helpFile) return nullptr;
    return new THelpWindow((THelpFile*)helpFile, ctx);
}

// ---- TColorDialog / TColorGroup / TColorItem ----

void* tv_color_item_create(const char* name, unsigned char index) {
    return new TColorItem(name, index);
}

void* tv_color_item_chain(void* item1, void* item2) {
    return &(*(TColorItem*)item1 + *(TColorItem*)item2);
}

void* tv_color_group_create(const char* name) {
    return new TColorGroup(name);
}

void* tv_color_group_add_item(void* group, void* item) {
    return &(*(TColorGroup*)group + *(TColorItem*)item);
}

void* tv_color_group_chain(void* group1, void* group2) {
    return &(*(TColorGroup*)group1 + *(TColorGroup*)group2);
}

void* tv_color_dialog_create(void* palette, void* groups) {
    return new TColorDialog((TPalette*)palette, (TColorGroup*)groups);
}

void tv_color_dialog_set_data_from_app(void* dialog, void* app) {
    TProgram* prog = (TProgram*)app;
    ((TColorDialog*)dialog)->setData(&prog->getPalette());
}

// ---- TEditWindow ----

void* tv_edit_window_create(TVRect bounds, const char* filename, int number) {
    return new TEditWindow(toTRect(bounds), filename, number);
}

static ushort defEditorDialogFunc(int dialog, ...) {
    switch (dialog) {
        case edSaveModify:  return cmNo;
        case edSaveUntitled: return cmNo;
        default:            return cmCancel;
    }
}

void tv_editor_set_default_dialog(void) {
    TEditor::editorDialog = defEditorDialogFunc;
}

// ---- Editor introspection ----

int tv_editor_is_edit_window(void* view) {
    return dynamic_cast<TEditWindow*>((TView*)view) != nullptr ? 1 : 0;
}

const char* tv_editor_get_filename(void* edit_window) {
    TEditWindow* ew = dynamic_cast<TEditWindow*>((TView*)edit_window);
    if (!ew || !ew->editor) return nullptr;
    TFileEditor* fe = dynamic_cast<TFileEditor*>(ew->editor);
    return fe ? fe->fileName : nullptr;
}

void tv_editor_get_cursor_pos(void* edit_window, int* out_line, int* out_col) {
    TEditWindow* ew = dynamic_cast<TEditWindow*>((TView*)edit_window);
    if (!ew || !ew->editor) { *out_line = 0; *out_col = 0; return; }
    *out_line = ew->editor->curPos.y + 1;  // 1-based
    *out_col  = ew->editor->curPos.x + 1;
}

void tv_editor_set_cursor_line_col(void* edit_window, int line, int col) {
    TEditWindow* ew = dynamic_cast<TEditWindow*>((TView*)edit_window);
    if (!ew || !ew->editor) return;
    TEditor* ed = ew->editor;
    // Move to the start of the target line
    uint pos = ed->lineStart(line - 1);
    // Advance by (col - 1) characters within the line
    uint lineEnd = ed->lineStart(line);
    for (int i = 1; i < col && pos < lineEnd; i++)
        pos++;
    ed->setCurPtr(pos, 0);  // 0 = no selection extend
    ed->trackCursor(True);
}

int tv_editor_get_line_count(void* edit_window) {
    TEditWindow* ew = dynamic_cast<TEditWindow*>((TView*)edit_window);
    if (!ew || !ew->editor) return 0;
    return ew->editor->limit.y;
}

void tv_editor_set_selection(void* edit_window, unsigned int sel_start, unsigned int sel_end) {
    TEditWindow* ew = dynamic_cast<TEditWindow*>((TView*)edit_window);
    if (!ew || !ew->editor) return;
    ew->editor->setSelect(sel_start, sel_end, False);
    ew->editor->drawView();
}

unsigned int tv_editor_line_start(void* edit_window, int line) {
    TEditWindow* ew = dynamic_cast<TEditWindow*>((TView*)edit_window);
    if (!ew || !ew->editor) return 0;
    TEditor* ed = ew->editor;
    uint ptr = 0;
    for (int i = 0; i < line && ptr < ed->bufLen; i++)
        ptr = ed->nextLine(ptr);
    return ptr;
}

unsigned int tv_editor_line_end(void* edit_window, int line) {
    TEditWindow* ew = dynamic_cast<TEditWindow*>((TView*)edit_window);
    if (!ew || !ew->editor) return 0;
    uint start = tv_editor_line_start(edit_window, line);
    return ew->editor->lineEnd(start);
}

// ---- TFileViewer / TFileWindow (read-only file viewer) ----

#include <fstream>

class TVLineCollection : public TCollection {
public:
    TVLineCollection(short lim, short delta) : TCollection(lim, delta) {}
    virtual void freeItem(void* p) { delete[] (char*)p; }
private:
    virtual void* readItem(ipstream&) { return 0; }
    virtual void writeItem(void*, opstream&) {}
};

class TVFileViewer : public TScroller {
public:
    char* fileName;
    TCollection* fileLines;
    Boolean isValid;

    TVFileViewer(const TRect& bounds, TScrollBar* hSB, TScrollBar* vSB, const char* fName)
        : TScroller(bounds, hSB, vSB)
    {
        growMode = gfGrowHiX | gfGrowHiY;
        isValid = True;
        fileName = nullptr;
        readFile(fName);
    }

    ~TVFileViewer() {
        delete[] fileName;
        destroy(fileLines);
    }

    virtual void draw() override {
        TColorAttr c = getColor(1);
        for (short i = 0; i < size.y; i++) {
            TDrawBuffer b;
            b.moveChar(0, ' ', c, (short)size.x);
            if (delta.y + i < fileLines->getCount()) {
                char* p = (char*)fileLines->at(delta.y + i);
                if (p)
                    b.moveStr(0, p, c, (short)size.x, (short)delta.x);
            }
            writeBuf(0, i, (short)size.x, 1, b);
        }
    }

    virtual void scrollDraw() override {
        TScroller::scrollDraw();
        draw();
    }

    void readFile(const char* fName) {
        delete[] fileName;
        limit.x = 0;
        fileName = newStr(fName);
        fileLines = new TVLineCollection(5, 5);
        std::ifstream fileToView(fName);
        if (!fileToView) {
            messageBox(mfError | mfOKButton, "Failed to open file '%s'.", fName);
            isValid = False;
        } else {
            std::string line;
            while (std::getline(fileToView, line)) {
                int w = (int)line.size();
                if (w > limit.x) limit.x = w;
                fileLines->insert(newStr(line.c_str()));
            }
            isValid = True;
        }
        limit.y = fileLines->getCount();
    }

    virtual void setState(ushort aState, Boolean enable) override {
        TScroller::setState(aState, enable);
        if (enable && (aState & sfExposed))
            setLimit(limit.x, limit.y);
    }

    virtual Boolean valid(ushort) override {
        return isValid;
    }
};

static short tvFileWinNumber = 0;

class TVFileWindow : public TWindow {
public:
    TVFileWindow(const char* fileName)
        : TWindowInit(&TVFileWindow::initFrame),
          TWindow(TProgram::deskTop->getExtent(), fileName, tvFileWinNumber++)
    {
        options |= ofTileable;
        TRect r(getExtent());
        r.grow(-1, -1);
        insert(new TVFileViewer(r,
            standardScrollBar(sbHorizontal | sbHandleKeyboard),
            standardScrollBar(sbVertical | sbHandleKeyboard),
            fileName));
    }
};

void* tv_file_window_create(const char* filename) {
    return new TVFileWindow(filename);
}

// ---- TTerminal write ----

int tv_terminal_write(void* terminal, const char* str, int len) {
    // TTerminal inherits from TTextDevice which has a write method
    // but the easiest way is to use the streambuf interface
    TTerminal* t = (TTerminal*)terminal;
    for (int i = 0; i < len; i++) {
        t->do_sputn(&str[i], 1);
    }
    return len;
}

// ---- App suspend/resume/redraw/dosShell ----

void tv_app_dos_shell(void* app) {
    ((TApplication*)app)->dosShell();
}

void tv_app_suspend(void* app) {
    ((TApplication*)app)->suspend();
}

void tv_app_resume(void* app) {
    ((TApplication*)app)->resume();
}

void tv_app_redraw(void* app) {
    ((TProgram*)app)->redraw();
}

int tv_app_shell_exec(void* app, const char* cmd) {
    ((TApplication*)app)->suspend();
    int rc = system(cmd);
    ((TApplication*)app)->resume();
    ((TProgram*)app)->redraw();
    return rc;
}

// ---- TMemo ----

void* tv_memo_create(TVRect bounds, void* hScrollBar, void* vScrollBar,
                      void* indicator, unsigned int bufSize) {
    return new TMemo(toTRect(bounds), (TScrollBar*)hScrollBar, (TScrollBar*)vScrollBar,
                     (TIndicator*)indicator, bufSize);
}

// ---- TTerminal ----

void* tv_terminal_create(TVRect bounds, void* hScrollBar, void* vScrollBar,
                           unsigned int bufSize) {
    return new TTerminal(toTRect(bounds), (TScrollBar*)hScrollBar, (TScrollBar*)vScrollBar, bufSize);
}

// ---- App cascade/tile ----

void tv_app_cascade(void* app) {
    ((TApplication*)app)->cascade();
}

void tv_app_tile(void* app) {
    ((TApplication*)app)->tile();
}

// ---- TCommandSet ----

void tv_app_enable_command(unsigned short cmd) {
    TView::enableCommand(cmd);
}

void tv_app_disable_command(unsigned short cmd) {
    TView::disableCommand(cmd);
}

// ---- Screen mode ----

unsigned short tv_screen_get_mode(void) {
    return TScreen::screenMode;
}

void tv_app_set_screen_mode(void* app, unsigned short mode) {
    ((TProgram*)app)->setScreenMode(mode);
}

// ---- View state/event ----

int tv_view_get_state(void* view, unsigned short state) {
    return ((TView*)view)->getState(state) ? 1 : 0;
}

void tv_view_set_cursor(void* view, int x, int y) {
    ((TView*)view)->setCursor(x, y);
}

void tv_view_show_cursor(void* view) {
    ((TView*)view)->showCursor();
}

unsigned short tv_view_get_help_ctx(void* view) {
    return ((TView*)view)->helpCtx;
}

void tv_view_set_help_ctx(void* view, unsigned short ctx) {
    ((TView*)view)->helpCtx = ctx;
}

void tv_view_set_event_mask(void* view, unsigned short mask) {
    ((TView*)view)->eventMask = mask;
}

// ---- Desktop forEach/firstThat ----

// Callback adapter: tvision uses (TView*, void*) -> Boolean
// We wrap it to match the Zig-friendly (void*, void*) -> int signature
struct ForEachAdapter {
    TVForEachFunc zigFunc;
    void* zigArg;
};

static void forEachWrapper(TView* view, void* arg) {
    ForEachAdapter* adapter = (ForEachAdapter*)arg;
    adapter->zigFunc(view, adapter->zigArg);
}

static Boolean firstThatWrapper(TView* view, void* arg) {
    ForEachAdapter* adapter = (ForEachAdapter*)arg;
    return adapter->zigFunc(view, adapter->zigArg) != 0;
}

void tv_desktop_for_each(void* desktop, TVForEachFunc func, void* arg) {
    ForEachAdapter adapter = { func, arg };
    ((TGroup*)desktop)->forEach(forEachWrapper, &adapter);
}

void* tv_desktop_first_that(void* desktop, TVForEachFunc func, void* arg) {
    ForEachAdapter adapter = { func, arg };
    return ((TGroup*)desktop)->firstThat(firstThatWrapper, &adapter);
}

// ---- TNode ----

void* tv_node_create(const char* text, void* children, void* next, int expanded) {
    return new TNode(text, (TNode*)children, (TNode*)next, expanded ? True : False);
}

// ---- TOutline bridge ----

class TVOutlineBridge : public TOutline {
public:
    void* zigSelf;
    TVOutlineFocusedFunc focusedCb;

    TVOutlineBridge(const TRect& bounds, TScrollBar* hsb, TScrollBar* vsb, TNode* root,
                    TVOutlineFocusedFunc cb, void* self)
        : TOutline(bounds, hsb, vsb, root),
          zigSelf(self), focusedCb(cb) {}

    virtual void focused(int i) override {
        foc = i;
        if (focusedCb) focusedCb(zigSelf, i);
    }

    void getCurrentPath(char* buffer, int bufferSize) {
        char temp1[256] = {0}, temp2[256] = {0};
        TNode* current = getNode(foc);
        TNode* rootNode = getRoot();

        while (current != rootNode && current != nullptr) {
            strncpy(temp2, temp1, sizeof(temp2)-1);
            strncpy(temp1, current->text, sizeof(temp1)-1);
            strncat(temp1, "/", sizeof(temp1)-1);
            strncat(temp1, temp2, sizeof(temp1)-1);
            // Find parent
            current = findParent(rootNode, current);
        }
        strncpy(buffer, rootNode->text, bufferSize-1);
        buffer[bufferSize-1] = '\0';
        size_t len = strlen(buffer);
        if (len > 0 && buffer[len-1] != '/') {
            strncat(buffer, "/", bufferSize-1);
        }
        strncat(buffer, temp1, bufferSize-1);
    }

private:
    TNode* findParent(TNode* root, TNode* target) {
        if (!root) return nullptr;
        TNode* child = root->childList;
        while (child) {
            if (child == target) return root;
            TNode* found = findParent(child, target);
            if (found) return found;
            child = child->next;
        }
        return nullptr;
    }
};

void* tv_outline_create(TVRect bounds, void* hsb, void* vsb, void* root,
                          TVOutlineFocusedFunc focused_cb, void* zig_self) {
    return new TVOutlineBridge(toTRect(bounds), (TScrollBar*)hsb, (TScrollBar*)vsb,
                                (TNode*)root, focused_cb, zig_self);
}

void tv_outline_get_current_path(void* outline, char* buffer, int bufsize) {
    ((TVOutlineBridge*)outline)->getCurrentPath(buffer, bufsize);
}

int tv_outline_get_focused(void* outline) {
    return ((TVOutlineBridge*)outline)->foc;
}

// ---- Window palette/title ----

void tv_window_set_palette(void* win, int pal) {
    ((TWindow*)win)->palette = pal;
}

void tv_window_set_title(void* win, const char* title) {
    TWindow* w = (TWindow*)win;
    delete[] w->title;
    w->title = newStr(title);
    if (w->frame)
        w->frame->drawView();
}

// ---- TScreen flush ----

void tv_screen_flush(void) {
    TScreen::flushScreen();
}

// ---- Group remove ----

void tv_group_remove(void* group, void* view) {
    ((TGroup*)group)->remove((TView*)view);
}

// ---- insertWindow ----

void* tv_app_insert_window(void* app, void* window) {
    return ((TProgram*)app)->insertWindow((TWindow*)window);
}

} // extern "C"
