#ifndef TVISION_DIALOGS_H
#define TVISION_DIALOGS_H

#include <tvision/views.h>
#include <tvision/collections.h>

/* Dialog palette constants */
enum {
    dpBlueDialog = 0,
    dpCyanDialog = 1,
    dpGrayDialog = 2
};

/* Button flags */
enum {
    bfNormal  = 0x00,
    bfDefault = 0x01,
    bfLeftJust = 0x02,
    bfBroadcast = 0x04
};

/* File dialog options */
enum {
    fdOKButton      = 0x0001,
    fdOpenButton    = 0x0002,
    fdReplaceButton = 0x0004,
    fdClearButton   = 0x0008,
    fdHelpButton    = 0x0010,
    fdNoLoadDir     = 0x0100
};

/* File dialog commands */
enum {
    cmFileOpen         = 1001,
    cmFileReplace      = 1002,
    cmFileClear        = 1003,
    cmFileInit         = 1004,
    cmFileFocused      = 1005,
    cmFileDoubleClicked= 1006,
    cmChangeDir        = 1007,
    cmRevert           = 1008
};

/* ChDir dialog options */
enum {
    cdNormal    = 0x0000,
    cdNoLoadDir = 0x0001,
    cdHelpButton= 0x0002
};

/* Message box flags */
enum {
    mfWarning     = 0x0000,
    mfError       = 0x0001,
    mfInformation = 0x0002,
    mfConfirmation= 0x0003,

    mfYesButton   = 0x0100,
    mfNoButton    = 0x0200,
    mfOKButton    = 0x0400,
    mfCancelButton= 0x0800,

    mfYesNoCancel = mfYesButton | mfNoButton | mfCancelButton,
    mfOKCancel    = mfOKButton | mfCancelButton
};

/* Color selector commands */
enum {
    cmColorForegroundChanged = 71,
    cmColorBackgroundChanged = 72,
    cmColorSet               = 73,
    cmNewColorItem           = 74,
    cmNewColorIndex          = 75,
    cmSaveColorIndex         = 76
};

/* Broadcast commands (cmReceivedFocus/cmReleasedFocus in views.h) */
enum {
    cmRecordHistory     = 60,
    cmListItemSelected  = 14
    /* cmCommandSetChanged defined in app.h */
};

/* TSearchRec - file search record */
typedef struct TSearchRec {
    uchar attr;
    long time;
    long size;
    char name[260];
} TSearchRec;

/* File attributes */
enum {
    FA_RDONLY = 0x01,
    FA_HIDDEN = 0x02,
    FA_SYSTEM = 0x04,
    FA_ARCH   = 0x20,
    FA_DIREC  = 0x10
};

/* TDirEntry */
typedef struct TDirEntry {
    char *text_str;
    char *dir_str;
} TDirEntry;

/* Forward declarations */
typedef struct TDialog TDialog;
typedef struct TStatusLine TStatusLine;
typedef struct TStatusItem TStatusItem;
typedef struct TStatusDef TStatusDef;
typedef struct THistory THistory;
typedef struct THistoryViewer THistoryViewer;
typedef struct THistoryWindow THistoryWindow;
typedef struct TColorItem TColorItem;
typedef struct TColorGroup TColorGroup;
typedef struct TButton TButton;
typedef struct TStaticText TStaticText;
typedef struct TLabel TLabel;
typedef struct TInputLine TInputLine;
typedef struct TScrollBar TScrollBar;
typedef struct TScroller TScroller;

/* TDialog - extends TWindow */
struct TDialog {
    TWindow window;
};

void tdialog_init(TDialog *self, TRect bounds, const char *aTitle);
void tdialog_destroy(TDialog *self);
void tdialog_handle_event(TDialog *self, TEvent *event);
Boolean tdialog_valid(TDialog *self, ushort command);
void tdialog_set_vtable(TDialog *self);

/* TStatusItem */
struct TStatusItem {
    TStatusItem *next;
    const char *text;
    ushort keyCode;
    ushort command;
};

TStatusItem *tstatusitem_create(const char *aText, ushort aKey, ushort aCmd);
void tstatusitem_destroy(TStatusItem *item);

/* TStatusDef */
struct TStatusDef {
    TStatusDef *next;
    ushort min;
    ushort max;
    TStatusItem *items;
};

TStatusDef *tstatusdef_create(ushort aMin, ushort aMax, TStatusItem *aItems);
void tstatusdef_destroy(TStatusDef *def);

/* TStatusLine */
struct TStatusLine {
    TView view;
    TStatusItem *items;
    TStatusDef *defs;
};

void tstatusline_init(TStatusLine *self, TRect bounds, TStatusDef *aDefs);
void tstatusline_destroy(TStatusLine *self);
void tstatusline_handle_event(TStatusLine *self, TEvent *event);
void tstatusline_draw(TStatusLine *self);
void tstatusline_update(TStatusLine *self);
const char *tstatusline_hint(TStatusLine *self, ushort ctx);

/* TStatusDef / TStatusItem builder helpers (C version of operator+) */
TStatusDef *tstatusdef_add_item(TStatusDef *def, TStatusItem *item);
TStatusDef *tstatusdef_chain(TStatusDef *d1, TStatusDef *d2);

/* THistory */
struct THistory {
    TView view;
    void *link; /* TInputLine* - opaque */
    ushort historyId;
};

void thistory_init(THistory *self, TRect bounds, void *aLink, ushort aHistoryId);
void thistory_destroy(THistory *self);
void thistory_handle_event(THistory *self, TEvent *event);

/* History list management */
void history_init(void);
void history_done(void);
void history_add(uchar id, const char *str);
const char *history_str(uchar id, int index);
ushort history_count(uchar id);
void history_clear(void);

/* THistoryViewer */
struct THistoryViewer {
    TView view; /* simplified - inherits from TListViewer conceptually */
    ushort historyId;
    short focused;
    short range;
};

/* THistoryWindow */
struct THistoryWindow {
    TWindow window;
    THistoryViewer *viewer;
};

void thistorywindow_init(THistoryWindow *self, TRect bounds, ushort historyId);
void thistorywindow_destroy(THistoryWindow *self);
void thistorywindow_get_selection(THistoryWindow *self, char *dest);

/* TColorItem */
struct TColorItem {
    const char *name;
    uchar index;
    TColorItem *next;
};

TColorItem *tcoloritem_create(const char *nm, uchar idx, TColorItem *nxt);
void tcoloritem_destroy(TColorItem *item);

/* TColorGroup */
struct TColorGroup {
    const char *name;
    TColorItem *items;
    TColorGroup *next;
    uchar index;
};

TColorGroup *tcolorgroup_create(const char *nm, TColorItem *itm, TColorGroup *nxt);
void tcolorgroup_destroy(TColorGroup *grp);

/* Color building helpers */
TColorItem *tcoloritem_chain(TColorItem *i1, TColorItem *i2);
TColorGroup *tcolorgroup_add_item(TColorGroup *g, TColorItem *i);
TColorGroup *tcolorgroup_chain(TColorGroup *g1, TColorGroup *g2);

/* TDirEntry helpers */
TDirEntry *tdirentry_create(const char *text, const char *dir);
void tdirentry_destroy(TDirEntry *e);
static inline const char *tdirentry_text(TDirEntry *e) { return e->text_str; }
static inline const char *tdirentry_dir(TDirEntry *e) { return e->dir_str; }

/* Message box functions */
ushort tv_message_box(const char *msg, ushort aOptions);
ushort tv_message_box_fmt(ushort aOptions, const char *fmt, ...);

/* Color dialog */
TDialog *tv_create_color_dialog(TColorGroup *groups);

/* ---- TStaticText ---- */
struct TStaticText {
    TView view;
    const char *text;
};

void tstatictext_init(TStaticText *self, TRect bounds, const char *aText);
void tstatictext_destroy(TStaticText *self);
void tstatictext_draw(TStaticText *self);
void tstatictext_get_text(TStaticText *self, char *s);

/* ---- TLabel ---- */
struct TLabel {
    TStaticText staticText;
    TView *link;
    Boolean light;
};

void tlabel_init(TLabel *self, TRect bounds, const char *aText, TView *aLink);
void tlabel_destroy(TLabel *self);
void tlabel_draw(TLabel *self);
void tlabel_handle_event(TLabel *self, TEvent *event);
void tlabel_shut_down(TLabel *self);

/* ---- TButton ---- */
struct TButton {
    TView view;
    const char *title;
    ushort command;
    ushort flags;
    Boolean amDefault;
    TTimerId animationTimer;
};

/* Button animation duration in ms */
enum { tbutton_animationDurationMs = 80 };

void tbutton_init(TButton *self, TRect bounds, const char *aTitle, ushort aCommand, ushort aFlags);
void tbutton_destroy(TButton *self);
void tbutton_draw(TButton *self);
void tbutton_draw_state(TButton *self, Boolean down);
void tbutton_handle_event(TButton *self, TEvent *event);
void tbutton_set_state(TButton *self, ushort aState, Boolean enable);
void tbutton_make_default(TButton *self, Boolean enable);
void tbutton_press(TButton *self);

/* ---- TScrollBar ---- */

/* Scroll bar part codes */
enum {
    sbLeftArrow  = 0,
    sbRightArrow = 1,
    sbPageLeft   = 2,
    sbPageRight  = 3,
    sbUpArrow    = 4,
    sbDownArrow  = 5,
    sbPageUp     = 6,
    sbPageDown   = 7,
    sbIndicator  = 8
};

/* Scroll bar options */
enum {
    sbHorizontal     = 0x000,
    sbVertical       = 0x001,
    sbHandleKeyboard = 0x002
};

/* Scroll bar broadcast commands */
enum {
    cmScrollBarChanged = 64,
    cmScrollBarClicked = 65
};

/* TScrollChars */
typedef char TScrollChars[5];

struct TScrollBar {
    TView view;
    int value;
    int minVal;
    int maxVal;
    int pgStep;
    int arStep;
    TScrollChars chars;
};

/* Default scroll bar character sets */
extern const TScrollChars tscrollbar_vChars;
extern const TScrollChars tscrollbar_hChars;

void tscrollbar_init(TScrollBar *self, TRect bounds);
void tscrollbar_destroy(TScrollBar *self);
void tscrollbar_draw(TScrollBar *self);
void tscrollbar_handle_event(TScrollBar *self, TEvent *event);
void tscrollbar_set_value(TScrollBar *self, int aValue);
void tscrollbar_set_range(TScrollBar *self, int aMin, int aMax);
void tscrollbar_set_step(TScrollBar *self, int aPgStep, int aArStep);
void tscrollbar_set_params(TScrollBar *self, int aValue, int aMin, int aMax, int aPgStep, int aArStep);
int tscrollbar_scroll_step(TScrollBar *self, int part);
void tscrollbar_scroll_draw(TScrollBar *self);
int tscrollbar_get_pos(TScrollBar *self);
int tscrollbar_get_size(TScrollBar *self);

/* ---- TScroller ---- */
struct TScroller {
    TView view;
    TPoint delta;
    TPoint limit;
    int drawLock;
    Boolean drawFlag;
    TScrollBar *hScrollBar;
    TScrollBar *vScrollBar;
};

void tscroller_init(TScroller *self, TRect bounds, TScrollBar *aHScrollBar, TScrollBar *aVScrollBar);
void tscroller_destroy(TScroller *self);
void tscroller_handle_event(TScroller *self, TEvent *event);
void tscroller_set_state(TScroller *self, ushort aState, Boolean enable);
void tscroller_change_bounds(TScroller *self, TRect bounds);
void tscroller_scroll_to(TScroller *self, int x, int y);
void tscroller_set_limit(TScroller *self, int x, int y);
void tscroller_check_draw(TScroller *self);
void tscroller_scroll_draw(TScroller *self);
void tscroller_shut_down(TScroller *self);

/* ---- TInputLine ---- */

/* InputLine limit modes */
enum {
    ilMaxBytes = 0,
    ilMaxWidth = 1,
    ilMaxChars = 2
};

/* Arrow/indicator characters */
extern const char tview_leftArrow;
extern const char tview_rightArrow;

struct TInputLine {
    TView view;
    char *data;
    char *oldData;
    int maxLen;
    int maxWidth;
    int maxChars;
    int curPos;
    int firstPos;
    int selStart;
    int selEnd;
    int anchor;
    int oldCurPos;
    int oldFirstPos;
    int oldSelStart;
    int oldSelEnd;
    void *validator; /* TValidator* - opaque */
};

void tinputline_init(TInputLine *self, TRect bounds, int limit);
void tinputline_destroy(TInputLine *self);
void tinputline_draw(TInputLine *self);
void tinputline_handle_event(TInputLine *self, TEvent *event);
void tinputline_set_state(TInputLine *self, ushort aState, Boolean enable);
void tinputline_select_all(TInputLine *self, Boolean enable);
void tinputline_set_data(TInputLine *self, void *rec);
void tinputline_get_data(TInputLine *self, void *rec);
ushort tinputline_data_size(TInputLine *self);
Boolean tinputline_valid(TInputLine *self, ushort cmd);

/* Utility: extract hot key character from ~X~ text */
char tv_hot_key(TStringView s);

/* ---- TSItem - simple linked list of strings for cluster init ---- */
typedef struct TSItem TSItem;
struct TSItem {
    const char *value;
    TSItem *next;
};

TSItem *tsitem_create(const char *aValue, TSItem *aNext);
void tsitem_destroy(TSItem *item);

/* ---- TCluster ---- */
typedef struct TCluster TCluster;

struct TCluster {
    TView view;
    uint32_t value;
    uint32_t enableMask;
    int sel;
    TStringCollection *strings;
    /* Virtual method callbacks (overridden by TCheckBoxes, TRadioButtons) */
    void (*press)(TCluster *self, int item);
    Boolean (*mark)(TCluster *self, int item);
    void (*movedTo)(TCluster *self, int item);
};

void tcluster_init(TCluster *self, TRect bounds, TSItem *aStrings);
void tcluster_destroy(TCluster *self);
void tcluster_handle_event(TCluster *self, TEvent *event);
void tcluster_draw_multi_box(TCluster *self, const char *icon, const char *marker);
void tcluster_draw_box(TCluster *self, const char *icon, char marker);
void tcluster_set_state(TCluster *self, ushort aState, Boolean enable);
void tcluster_set_data(TCluster *self, void *rec);
void tcluster_get_data(TCluster *self, void *rec);
ushort tcluster_data_size(TCluster *self);
void tcluster_set_button_state(TCluster *self, uint32_t aMask, Boolean enable);
Boolean tcluster_button_state(TCluster *self, int item);
Boolean tcluster_mark(TCluster *self, int item);
uchar tcluster_multi_mark(TCluster *self, int item);
void tcluster_press(TCluster *self, int item);
void tcluster_moved_to(TCluster *self, int item);
int tcluster_column(TCluster *self, int item);
int tcluster_row(TCluster *self, int item);
int tcluster_find_sel(TCluster *self, TPoint p);

/* ---- TRadioButtons ---- */
typedef struct TRadioButtons TRadioButtons;

struct TRadioButtons {
    TCluster cluster;
};

void tradiobuttons_init(TRadioButtons *self, TRect bounds, TSItem *aStrings);
void tradiobuttons_destroy(TRadioButtons *self);
void tradiobuttons_draw(TRadioButtons *self);
Boolean tradiobuttons_mark(TRadioButtons *self, int item);
void tradiobuttons_press(TRadioButtons *self, int item);
void tradiobuttons_moved_to(TRadioButtons *self, int item);
void tradiobuttons_set_data(TRadioButtons *self, void *rec);

/* ---- TCheckBoxes ---- */
typedef struct TCheckBoxes TCheckBoxes;

struct TCheckBoxes {
    TCluster cluster;
};

void tcheckboxes_init(TCheckBoxes *self, TRect bounds, TSItem *aStrings);
void tcheckboxes_destroy(TCheckBoxes *self);
void tcheckboxes_draw(TCheckBoxes *self);
Boolean tcheckboxes_mark(TCheckBoxes *self, int item);
void tcheckboxes_press(TCheckBoxes *self, int item);

/* ---- TListViewer ---- */
typedef struct TListViewer TListViewer;

struct TListViewer {
    TView view;
    TScrollBar *hScrollBar;
    TScrollBar *vScrollBar;
    short numCols;
    short topItem;
    short focused;
    short range;
    /* Virtual method callbacks (overridden by subclasses) */
    void (*getText)(TListViewer *self, char *dest, short item, short maxLen);
    void (*focusItemCb)(TListViewer *self, short item);
    Boolean (*isSelectedCb)(TListViewer *self, short item);
    void (*handleEventCb)(TListViewer *self, TEvent *event);
};

void tlistviewer_init(TListViewer *self, TRect bounds, ushort aNumCols,
                      TScrollBar *aHScrollBar, TScrollBar *aVScrollBar);
void tlistviewer_destroy(TListViewer *self);
void tlistviewer_draw(TListViewer *self);
void tlistviewer_handle_event(TListViewer *self, TEvent *event);
void tlistviewer_set_state(TListViewer *self, ushort aState, Boolean enable);
void tlistviewer_focus_item(TListViewer *self, short item);
void tlistviewer_focus_item_num(TListViewer *self, short item);
void tlistviewer_set_range(TListViewer *self, short aRange);
void tlistviewer_select_item(TListViewer *self, short item);
void tlistviewer_get_text(TListViewer *self, char *dest, short item, short maxLen);
Boolean tlistviewer_is_selected(TListViewer *self, short item);
void tlistviewer_shut_down(TListViewer *self);
void tlistviewer_change_bounds(TListViewer *self, TRect bounds);

/* ---- TListBox ---- */
typedef struct TListBox TListBox;

typedef struct TListBoxRec {
    TCollection *items;
    ushort selection;
} TListBoxRec;

struct TListBox {
    TListViewer listviewer;
    TCollection *items;
};

void tlistbox_init(TListBox *self, TRect bounds, ushort aNumCols, TScrollBar *aScrollBar);
void tlistbox_destroy(TListBox *self);
ushort tlistbox_data_size(TListBox *self);
void tlistbox_get_data(TListBox *self, void *rec);
void tlistbox_get_text(TListBox *self, char *dest, short item, short maxLen);
void tlistbox_new_list(TListBox *self, TCollection *aList);
void tlistbox_set_data(TListBox *self, void *rec);

/* ---- newStr helper ---- */
char *tv_new_str(const char *s);

#endif /* TVISION_DIALOGS_H */
