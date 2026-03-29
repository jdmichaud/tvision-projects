/*------------------------------------------------------------*/
/* filename -       teditwnd.c                                */
/*                                                            */
/* function(s)                                                */
/*            TEditWindow member functions                    */
/*------------------------------------------------------------*/

#include <tvision/editors.h>
#include <tvision/views.h>
#include <tvision/dialogs.h>
#include <stdlib.h>
#include <string.h>

/* TIndicator (defined in tindictr.c) */
typedef struct TIndicator {
    TView view;
    TPoint location;
    Boolean modified;
} TIndicator;
extern void tindicator_init(TIndicator *self, TRect bounds);

/* TFileEditor (defined in tfiledtr.c) */
typedef struct TFileEditor {
    TEditor editor;
    char fileName[260];
} TFileEditor;
extern void tfiledtr_init(TFileEditor *self, TRect bounds, void *hScrollBar,
                           void *vScrollBar, void *indicator, TStringView aFileName);
extern void tfiledtr_destroy(TFileEditor *self);

/* TEditWindow - a window containing a TFileEditor */
typedef struct TEditWindow {
    TWindow window;
    TEditor *editor; /* Points to the TEditor inside TFileEditor */
} TEditWindow;

/* Minimum edit window size */
static const TPoint minEditWinSize = { 24, 6 };

/* Text constants */
static const char *clipboardTitle = "Clipboard";
static const char *untitledText = "Untitled";

/* Forward: from teditor1.c */
extern Boolean teditor_is_clipboard(TEditor *self);

/* Vtable forward declarations */
static void teditwnd_handle_event_impl(TView *self, TEvent *event);
static void teditwnd_size_limits_impl(TView *self, TPoint *minP, TPoint *maxP);

/* TEditWindow vtable (extends TGroupVTable) */
static TGroupVTable teditwnd_vtable;
static Boolean teditwnd_vtable_inited = False;

void teditwnd_init(TEditWindow *self, TRect bounds, const char *fileName, int aNumber)
{
    twindow_init(&self->window, bounds, NULL, (short)aNumber);
    self->window.group.view.options |= ofTileable;

    /* Install TEditWindow vtable - copy from TWindow's vtable, then override */
    if (!teditwnd_vtable_inited) {
        memcpy(&teditwnd_vtable, self->window.group.view.base.vtable, sizeof(TGroupVTable));
        teditwnd_vtable.base.handleEvent = teditwnd_handle_event_impl;
        teditwnd_vtable.base.sizeLimits = teditwnd_size_limits_impl;
        teditwnd_vtable_inited = True;
    }
    self->window.group.view.base.vtable = (const TObjectVTable *)&teditwnd_vtable;

    TPoint sz = self->window.group.view.size;

    /* Create hidden horizontal scrollbar at bottom */
    TScrollBar *hScrollBar = (TScrollBar *)calloc(1, sizeof(TScrollBar));
    tscrollbar_init(hScrollBar, tv_rect(18, sz.y - 1, sz.x - 2, sz.y));
    tview_hide(&hScrollBar->view);
    tgroup_insert(&self->window.group, (TView *)hScrollBar);

    /* Create hidden vertical scrollbar at right */
    TScrollBar *vScrollBar = (TScrollBar *)calloc(1, sizeof(TScrollBar));
    tscrollbar_init(vScrollBar, tv_rect(sz.x - 1, 1, sz.x, sz.y - 1));
    tview_hide(&vScrollBar->view);
    tgroup_insert(&self->window.group, (TView *)vScrollBar);

    /* Create hidden indicator at bottom-left */
    TIndicator *indicator = (TIndicator *)calloc(1, sizeof(TIndicator));
    tindicator_init(indicator, tv_rect(2, sz.y - 1, 16, sz.y));
    tview_hide(&indicator->view);
    tgroup_insert(&self->window.group, (TView *)indicator);

    /* Create the file editor */
    TRect r = tview_get_extent(&self->window.group.view);
    r.a.x += 1;
    r.a.y += 1;
    r.b.x -= 1;
    r.b.y -= 1;

    TStringView sv;
    if (fileName != NULL) {
        sv.str = fileName;
        sv.len = strlen(fileName);
    } else {
        sv.str = NULL;
        sv.len = 0;
    }

    TFileEditor *fe = (TFileEditor *)calloc(1, sizeof(TFileEditor));
    tfiledtr_init(fe, r, hScrollBar, vScrollBar, indicator, sv);
    tgroup_insert(&self->window.group, (TView *)fe);

    self->editor = &fe->editor;
}

void teditwnd_destroy(TEditWindow *self)
{
    /* editor is part of the group's subviews, will be destroyed by tgroup_destroy */
    self->editor = NULL;
    twindow_destroy(&self->window);
}

const char *teditwnd_get_title(TEditWindow *self, short maxLen)
{
    (void)maxLen;
    if (self->editor && teditor_is_clipboard(self->editor))
        return clipboardTitle;
    /* If it's a TFileEditor, check for filename */
    TFileEditor *fe = (TFileEditor *)self->editor;
    if (fe && fe->fileName[0] != '\0')
        return fe->fileName;
    return untitledText;
}

void teditwnd_close(TEditWindow *self)
{
    if (self->editor && teditor_is_clipboard(self->editor)) {
        /* Hide instead of closing clipboard */
        tview_hide(&self->window.group.view);
    } else {
        twindow_close(&self->window);
    }
}

void teditwnd_handle_event(TEditWindow *self, TEvent *event)
{
    twindow_handle_event(&self->window, event);
    if (event->what == evBroadcast && event->message.command == 60) {
        /* cmUpdateTitle - redraw frame */
        if (self->window.frame != NULL)
            tview_draw_view(&self->window.frame->view);
        event->what = evNothing;
    }
}

void teditwnd_size_limits(TEditWindow *self, TPoint *minP, TPoint *maxP)
{
    twindow_size_limits(&self->window, minP, maxP);
    *minP = minEditWinSize;
}

/* Vtable impl wrappers */
static void teditwnd_handle_event_impl(TView *self, TEvent *event)
{
    teditwnd_handle_event((TEditWindow *)self, event);
}

static void teditwnd_size_limits_impl(TView *self, TPoint *minP, TPoint *maxP)
{
    teditwnd_size_limits((TEditWindow *)self, minP, maxP);
}
