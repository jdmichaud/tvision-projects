/*------------------------------------------------------------*/
/* filename -       colorsel.c                                */
/*                                                            */
/* function(s)                                                */
/*            TColorSelector member functions                 */
/*            TMonoSelector member functions                  */
/*            TColorDisplay member functions                  */
/*            TColorGroupList member functions                */
/*            TColorItemList member functions                 */
/*            TColorDialog member functions                   */
/*------------------------------------------------------------*/

#include <tvision/dialogs.h>
#include <tvision/views.h>
#include <tvision/drawbuf.h>
#include <stdlib.h>
#include <string.h>

/* ---- TColorItem / TColorGroup constructors ---- */

TColorItem *tcoloritem_create(const char *nm, uchar idx, TColorItem *nxt)
{
    TColorItem *item = (TColorItem *)malloc(sizeof(TColorItem));
    if (item) {
        item->name = nm ? strdup(nm) : NULL;
        item->index = idx;
        item->next = nxt;
    }
    return item;
}

void tcoloritem_destroy(TColorItem *item)
{
    if (item) {
        free((char *)item->name);
        free(item);
    }
}

TColorGroup *tcolorgroup_create(const char *nm, TColorItem *itm, TColorGroup *nxt)
{
    TColorGroup *grp = (TColorGroup *)malloc(sizeof(TColorGroup));
    if (grp) {
        grp->name = nm ? strdup(nm) : NULL;
        grp->items = itm;
        grp->next = nxt;
        grp->index = 0;
    }
    return grp;
}

void tcolorgroup_destroy(TColorGroup *grp)
{
    if (grp) {
        free((char *)grp->name);
        /* Free all items in this group */
        TColorItem *cur = grp->items;
        while (cur != NULL) {
            TColorItem *next = cur->next;
            tcoloritem_destroy(cur);
            cur = next;
        }
        free(grp);
    }
}

/* Chain operations (C version of C++ operator+) */

TColorItem *tcoloritem_chain(TColorItem *i1, TColorItem *i2)
{
    if (i1 == NULL) return i2;
    TColorItem *cur = i1;
    while (cur->next != NULL)
        cur = cur->next;
    cur->next = i2;
    return i1;
}

TColorGroup *tcolorgroup_add_item(TColorGroup *g, TColorItem *i)
{
    if (g == NULL) return g;
    TColorGroup *grp = g;
    while (grp->next != NULL)
        grp = grp->next;

    if (grp->items == NULL)
        grp->items = i;
    else {
        TColorItem *cur = grp->items;
        while (cur->next != NULL)
            cur = cur->next;
        cur->next = i;
    }
    return g;
}

TColorGroup *tcolorgroup_chain(TColorGroup *g1, TColorGroup *g2)
{
    if (g1 == NULL) return g2;
    TColorGroup *cur = g1;
    while (cur->next != NULL)
        cur = cur->next;
    cur->next = g2;
    return g1;
}

/* ---- TColorSelector ---- */

typedef enum { csForeground = 0, csBackground = 1 } ColorSel;

typedef struct TColorSelector {
    TView view;
    ColorSel selType;
    uchar color;
} TColorSelector;

/* Icon character for color cell */
static const char colorsel_icon = '\xDB'; /* Full block */

static void tcolorselector_draw_impl(TView *self);
static void tcolorselector_handle_event_impl(TView *self, TEvent *event);

static TViewVTable tcolorselector_vtable;
static Boolean tcolorselector_vtable_inited = False;

void tcolorselector_init(TColorSelector *self, TRect bounds, int aSelType)
{
    tview_init(&self->view, bounds);
    if (!tcolorselector_vtable_inited) {
        memcpy(&tcolorselector_vtable, self->view.base.vtable, sizeof(TViewVTable));
        tcolorselector_vtable.draw = tcolorselector_draw_impl;
        tcolorselector_vtable.handleEvent = tcolorselector_handle_event_impl;
        tcolorselector_vtable_inited = True;
    }
    self->view.base.vtable = (const TObjectVTable *)&tcolorselector_vtable;
    self->view.options |= ofSelectable | ofFirstClick | ofFramed;
    self->view.eventMask |= evBroadcast;
    self->selType = (ColorSel)aSelType;
    self->color = 0;
}

void tcolorselector_destroy(TColorSelector *self)
{
    (void)self;
}

void tcolorselector_draw(TColorSelector *self)
{
    TDrawBuffer b;
    tdrawbuffer_init(&b);
    tdrawbuffer_move_char(&b, 0, ' ', tv_colorattr(0x70), (ushort)self->view.size.x);

    for (int i = 0; i < self->view.size.y; i++) {
        if (i < 4) {
            for (int j = 0; j < 4; j++) {
                int c = i * 4 + j;
                tdrawbuffer_move_char(&b, (ushort)(j * 3), colorsel_icon,
                                       tv_colorattr((uchar)c), 3);
                if (c == (int)self->color) {
                    /* Put bullet marker at col j*3+1 */
                    screencell_set_char(&b.data[j * 3 + 1], 8);
                    if (c == 0)
                        b.data[j * 3 + 1].attr = tv_colorattr(0x70);
                }
            }
        }
        tview_write_line(&self->view, 0, (short)i, (short)self->view.size.x, 1, b.data);
    }
    tdrawbuffer_destroy(&b);
}

void tcolorselector_handle_event(TColorSelector *self, TEvent *event)
{
    tview_handle_event(&self->view, event);

    if (event->what == evMouseDown) {
        TPoint mouse = tview_make_local(&self->view, event->mouse.where);
        int c = mouse.y * 4 + mouse.x / 3;
        if (c >= 0 && c < 16) {
            self->color = (uchar)c;
            /* Send color changed message */
            int msg = (self->selType == csForeground) ?
                       cmColorForegroundChanged : cmColorBackgroundChanged;
            tv_message(self->view.owner, evBroadcast, (ushort)msg,
                       (void *)(size_t)self->color);
            tview_draw_view(&self->view);
        }
        tview_clear_event(&self->view, event);
    } else if (event->what == evBroadcast && event->message.command == cmColorSet) {
        if (self->selType == csBackground)
            self->color = (uchar)(event->message.infoByte >> 4);
        else
            self->color = (uchar)(event->message.infoByte & 0x0F);
        tview_draw_view(&self->view);
    }
}

static void tcolorselector_draw_impl(TView *self)
{
    tcolorselector_draw((TColorSelector *)self);
}

static void tcolorselector_handle_event_impl(TView *self, TEvent *event)
{
    tcolorselector_handle_event((TColorSelector *)self, event);
}

/* ---- TColorDisplay ---- */

typedef struct TColorDisplay {
    TView view;
    TColorAttr *color;
    const char *text;
} TColorDisplay;

/* Forward declarations */
void tcolordisplay_handle_event(TColorDisplay *self, TEvent *event);

static void tcolordisplay_draw_impl(TView *self);
static void tcolordisplay_handle_event_impl(TView *self, TEvent *event);

static TViewVTable tcolordisplay_vtable;
static Boolean tcolordisplay_vtable_inited = False;

void tcolordisplay_init(TColorDisplay *self, TRect bounds, TStringView aText)
{
    tview_init(&self->view, bounds);
    if (!tcolordisplay_vtable_inited) {
        memcpy(&tcolordisplay_vtable, self->view.base.vtable, sizeof(TViewVTable));
        tcolordisplay_vtable.draw = tcolordisplay_draw_impl;
        tcolordisplay_vtable.handleEvent = tcolordisplay_handle_event_impl;
        tcolordisplay_vtable_inited = True;
    }
    self->view.base.vtable = (const TObjectVTable *)&tcolordisplay_vtable;
    self->view.eventMask |= evBroadcast;
    self->color = NULL;
    self->text = aText.str ? strdup(aText.str) : NULL;
}

void tcolordisplay_destroy(TColorDisplay *self)
{
    free((char *)self->text);
    self->text = NULL;
}

void tcolordisplay_draw(TColorDisplay *self)
{
    uchar c = self->color ? (uchar)self->color->value : 0x70;
    if (c == 0) c = 0x4F; /* errorAttr fallback */
    int len = self->text ? (int)strlen(self->text) : 1;
    if (len == 0) len = 1;

    TDrawBuffer b;
    tdrawbuffer_init(&b);
    for (int i = 0; i <= self->view.size.x / len; i++)
        tdrawbuffer_move_str(&b, (ushort)(i * len),
                              tv_sv(self->text ? self->text : " "),
                              tv_colorattr(c), 0, 0);
    tview_write_line(&self->view, 0, 0, (short)self->view.size.x,
                     (short)self->view.size.y, b.data);
    tdrawbuffer_destroy(&b);
}

static void tcolordisplay_draw_impl(TView *self)
{
    tcolordisplay_draw((TColorDisplay *)self);
}

static void tcolordisplay_handle_event_impl(TView *self, TEvent *event)
{
    tcolordisplay_handle_event((TColorDisplay *)self, event);
}

void tcolordisplay_set_color(TColorDisplay *self, TColorAttr *aColor)
{
    self->color = aColor;
    if (self->view.owner != NULL)
        tv_message((TView *)self->view.owner, evBroadcast, cmColorSet,
                   (void *)(size_t)(aColor->value));
    tview_draw_view(&self->view);
}

void tcolordisplay_handle_event(TColorDisplay *self, TEvent *event)
{
    tview_handle_event(&self->view, event);
    if (event->what == evBroadcast) {
        if (self->color == NULL) return;
        switch (event->message.command) {
        case cmColorBackgroundChanged:
            self->color->value = (self->color->value & 0x0F) |
                                 ((event->message.infoByte << 4) & 0xF0);
            tview_draw_view(&self->view);
            break;
        case cmColorForegroundChanged:
            self->color->value = (self->color->value & 0xF0) |
                                 (event->message.infoByte & 0x0F);
            tview_draw_view(&self->view);
            break;
        default:
            break;
        }
    }
}

/* ---- TColorGroupList ---- */

typedef struct TColorGroupList {
    TListViewer listviewer;
    TColorGroup *groups;
} TColorGroupList;

/* Forward declarations */
void tcolorgrouplist_get_text(TColorGroupList *self, char *dest, short item, short maxChars);
void tcolorgrouplist_focus_item(TColorGroupList *self, short item);

/* Virtual dispatch wrappers for TColorGroupList */
static void tcolorgrouplist_get_text_dispatch(TListViewer *self, char *dest, short item, short maxLen)
{
    tcolorgrouplist_get_text((TColorGroupList *)self, dest, item, maxLen);
}

static void tcolorgrouplist_focus_item_dispatch(TListViewer *self, short item)
{
    tcolorgrouplist_focus_item((TColorGroupList *)self, item);
}

static void tcolorgrouplist_handle_event_dispatch(TListViewer *self, TEvent *event)
{
    /* Only handle the extra broadcast events, not re-invoke the base handler */
    if (event->what == evBroadcast &&
        event->message.command == cmSaveColorIndex) {
        TColorGroupList *cgl = (TColorGroupList *)self;
        TColorGroup *g = cgl->groups;
        short i = self->focused;
        while (i-- > 0 && g != NULL)
            g = g->next;
        if (g != NULL)
            g->index = event->message.infoByte;
    }
}

void tcolorgrouplist_init(TColorGroupList *self, TRect bounds,
                          TScrollBar *aScrollBar, TColorGroup *aGroups)
{
    tlistviewer_init(&self->listviewer, bounds, 1, NULL, aScrollBar);
    self->groups = aGroups;
    /* Override virtual callbacks */
    self->listviewer.getText = tcolorgrouplist_get_text_dispatch;
    self->listviewer.focusItemCb = tcolorgrouplist_focus_item_dispatch;
    self->listviewer.handleEventCb = tcolorgrouplist_handle_event_dispatch;
    int i = 0;
    TColorGroup *g = aGroups;
    while (g != NULL) {
        g = g->next;
        i++;
    }
    tlistviewer_set_range(&self->listviewer, (short)i);
}

void tcolorgrouplist_destroy(TColorGroupList *self)
{
    /* Free all groups and their items */
    TColorGroup *g = self->groups;
    while (g != NULL) {
        TColorGroup *next = g->next;
        tcolorgroup_destroy(g);
        g = next;
    }
    self->groups = NULL;
    tlistviewer_destroy(&self->listviewer);
}

void tcolorgrouplist_get_text(TColorGroupList *self, char *dest,
                              short item, short maxChars)
{
    TColorGroup *g = self->groups;
    while (item-- > 0 && g != NULL)
        g = g->next;
    if (g != NULL && g->name != NULL) {
        strncpy(dest, g->name, (size_t)maxChars);
        dest[maxChars] = '\0';
    } else {
        *dest = '\0';
    }
}

void tcolorgrouplist_focus_item(TColorGroupList *self, short item)
{
    tlistviewer_focus_item(&self->listviewer, item);
    TColorGroup *g = self->groups;
    short i = item;
    while (i-- > 0 && g != NULL)
        g = g->next;
    if (g != NULL)
        tv_message((TView *)self->listviewer.view.owner,
                   evBroadcast, cmNewColorItem, g);
}

void tcolorgrouplist_handle_event(TColorGroupList *self, TEvent *event)
{
    tlistviewer_handle_event(&self->listviewer, event);
    if (event->what == evBroadcast &&
        event->message.command == cmSaveColorIndex) {
        TColorGroup *g = self->groups;
        short i = self->listviewer.focused;
        while (i-- > 0 && g != NULL)
            g = g->next;
        if (g != NULL)
            g->index = event->message.infoByte;
    }
}

/* ---- TColorItemList ---- */

typedef struct TColorItemList {
    TListViewer listviewer;
    TColorItem *items;
} TColorItemList;

/* Forward declarations */
void tcoloritemlist_get_text(TColorItemList *self, char *dest, short item, short maxChars);
void tcoloritemlist_focus_item(TColorItemList *self, short item);

/* Virtual dispatch wrappers for TColorItemList */
static void tcoloritemlist_get_text_dispatch(TListViewer *self, char *dest, short item, short maxLen)
{
    tcoloritemlist_get_text((TColorItemList *)self, dest, item, maxLen);
}

static void tcoloritemlist_focus_item_dispatch(TListViewer *self, short item)
{
    tcoloritemlist_focus_item((TColorItemList *)self, item);
}

static void tcoloritemlist_handle_event_dispatch(TListViewer *self, TEvent *event)
{
    if (event->what == evBroadcast) {
        switch (event->message.command) {
        case cmNewColorItem: {
            TColorItemList *cil = (TColorItemList *)self;
            TColorGroup *g = (TColorGroup *)event->message.infoPtr;
            cil->items = g->items;
            int i = 0;
            TColorItem *cur = cil->items;
            while (cur != NULL) {
                cur = cur->next;
                i++;
            }
            tlistviewer_set_range(&cil->listviewer, (short)i);
            tcoloritemlist_focus_item(cil, g->index);
            tview_draw_view(&cil->listviewer.view);
            break;
        }
        default:
            break;
        }
    }
}

void tcoloritemlist_init(TColorItemList *self, TRect bounds,
                         TScrollBar *aScrollBar, TColorItem *aItems)
{
    tlistviewer_init(&self->listviewer, bounds, 1, NULL, aScrollBar);
    self->listviewer.view.eventMask |= evBroadcast;
    /* Override virtual callbacks */
    self->listviewer.getText = tcoloritemlist_get_text_dispatch;
    self->listviewer.focusItemCb = tcoloritemlist_focus_item_dispatch;
    self->listviewer.handleEventCb = tcoloritemlist_handle_event_dispatch;
    self->items = aItems;
    int i = 0;
    TColorItem *item = aItems;
    while (item != NULL) {
        item = item->next;
        i++;
    }
    tlistviewer_set_range(&self->listviewer, (short)i);
}

void tcoloritemlist_destroy(TColorItemList *self)
{
    tlistviewer_destroy(&self->listviewer);
}

void tcoloritemlist_get_text(TColorItemList *self, char *dest,
                             short item, short maxChars)
{
    TColorItem *cur = self->items;
    while (item-- > 0 && cur != NULL)
        cur = cur->next;
    if (cur != NULL && cur->name != NULL) {
        strncpy(dest, cur->name, (size_t)maxChars);
        dest[maxChars] = '\0';
    } else {
        *dest = '\0';
    }
}

void tcoloritemlist_focus_item(TColorItemList *self, short item)
{
    tlistviewer_focus_item(&self->listviewer, item);
    tv_message((TView *)self->listviewer.view.owner,
               evBroadcast, cmSaveColorIndex, (void *)(size_t)item);

    TColorItem *cur = self->items;
    short i = item;
    while (i-- > 0 && cur != NULL)
        cur = cur->next;
    if (cur != NULL)
        tv_message((TView *)self->listviewer.view.owner,
                   evBroadcast, cmNewColorIndex, (void *)(size_t)(cur->index));
}

void tcoloritemlist_handle_event(TColorItemList *self, TEvent *event)
{
    tlistviewer_handle_event(&self->listviewer, event);
    if (event->what == evBroadcast) {
        switch (event->message.command) {
        case cmNewColorItem: {
            TColorGroup *g = (TColorGroup *)event->message.infoPtr;
            self->items = g->items;
            int i = 0;
            TColorItem *cur = self->items;
            while (cur != NULL) {
                cur = cur->next;
                i++;
            }
            tlistviewer_set_range(&self->listviewer, (short)i);
            tcoloritemlist_focus_item(self, g->index);
            tview_draw_view(&self->listviewer.view);
            break;
        }
        default:
            break;
        }
    }
}

/* ---- TColorDialog ---- */

typedef struct TColorDialog {
    TDialog dialog;
    TColorGroup *groups;
    TColorGroupList *groupList;
    TColorItemList *itemList;
    TColorSelector *forSel;
    TColorSelector *bakSel;
    TColorDisplay *display;
} TColorDialog;

/* Text constants */
static const char *groupText = "~G~roup";
static const char *itemText = "~I~tem";
static const char *forText = "~F~oreground";
static const char *bakText = "~B~ackground";
static const char *textText = "Text ";

void tcolordialog_init(TColorDialog *self, TColorGroup *aGroups)
{
    tdialog_init(&self->dialog, tv_rect(0, 0, 61, 18), "Colors");
    self->dialog.window.group.view.options |= ofCenterX | ofCenterY;
    self->groups = aGroups;

    /* Group list scrollbar */
    TScrollBar *sb1 = (TScrollBar *)calloc(1, sizeof(TScrollBar));
    tscrollbar_init(sb1, tv_rect(18, 3, 19, 14));
    tgroup_insert(&self->dialog.window.group, (TView *)sb1);

    /* Group list */
    self->groupList = (TColorGroupList *)calloc(1, sizeof(TColorGroupList));
    tcolorgrouplist_init(self->groupList, tv_rect(3, 3, 18, 14), sb1, aGroups);
    tgroup_insert(&self->dialog.window.group, (TView *)self->groupList);

    /* Group label */
    TLabel *lbl1 = (TLabel *)calloc(1, sizeof(TLabel));
    tlabel_init(lbl1, tv_rect(2, 2, 8, 3), groupText, (TView *)self->groupList);
    tgroup_insert(&self->dialog.window.group, (TView *)lbl1);

    /* Item list scrollbar */
    TScrollBar *sb2 = (TScrollBar *)calloc(1, sizeof(TScrollBar));
    tscrollbar_init(sb2, tv_rect(41, 3, 42, 14));
    tgroup_insert(&self->dialog.window.group, (TView *)sb2);

    /* Item list */
    TColorItem *firstItems = aGroups ? aGroups->items : NULL;
    self->itemList = (TColorItemList *)calloc(1, sizeof(TColorItemList));
    tcoloritemlist_init(self->itemList, tv_rect(21, 3, 41, 14), sb2, firstItems);
    tgroup_insert(&self->dialog.window.group, (TView *)self->itemList);

    /* Item label */
    TLabel *lbl2 = (TLabel *)calloc(1, sizeof(TLabel));
    tlabel_init(lbl2, tv_rect(20, 2, 25, 3), itemText, (TView *)self->itemList);
    tgroup_insert(&self->dialog.window.group, (TView *)lbl2);

    /* Foreground color selector */
    self->forSel = (TColorSelector *)calloc(1, sizeof(TColorSelector));
    tcolorselector_init(self->forSel, tv_rect(45, 3, 57, 7), csForeground);
    tgroup_insert(&self->dialog.window.group, (TView *)self->forSel);

    TLabel *forLabel = (TLabel *)calloc(1, sizeof(TLabel));
    tlabel_init(forLabel, tv_rect(45, 2, 57, 3), forText, (TView *)self->forSel);
    tgroup_insert(&self->dialog.window.group, (TView *)forLabel);

    /* Background color selector */
    self->bakSel = (TColorSelector *)calloc(1, sizeof(TColorSelector));
    tcolorselector_init(self->bakSel, tv_rect(45, 9, 57, 11), csBackground);
    tgroup_insert(&self->dialog.window.group, (TView *)self->bakSel);

    TLabel *bakLabel = (TLabel *)calloc(1, sizeof(TLabel));
    tlabel_init(bakLabel, tv_rect(45, 8, 57, 9), bakText, (TView *)self->bakSel);
    tgroup_insert(&self->dialog.window.group, (TView *)bakLabel);

    /* Color display */
    self->display = (TColorDisplay *)calloc(1, sizeof(TColorDisplay));
    tcolordisplay_init(self->display, tv_rect(44, 12, 58, 14), tv_sv(textText));
    tgroup_insert(&self->dialog.window.group, (TView *)self->display);

    /* OK and Cancel buttons */
    TButton *ok = (TButton *)calloc(1, sizeof(TButton));
    tbutton_init(ok, tv_rect(36, 15, 46, 17), "O~K~", cmOK, bfDefault);
    tgroup_insert(&self->dialog.window.group, (TView *)ok);

    TButton *cancel = (TButton *)calloc(1, sizeof(TButton));
    tbutton_init(cancel, tv_rect(48, 15, 58, 17), "Cancel", cmCancel, bfNormal);
    tgroup_insert(&self->dialog.window.group, (TView *)cancel);

    tgroup_select_next(&self->dialog.window.group, False);
}

void tcolordialog_destroy(TColorDialog *self)
{
    /* Children are owned by the group */
    self->groupList = NULL;
    self->itemList = NULL;
    self->forSel = NULL;
    self->bakSel = NULL;
    self->display = NULL;
    /* groups are destroyed by groupList */
    self->groups = NULL;
    tdialog_destroy(&self->dialog);
}

/* Public API for tvdemo to create a color dialog */
TDialog *tv_create_color_dialog(TColorGroup *groups)
{
    TColorDialog *cd = (TColorDialog *)calloc(1, sizeof(TColorDialog));
    if (cd) {
        tcolordialog_init(cd, groups);
    }
    return (TDialog *)cd;
}
