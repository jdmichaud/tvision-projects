/*------------------------------------------------------------*/
/* filename -       tscrolle.c                                */
/*                                                            */
/* function(s)                                                */
/*                  TScroller member functions                 */
/*------------------------------------------------------------*/

#include <tvision/tv.h>
#include <stdlib.h>
#include <string.h>

/* cpScroller: maps scroller indices to window-level palette indices.
 * Matches C++ cpScroller = "\x06\x07" */
static const uchar cpScroller[] = { 0x06, 0x07 };

/* TScroller vtable */
static void tscroller_draw_dispatch(TView *self) {
    /* Default draw does nothing — subclasses override */
    (void)self;
}
static void tscroller_handle_event_dispatch(TView *self, TEvent *event) {
    tscroller_handle_event((TScroller *)self, event);
}
static void tscroller_set_state_dispatch(TView *self, ushort s, Boolean e) {
    tscroller_set_state((TScroller *)self, s, e);
}
static void tscroller_change_bounds_dispatch(TView *self, TRect b) {
    tscroller_change_bounds((TScroller *)self, b);
}

static TViewVTable tscroller_vtable;
static Boolean tscroller_vtable_ready = False;

static void tscroller_ensure_vtable(void)
{
    if (!tscroller_vtable_ready) {
        TView tmp;
        tview_init(&tmp, tv_rect(0, 0, 1, 1));
        memcpy(&tscroller_vtable, tmp.base.vtable, sizeof(TViewVTable));
        tscroller_vtable.draw = tscroller_draw_dispatch;
        tscroller_vtable.handleEvent = tscroller_handle_event_dispatch;
        tscroller_vtable.setState = tscroller_set_state_dispatch;
        tscroller_vtable.changeBounds = tscroller_change_bounds_dispatch;
        tscroller_vtable_ready = True;
    }
}

void tscroller_init(TScroller *self, TRect bounds,
                    TScrollBar *aHScrollBar, TScrollBar *aVScrollBar)
{
    tview_init(&self->view, bounds);
    tscroller_ensure_vtable();
    self->view.base.vtable = (const TObjectVTable *)&tscroller_vtable;
    self->view.palette = cpScroller;
    self->view.paletteLen = sizeof(cpScroller);
    self->drawLock = 0;
    self->drawFlag = False;
    self->hScrollBar = aHScrollBar;
    self->vScrollBar = aVScrollBar;
    self->delta.x = 0;
    self->delta.y = 0;
    self->limit.x = 0;
    self->limit.y = 0;
    self->view.options |= ofSelectable;
    self->view.eventMask |= evBroadcast | evMouseWheel;
}

void tscroller_destroy(TScroller *self)
{
    (void)self;
}

void tscroller_shut_down(TScroller *self)
{
    self->hScrollBar = NULL;
    self->vScrollBar = NULL;
}

void tscroller_change_bounds(TScroller *self, TRect bounds)
{
    tview_set_bounds(&self->view, bounds);
    self->drawLock++;
    tscroller_set_limit(self, self->limit.x, self->limit.y);
    self->drawLock--;
    self->drawFlag = False;
    tview_draw_view(&self->view);
}

void tscroller_check_draw(TScroller *self)
{
    if (self->drawLock == 0 && self->drawFlag != False) {
        self->drawFlag = False;
        tview_draw_view(&self->view);
    }
}

void tscroller_scroll_draw(TScroller *self)
{
    TPoint d;

    if (self->hScrollBar != NULL)
        d.x = self->hScrollBar->value;
    else
        d.x = 0;

    if (self->vScrollBar != NULL)
        d.y = self->vScrollBar->value;
    else
        d.y = 0;

    if (d.x != self->delta.x || d.y != self->delta.y) {
        tview_set_cursor(&self->view,
                         self->view.cursor.x + self->delta.x - d.x,
                         self->view.cursor.y + self->delta.y - d.y);
        self->delta = d;
        if (self->drawLock != 0)
            self->drawFlag = True;
        else
            tview_draw_view(&self->view);
    }
}

void tscroller_scroll_to(TScroller *self, int x, int y)
{
    self->drawLock++;
    if (self->hScrollBar != NULL)
        tscrollbar_set_value(self->hScrollBar, x);
    if (self->vScrollBar != NULL)
        tscrollbar_set_value(self->vScrollBar, y);
    self->drawLock--;
    tscroller_check_draw(self);
}

void tscroller_set_limit(TScroller *self, int x, int y)
{
    self->limit.x = x;
    self->limit.y = y;
    self->drawLock++;
    if (self->hScrollBar != NULL)
        tscrollbar_set_params(self->hScrollBar,
                              self->hScrollBar->value,
                              0,
                              x - self->view.size.x,
                              self->view.size.x - 1,
                              self->hScrollBar->arStep);
    if (self->vScrollBar != NULL)
        tscrollbar_set_params(self->vScrollBar,
                              self->vScrollBar->value,
                              0,
                              y - self->view.size.y,
                              self->view.size.y - 1,
                              self->vScrollBar->arStep);
    self->drawLock--;
    tscroller_check_draw(self);
}

static void tscroller_show_sbar(TScroller *self, TScrollBar *sBar)
{
    if (sBar != NULL) {
        Boolean active = (Boolean)((self->view.state & (sfActive | sfSelected)) != 0);
        if (active)
            tview_show(&sBar->view);
        else
            tview_hide(&sBar->view);
    }
}

void tscroller_set_state(TScroller *self, ushort aState, Boolean enable)
{
    tview_set_state(&self->view, aState, enable);
    if ((aState & (sfActive | sfSelected)) != 0) {
        tscroller_show_sbar(self, self->hScrollBar);
        tscroller_show_sbar(self, self->vScrollBar);
    }
}

void tscroller_handle_event(TScroller *self, TEvent *event)
{
    tview_handle_event(&self->view, event);

    if (event->what == evBroadcast &&
        event->message.command == cmScrollBarChanged &&
        (event->message.infoPtr == self->hScrollBar ||
         event->message.infoPtr == self->vScrollBar))
    {
        tscroller_scroll_draw(self);
    }

    /* Handle mouse wheel: only if the mouse is within this scroller's bounds.
     * This ensures the correct panel scrolls when multiple scrollers exist
     * in the same window. We handle the scroll directly here instead of
     * forwarding to the scrollbar, since the scrollbar's wheel handler
     * is disabled to prevent the wrong scrollbar from intercepting events. */
    if (event->what == evMouseWheel &&
        tview_mouse_in_view(&self->view, event->mouse.where))
    {
        TScrollBar *sb = NULL;
        int step = 0;

        if (event->mouse.wheel == mwUp || event->mouse.wheel == mwDown)
            sb = self->vScrollBar;
        else if (event->mouse.wheel == mwLeft || event->mouse.wheel == mwRight)
            sb = self->hScrollBar;

        if (sb != NULL) {
            switch (event->mouse.wheel) {
            case mwUp:    step = -sb->arStep; break;
            case mwDown:  step = sb->arStep; break;
            case mwLeft:  step = -sb->arStep; break;
            case mwRight: step = sb->arStep; break;
            }
            if (step) {
                tscrollbar_set_value(sb, sb->value + 3 * step);
                tview_clear_event(&self->view, event);
            }
        }
    }
}
