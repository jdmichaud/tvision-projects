/*------------------------------------------------------------*/
/* filename -       twindow2.c                                */
/*                                                            */
/* function(s)                                                */
/*                  Full TWindow member functions              */
/*------------------------------------------------------------*/

#include <tvision/tv.h>
#include <stdlib.h>
#include <string.h>
#include <limits.h>

/* tv_minWinSize is defined in tvtext1.c */

/* Type registration names are defined in tobjstrm.c */

/* Window palettes: map window-level indices to application-level indices.
 * Matches C++ cpBlueWindow, cpCyanWindow, cpGrayWindow */
static const uchar cpBlueWindow[]  = { 0x08, 0x09, 0x0A, 0x0B, 0x0C, 0x0D, 0x0E, 0x0F };
static const uchar cpCyanWindow[]  = { 0x10, 0x11, 0x12, 0x13, 0x14, 0x15, 0x16, 0x17 };
static const uchar cpGrayWindow[]  = { 0x18, 0x19, 0x1A, 0x1B, 0x1C, 0x1D, 0x1E, 0x1F };

static const uchar *windowPalettes[] = { cpBlueWindow, cpCyanWindow, cpGrayWindow };

void twindow_init(TWindow *self, TRect bounds, const char *title, short number)
{
    tgroup_init(&self->group, bounds);
    twindow_set_vtable(self);
    self->flags = wfMove | wfGrow | wfClose | wfZoom;
    self->zoomRect = tview_get_bounds(&self->group.view);
    self->number = number;
    self->palette = wpBlueWindow;
    self->group.view.palette = windowPalettes[self->palette];
    self->group.view.paletteLen = 8;
    self->title = tv_new_str(title);

    self->group.view.state |= sfShadow;
    self->group.view.options |= ofSelectable | ofTopSelect;
    self->group.view.growMode = gfGrowAll | gfGrowRel;

    self->frame = twindow_init_frame(tview_get_extent(&self->group.view));
    if (self->frame != NULL)
        tgroup_insert(&self->group, (TView *)self->frame);
}

void twindow_set_palette(TWindow *self, ushort pal)
{
    if (pal <= wpGrayWindow) {
        self->palette = pal;
        self->group.view.palette = windowPalettes[pal];
        self->group.view.paletteLen = 8;
    }
}

void twindow_destroy(TWindow *self)
{
    if (self->title != NULL) {
        free((void *)self->title);
        self->title = NULL;
    }
    tgroup_destroy(&self->group);
}

void twindow_shut_down(TWindow *self)
{
    self->frame = NULL;
    tgroup_destroy(&self->group);
}

void twindow_close(TWindow *self)
{
    const TViewVTable *vt = (const TViewVTable *)self->group.view.base.vtable;
    if (vt && vt->valid && vt->valid(&self->group.view, cmClose)) {
        self->frame = NULL;
        /* Destroy self - remove from owner and free */
        if (self->group.view.owner != NULL) {
            TGroup *owner = (TGroup *)self->group.view.owner;
            tgroup_remove(owner, (TView *)self);
        }
        twindow_destroy(self);
        free(self);
    }
}

const char *twindow_get_title(TWindow *self, short maxLen)
{
    (void)maxLen;
    return self->title;
}

TFrame *twindow_init_frame(TRect r)
{
    TFrame *f = (TFrame *)malloc(sizeof(TFrame));
    if (f != NULL)
        tframe_init(f, r);
    return f;
}

void twindow_handle_event(TWindow *self, TEvent *event)
{
    tgroup_handle_event(&self->group, event);

    if (event->what == evCommand) {
        switch (event->message.command) {
        case cmResize:
            if ((self->flags & (wfMove | wfGrow)) != 0) {
                /* dragView would be called here in the full implementation */
                event->what = evNothing;
                event->message.infoPtr = self;
            }
            break;
        case cmClose:
            if ((self->flags & wfClose) != 0 &&
                (event->message.infoPtr == NULL || event->message.infoPtr == self))
            {
                event->what = evNothing;
                event->message.infoPtr = self;
                if ((self->group.view.state & sfModal) == 0) {
                    twindow_close(self);
                } else {
                    TEvent e;
                    e.what = evCommand;
                    e.message.command = cmCancel;
                    e.message.infoPtr = NULL;
                    tgroup_put_event(&self->group, &e);
                }
            }
            break;
        case cmZoom:
            if ((self->flags & wfZoom) != 0 &&
                (event->message.infoPtr == NULL || event->message.infoPtr == self))
            {
                twindow_zoom(self);
                event->what = evNothing;
                event->message.infoPtr = self;
            }
            break;
        }
    } else if (event->what == evKeyDown) {
        switch (event->keyDown.keyCode) {
        case kbTab:
            tgroup_focus_next(&self->group, False);
            event->what = evNothing;
            event->message.infoPtr = self;
            break;
        case kbShiftTab:
            tgroup_focus_next(&self->group, True);
            event->what = evNothing;
            event->message.infoPtr = self;
            break;
        }
    } else if (event->what == evBroadcast &&
               event->message.command == cmSelectWindowNum &&
               event->message.infoInt == self->number &&
               (self->group.view.options & ofSelectable) != 0)
    {
        tview_select(&self->group.view);
        event->what = evNothing;
        event->message.infoPtr = self;
    }
}

void twindow_set_state(TWindow *self, ushort aState, Boolean enable)
{
    tgroup_set_state(&self->group, aState, enable);
    if ((aState & sfSelected) != 0) {
        tgroup_set_state(&self->group, sfActive, enable);
        if (self->frame != NULL) {
            const TViewVTable *fvt = (const TViewVTable *)self->frame->view.base.vtable;
            if (fvt && fvt->setState)
                fvt->setState((TView *)self->frame, sfActive, enable);
        }
        /* Enable/disable window commands */
        if (enable) {
            tview_enable_command(cmNext);
            tview_enable_command(cmPrev);
            if ((self->flags & (wfGrow | wfMove)) != 0)
                tview_enable_command(cmResize);
            if ((self->flags & wfClose) != 0)
                tview_enable_command(cmClose);
            if ((self->flags & wfZoom) != 0)
                tview_enable_command(cmZoom);
        } else {
            tview_disable_command(cmNext);
            tview_disable_command(cmPrev);
            if ((self->flags & (wfGrow | wfMove)) != 0)
                tview_disable_command(cmResize);
            if ((self->flags & wfClose) != 0)
                tview_disable_command(cmClose);
            if ((self->flags & wfZoom) != 0)
                tview_disable_command(cmZoom);
        }
    }
}

void twindow_size_limits(TWindow *self, TPoint *minP, TPoint *maxP)
{
    tview_size_limits(&self->group.view, minP, maxP);
    *minP = tv_minWinSize;
}

void twindow_zoom(TWindow *self)
{
    TPoint minSize, maxSize;
    twindow_size_limits(self, &minSize, &maxSize);
    if (self->group.view.size.x != maxSize.x ||
        self->group.view.size.y != maxSize.y)
    {
        self->zoomRect = tview_get_bounds(&self->group.view);
        TRect r = tv_rect(0, 0, maxSize.x, maxSize.y);
        tview_locate(&self->group.view, &r);
    } else {
        tview_locate(&self->group.view, &self->zoomRect);
    }
}

/* tv_new_str is defined in newstr.c */
