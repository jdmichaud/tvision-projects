/*---------------------------------------------------------*/
/*   Mousedlg.c : TClickTester, TMouseDialog (C99)        */
/*---------------------------------------------------------*/

#include <string.h>
#include <stdlib.h>
#include <stdio.h>

#include "mousedlg.h"

/*
 * TClickTester vtable overrides
 */
static void tclicktester_draw_impl(TView *self)
{
    tclicktester_draw((TClickTester *)self);
}

static void tclicktester_handle_event_impl(TView *self, TEvent *event)
{
    tclicktester_handle_event((TClickTester *)self, event);
}

static TViewVTable tclicktester_vtable;

static void tclicktester_set_vtable(TClickTester *self)
{
    if (tclicktester_vtable.base.destroy == NULL) {
        memcpy(&tclicktester_vtable, self->base.view.base.vtable, sizeof(TViewVTable));
        tclicktester_vtable.draw = tclicktester_draw_impl;
        tclicktester_vtable.handleEvent = tclicktester_handle_event_impl;
    }
    self->base.view.base.vtable = (const TObjectVTable *)&tclicktester_vtable;
}

/*
 * TClickTester functions
 */

TClickTester *tclicktester_init(TClickTester *self, TRect *r, const char *aText)
{
    if (!self) return NULL;
    tstatictext_init(&self->base, *r, aText);
    tclicktester_set_vtable(self);
    self->clicked = 0;
    return self;
}

void tclicktester_handle_event(TClickTester *self, TEvent *event)
{
    tstatictext_draw(&self->base); /* base handleEvent for static text is a no-op */

    if (event->what == evMouseDown) {
        if (event->mouse.eventFlags & meDoubleClick) {
            self->clicked = (char)(self->clicked ? 0 : 1);
            tview_draw_view(&self->base.view);
        }
        event->what = evNothing;
    }
}

void tclicktester_draw(TClickTester *self)
{
    TDrawBuffer buf;
    TColorAttr c;

    if (self->clicked)
        c = tview_map_color(&self->base.view, 2);
    else
        c = tview_map_color(&self->base.view, 1);

    tdrawbuffer_init(&buf);
    tdrawbuffer_move_char(&buf, 0, ' ', c, (ushort)self->base.view.size.x);
    if (self->base.text)
        tdrawbuffer_move_str(&buf, 0, tv_sv(self->base.text), c, 0, 0);
    tview_write_line(&self->base.view, 0, 0, (short)self->base.view.size.x, 1, buf.data);
    tdrawbuffer_destroy(&buf);
}

/*
 * TMouseDialog vtable overrides
 */
static void tmousedialog_handle_event_impl(TView *self, TEvent *event)
{
    tmousedialog_handle_event((TMouseDialog *)self, event);
}

static TGroupVTable tmousedialog_vtable;

static void tmousedialog_set_vtable(TMouseDialog *self)
{
    if (tmousedialog_vtable.base.base.destroy == NULL) {
        memcpy(&tmousedialog_vtable, self->base.window.group.view.base.vtable,
               sizeof(TGroupVTable));
        tmousedialog_vtable.base.handleEvent = tmousedialog_handle_event_impl;
    }
    self->base.window.group.view.base.vtable =
        (const TObjectVTable *)&tmousedialog_vtable;
}

/*
 * TMouseDialog functions
 */

TMouseDialog *tmousedialog_init(TMouseDialog *self)
{
    TRect wr, r;

    if (!self) return NULL;

    wr = tv_rect(0, 0, 34, 12);
    tdialog_init(&self->base, wr, "Mouse options");
    tmousedialog_set_vtable(self);
    self->base.window.group.view.options |= (ofCenterX | ofCenterY);

    r = tv_rect(3, 4, 30, 5);
    self->mouseScrollBar = (TScrollBar *)calloc(1, sizeof(TScrollBar));
    tscrollbar_init(self->mouseScrollBar, r);
    tscrollbar_set_params(self->mouseScrollBar, 8, 1, 20, 20, 1);
    self->mouseScrollBar->view.options |= ofSelectable;
    tgroup_insert(&self->base.window.group, (TView *)self->mouseScrollBar);

    r = tv_rect(2, 2, 21, 3);
    {
        TLabel *lbl = (TLabel *)calloc(1, sizeof(TLabel));
        tlabel_init(lbl, r, "~M~ouse double click", (TView *)self->mouseScrollBar);
        tgroup_insert(&self->base.window.group, (TView *)lbl);
    }

    r = tv_rect(3, 3, 30, 4);
    tgroup_insert(&self->base.window.group,
        (TView *)tclicktester_init(
            (TClickTester *)calloc(1, sizeof(TClickTester)),
            &r, "Fast       Medium      Slow"));

    r = tv_rect(3, 6, 30, 7);
    {
        TCheckBoxes *cb = (TCheckBoxes *)calloc(1, sizeof(TCheckBoxes));
        tcheckboxes_init(cb, r,
            tsitem_create("~R~everse mouse buttons", NULL));
        tgroup_insert(&self->base.window.group, (TView *)cb);
    }
    self->oldDelay = 8;

    r = tv_rect(9, 9, 19, 11);
    {
        TButton *b = (TButton *)calloc(1, sizeof(TButton));
        tbutton_init(b, r, "O~K~", cmOK, bfDefault);
        tgroup_insert(&self->base.window.group, (TView *)b);
    }

    r = tv_rect(21, 9, 31, 11);
    {
        TButton *b = (TButton *)calloc(1, sizeof(TButton));
        tbutton_init(b, r, "Cancel", cmCancel, bfNormal);
        tgroup_insert(&self->base.window.group, (TView *)b);
    }

    tgroup_select_next(&self->base.window.group, False);

    return self;
}

void tmousedialog_handle_event(TMouseDialog *self, TEvent *event)
{
    tdialog_handle_event(&self->base, event);
    switch (event->what) {
    case evCommand:
        if (event->message.command == cmCancel) {
            /* Restore old delay - no-op in C version since
               we don't have access to TEventQueue::doubleDelay */
        }
        break;
    case evBroadcast:
        if (event->message.command == cmScrollBarChanged) {
            /* Would set TEventQueue::doubleDelay here */
            event->what = evNothing;
        }
        break;
    }
}
