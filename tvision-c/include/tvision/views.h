#ifndef TVISION_VIEWS_H
#define TVISION_VIEWS_H

#include <tvision/ttypes.h>
#include <tvision/events.h>
#include <tvision/scrncell.h>

/* View commands */
enum {
    cmValid       = 0,
    cmQuit        = 1,
    cmError       = 2,
    cmMenu        = 3,
    cmClose       = 4,
    cmZoom        = 5,
    cmResize      = 6,
    cmNext        = 7,
    cmPrev        = 8,
    cmHelp        = 9,
    cmOK          = 10,
    cmCancel      = 11,
    cmYes         = 12,
    cmNo          = 13,
    cmDefault     = 14,
    cmNew         = 30,
    cmOpen        = 31,
    cmSave        = 32,
    cmSaveAs      = 33,
    cmSaveAll     = 34,
    cmSaveDone    = 35,
    cmUndo        = 37,
    cmCut         = 38,
    cmCopy        = 39,
    cmPaste       = 40,
    cmClear       = 41,
    cmReceivedFocus   = 50,
    cmReleasedFocus   = 51,
    cmSelectWindowNum = 52,
    cmEncoding    = 59,
    cmFind        = 82,
    cmReplace     = 83,
    cmSearchAgain = 84
};

/* State flags */
enum {
    sfVisible    = 0x001,
    sfCursorVis  = 0x002,
    sfCursorIns  = 0x004,
    sfShadow     = 0x008,
    sfActive     = 0x010,
    sfSelected   = 0x020,
    sfFocused    = 0x040,
    sfDragging   = 0x080,
    sfDisabled   = 0x100,
    sfModal      = 0x200,
    sfDefault    = 0x400,
    sfExposed    = 0x800
};

/* Option flags */
enum {
    ofSelectable   = 0x001,
    ofTopSelect    = 0x002,
    ofFirstClick   = 0x004,
    ofFramed       = 0x008,
    ofPreProcess   = 0x010,
    ofPostProcess  = 0x020,
    ofBuffered     = 0x040,
    ofTileable     = 0x080,
    ofCenterX      = 0x100,
    ofCenterY      = 0x200,
    ofValidate     = 0x400
};

/* Grow flags */
enum {
    gfGrowLoX  = 0x01,
    gfGrowLoY  = 0x02,
    gfGrowHiX  = 0x04,
    gfGrowHiY  = 0x08,
    gfGrowAll  = 0x0F,
    gfGrowRel  = 0x10,
    gfFixed    = 0x20
};

/* Drag mode flags */
enum {
    dmDragMove     = 0x01,
    dmDragGrow     = 0x02,
    dmDragGrowLeft = 0x04,
    dmLimitLoX     = 0x10,
    dmLimitLoY     = 0x20,
    dmLimitHiX     = 0x40,
    dmLimitHiY     = 0x80,
    dmLimitAll     = 0xF0
};

/* Help context */
enum {
    hcNoContext = 0,
    hcDragging = 1
};

/* Window flags */
enum {
    wfMove  = 0x01,
    wfGrow  = 0x02,
    wfClose = 0x04,
    wfZoom  = 0x08
};

/* Window number */
enum {
    wnNoNumber = 0
};

/* Window palette */
enum {
    wpBlueWindow = 0,
    wpCyanWindow = 1,
    wpGrayWindow = 2
};

/* Phase types for event handling */
enum {
    phFocused     = 0,
    phPreProcess  = 1,
    phPostProcess = 2
};

/* Select modes */
enum {
    normalSelect = 0,
    enterSelect  = 1,
    leaveSelect  = 2
};

/* Event class masks */
enum {
    positionalEvents = 0x002F & ~0x0020,  /* evMouse & ~evMouseWheel */
    focusedEvents    = 0x0010 | 0x0100    /* evKeyboard | evCommand */
};

/* Global shadow settings */
extern TPoint tv_shadowSize;
extern TColorAttr tv_shadowAttr;

/* Forward declarations */
typedef struct TObject TObject;
typedef struct TView TView;
typedef struct TGroup TGroup;
typedef struct TWindow TWindow;
typedef struct TFrame TFrame;

/* TObject vtable */
typedef struct TObjectVTable {
    void (*destroy)(TObject *self);
} TObjectVTable;

struct TObject {
    const TObjectVTable *vtable;
};

void tobject_init(TObject *self);
void tobject_destroy(TObject *obj);

/* TView vtable */
typedef struct TViewVTable {
    TObjectVTable base;
    void (*handleEvent)(TView *self, TEvent *event);
    void (*draw)(TView *self);
    void (*setState)(TView *self, ushort aState, Boolean enable);
    TColorAttr (*mapColor)(TView *self, uchar index);
    void (*changeBounds)(TView *self, TRect bounds);
    void (*shutDown)(TView *self);
    ushort (*getHelpCtx)(TView *self);
    Boolean (*valid)(TView *self, ushort command);
    void (*getEvent)(TView *self, TEvent *event);
    void (*putEvent)(TView *self, TEvent *event);
    void *(*getMessage)(TView *self, ushort what, ushort command, void *infoPtr);
    void (*sizeLimits)(TView *self, TPoint *minP, TPoint *maxP);
} TViewVTable;

struct TView {
    TObject base;
    TView *next;
    TView *owner; /* Actually TGroup* but stored as TView* for C compat */
    TPoint origin;
    TPoint size;
    TPoint cursor;
    TPoint resizeBalance;
    ushort state;
    ushort options;
    ushort growMode;
    ushort eventMask;
    ushort dragMode;
    ushort helpCtx;
    const uchar *palette;  /* View's palette data (maps view indices to owner indices) */
    uchar paletteLen;      /* Number of entries in the palette (0 = pass-through) */
};

void tview_init(TView *self, TRect bounds);
void tview_destroy(TView *self);
void tview_handle_event(TView *self, TEvent *event);
TColorAttr tview_map_color(TView *self, uchar index);
void tview_set_state(TView *self, ushort aState, Boolean enable);
void tview_shut_down(TView *self);

/* TView - draw and display */
void tview_draw_default(TView *self);
void tview_draw_view(TView *self);
Boolean tview_exposed(TView *self);

/* TView - write operations */
void tview_write_buf(TView *self, short x, short y, short w, short h, const TScreenCell *b);
void tview_write_line(TView *self, short x, short y, short w, short h, const TScreenCell *b);
void tview_write_char(TView *self, short x, short y, char c, uchar color, short count);
void tview_write_str(TView *self, short x, short y, const char *str, uchar color);
void tview_write_view(TView *self, short x, short y, short count, const TScreenCell *b);

/* TView - geometry */
TRect tview_get_bounds(const TView *self);
TRect tview_get_extent(const TView *self);
void tview_set_bounds(TView *self, TRect bounds);
void tview_calc_bounds(TView *self, TRect *bounds, TPoint delta);
void tview_size_limits(TView *self, TPoint *minP, TPoint *maxP);
void tview_change_bounds(TView *self, TRect bounds);
void tview_locate(TView *self, TRect *bounds);
void tview_grow_to(TView *self, short x, short y);
void tview_move_to(TView *self, short x, short y);

/* TView - coordinate conversion */
TPoint tview_make_local(TView *self, TPoint source);
TPoint tview_make_global(TView *self, TPoint source);

/* TView - visibility */
Boolean tview_focus(TView *self);
void tview_select(TView *self);
void tview_hide(TView *self);
void tview_show(TView *self);
void tview_make_first(TView *self);
void tview_put_in_front_of(TView *self, TView *target);

/* TView - cursor */
void tview_reset_cursor(TView *self);
void tview_draw_cursor(TView *self);
void tview_set_cursor(TView *self, int x, int y);
void tview_show_cursor(TView *self);
void tview_hide_cursor(TView *self);
void tview_block_cursor(TView *self);
void tview_normal_cursor(TView *self);

/* TView - navigation */
TView *tview_prev(TView *self);
TView *tview_next_view(TView *self);
TView *tview_prev_view(TView *self);
TView *tview_top_view(TView *self);

/* TView - event helpers */
void tview_clear_event(TView *self, TEvent *event);
Boolean tview_contains_mouse(TView *self, TEvent *event);
Boolean tview_mouse_in_view(TView *self, TPoint mouse);
Boolean tview_mouse_event(TView *self, TEvent *event, ushort mask);
void tview_key_event(TView *self, TEvent *event);

/* TView - drag support */
void tview_move_grow(TView *self, TPoint p, TPoint s,
                     TRect *limits, TPoint minSize, TPoint maxSize,
                     uchar mode);
void tview_drag_view(TView *self, TEvent *event, uchar mode,
                     TRect *limits, TPoint minSize, TPoint maxSize);

/* TView - draw helpers (used by setState) */
void tview_draw_hide(TView *self, TView *lastView);
void tview_draw_show(TView *self, TView *lastView);
void tview_draw_under_rect(TView *self, TRect *r, TView *lastView);
void tview_draw_under_view(TView *self, Boolean doShadow, TView *lastView);

/* TView - end modal */
void tview_end_modal(TView *self, ushort command);

/* TView - command set access */
Boolean tview_command_enabled(ushort command);
void tview_enable_command(ushort command);
void tview_disable_command(ushort command);

/* TGroup vtable */
typedef struct TGroupVTable {
    TViewVTable base;
    void (*getBuffer)(TGroup *self);
    void (*releaseBuffer)(TGroup *self);
} TGroupVTable;

struct TGroup {
    TView view;
    TView *current;
    TView *last;
    TScreenCell *buffer;
    TRect clip;
    int lockFlag;
    ushort phase;
    ushort endState;
    /* Store pending event for putEvent/getEvent */
    TEvent pendingEvent;
    Boolean hasPendingEvent;
};

void tgroup_init(TGroup *self, TRect bounds);
void tgroup_set_vtable(TGroup *self);
void tgroup_destroy(TGroup *self);
void tgroup_insert(TGroup *self, TView *view);
void tgroup_insert_before(TGroup *self, TView *p, TView *target);
void tgroup_insert_view(TGroup *self, TView *p, TView *target);
void tgroup_remove(TGroup *self, TView *p);
void tgroup_remove_view(TGroup *self, TView *p);
void tgroup_handle_event(TGroup *self, TEvent *event);
void tgroup_get_event(TGroup *self, TEvent *event);
void tgroup_put_event(TGroup *self, TEvent *event);
void tgroup_get_buffer(TGroup *self);
void tgroup_release_buffer(TGroup *self);
void tgroup_set_state(TGroup *self, ushort aState, Boolean enable);
void tgroup_draw(TGroup *self);
void tgroup_draw_subviews(TGroup *self, TView *p, TView *bottom);
void tgroup_redraw(TGroup *self);
void tgroup_change_bounds(TGroup *self, TRect bounds);
void *tgroup_message(TView *receiver, ushort what, ushort command, void *infoPtr);

/* TGroup - iteration */
TView *tgroup_first(TGroup *self);
void tgroup_for_each(TGroup *self, void (*func)(TView *, void *), void *args);
TView *tgroup_first_that(TGroup *self, Boolean (*func)(TView *, void *), void *args);
TView *tgroup_first_match(TGroup *self, ushort aState, ushort aOptions);
short tgroup_index_of(TGroup *self, TView *p);
TView *tgroup_at(TGroup *self, short index);

/* TGroup - selection */
void tgroup_select_next(TGroup *self, Boolean forwards);
void tgroup_select_view(TGroup *self, TView *p, Boolean enable);
void tgroup_focus_view(TGroup *self, TView *p, Boolean enable);
TView *tgroup_find_next(TGroup *self, Boolean forwards);
Boolean tgroup_focus_next(TGroup *self, Boolean forwards);
void tgroup_set_current(TGroup *self, TView *p, int mode);
void tgroup_reset_current(TGroup *self);
void tgroup_reset_cursor(TGroup *self);

/* TGroup - lock/unlock */
void tgroup_lock(TGroup *self);
void tgroup_unlock(TGroup *self);

/* TGroup - modal */
void tgroup_end_modal(TGroup *self, ushort command);
ushort tgroup_execute(TGroup *self);
ushort tgroup_exec_view(TGroup *self, TView *p);

/* TGroup - validation */
Boolean tgroup_valid(TGroup *self, ushort command);
ushort tgroup_get_help_ctx(TGroup *self);

/* Expose tgroup_exec_view for use by menus module (with custom execute function) */
ushort tgroup_exec_view_fn(TGroup *self, TView *p,
                            ushort (*executeFn)(TView *));

/* TFrame */
typedef struct TFrameVTable {
    TViewVTable base;
} TFrameVTable;

struct TFrame {
    TView view;
};

void tframe_init(TFrame *self, TRect bounds);
void tframe_destroy(TFrame *self);
void tframe_draw(TFrame *self);
void tframe_handle_event(TFrame *self, TEvent *event);
void tframe_set_state(TFrame *self, ushort aState, Boolean enable);
void tframe_frame_line(TFrame *self, TScreenCell *frameBuf, short y,
                       short n, TColorAttr color);

/* TFrame static data */
extern const char tframe_initFrame[19];
extern char tframe_frameChars[33];
extern const char *tframe_closeIcon;
extern const char *tframe_zoomIcon;
extern const char *tframe_unZoomIcon;
extern const char *tframe_dragIcon;
extern const char *tframe_dragLeftIcon;

/* TWindow */
struct TWindow {
    TGroup group;
    TFrame *frame;
    const char *title;
    short number;
    ushort flags;
    ushort zoomMode;
    TRect zoomRect;
    ushort palette;
};

void twindow_init(TWindow *self, TRect bounds, const char *title, short number);
void twindow_set_vtable(TWindow *self);
void twindow_set_palette(TWindow *self, ushort pal);
void twindow_destroy(TWindow *self);
void twindow_handle_event(TWindow *self, TEvent *event);
void twindow_set_state(TWindow *self, ushort aState, Boolean enable);
void twindow_shut_down(TWindow *self);
void twindow_close(TWindow *self);
void twindow_zoom(TWindow *self);
TFrame *twindow_init_frame(TRect r);
void twindow_size_limits(TWindow *self, TPoint *minP, TPoint *maxP);
const char *twindow_get_title(TWindow *self, short maxLen);

/* Minimum window size */
extern const TPoint tv_minWinSize;

/* Streaming stubs - type registration names */
extern const char *const tv_name_TView;
extern const char *const tv_name_TGroup;
extern const char *const tv_name_TWindow;
extern const char *const tv_name_TFrame;

/* message() helper - sends a message to a view and returns response */
static inline void *tv_message(TView *receiver, ushort what, ushort command, void *infoPtr) {
    return tgroup_message(receiver, what, command, infoPtr);
}

#endif /* TVISION_VIEWS_H */
