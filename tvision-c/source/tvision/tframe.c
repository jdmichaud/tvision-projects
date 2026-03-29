/*------------------------------------------------------------*/
/* filename -       tframe.c                                  */
/*                                                            */
/* function(s)                                                */
/*                  TFrame member functions                    */
/*------------------------------------------------------------*/

#include <tvision/tv.h>
#include <tvision/internal/debuglog.h>
#include <stdlib.h>
#include <string.h>

/* Static data for TFrame is defined in tvtext1.c:
 * tframe_initFrame, tframe_frameChars, tframe_closeIcon,
 * tframe_zoomIcon, tframe_unZoomIcon, tframe_dragIcon, tframe_dragLeftIcon
 */

/* cpFrame: maps frame indices to window-level palette indices.
 * Matches C++ cpFrame = "\x01\x01\x02\x02\x03" */
static const uchar cpFrame[] = { 0x01, 0x01, 0x02, 0x02, 0x03 };

/* Defined in views.c */
extern void tframe_set_vtable(TFrame *self);

void tframe_init(TFrame *self, TRect bounds)
{
    tview_init(&self->view, bounds);
    tframe_set_vtable(self);
    self->view.palette = cpFrame;
    self->view.paletteLen = sizeof(cpFrame);
    self->view.growMode = gfGrowHiX | gfGrowHiY;
    self->view.eventMask |= evBroadcast | evMouseUp;
}

void tframe_destroy(TFrame *self)
{
    (void)self;
}

void tframe_draw(TFrame *self)
{
    TDrawBuffer b;
    TAttrPair cFrame, cTitle;
    short f, i, l, width;

    tdrawbuffer_init(&b);

    /* C++ uses getColor(0xHHLL) => lo=mapColor(LL), hi=mapColor(HH) */
    if ((self->view.state & sfDragging) != 0) {
        /* C++ cFrame=0x0505, cTitle=0x0005 */
        cFrame.lo = tview_map_color(&self->view, 5);
        cFrame.hi = tview_map_color(&self->view, 5);
        cTitle.lo = tview_map_color(&self->view, 5);
        cTitle.hi = tv_colorattr(0);
        f = 0;
    } else if ((self->view.state & sfActive) == 0) {
        /* C++ cFrame=0x0101, cTitle=0x0002 */
        cFrame.lo = tview_map_color(&self->view, 1);
        cFrame.hi = tview_map_color(&self->view, 1);
        cTitle.lo = tview_map_color(&self->view, 2);
        cTitle.hi = tv_colorattr(0);
        f = 0;
    } else {
        /* C++ cFrame=0x0503, cTitle=0x0004 */
        cFrame.lo = tview_map_color(&self->view, 3);
        cFrame.hi = tview_map_color(&self->view, 5);
        cTitle.lo = tview_map_color(&self->view, 4);
        cTitle.hi = tv_colorattr(0);
        f = 9;
    }

    width = self->view.size.x;
    l = width - 10;

    TWindow *win = (TWindow *)self->view.owner;

    if ((win->flags & (wfClose | wfZoom)) != 0)
        l -= 6;

    tframe_frame_line(self, b.data, 0, f, cFrame.lo);

    if (win->number != wnNoNumber && win->number < 10) {
        l -= 4;
        if ((win->flags & wfZoom) != 0)
            i = 7;
        else
            i = 3;
        if ((int)(width - i) >= 0 && (int)(width - i) < b.capacity)
            screencell_set_char(&b.data[width - i], (char)(win->number + '0'));
    }

    if (self->view.owner != NULL) {
        const char *title = twindow_get_title(win, l);
        if (title != NULL) {
            int tlen = tv_strwidth(tv_sv(title));
            l = tlen < (width - 10) ? tlen : (width - 10);
            if (l < 0) l = 0;
            i = (width - l) >> 1;
            if (i - 1 >= 0 && i - 1 < b.capacity)
                screencell_set_char(&b.data[i - 1], ' ');
            tdrawbuffer_move_str(&b, (ushort)i, tv_sv(title), cTitle.lo,
                                 (ushort)l, 0);
            if (i + l >= 0 && i + l < b.capacity)
                screencell_set_char(&b.data[i + l], ' ');
        }
    }

    if ((self->view.state & sfActive) != 0) {
        if ((win->flags & wfClose) != 0)
            tdrawbuffer_move_cstr(&b, 2, tv_sv(tframe_closeIcon), cFrame, 0xFFFF, 0);
        if ((win->flags & wfZoom) != 0) {
            TPoint minSize, maxSize;
            twindow_size_limits(win, &minSize, &maxSize);
            if (win->group.view.size.x == maxSize.x &&
                win->group.view.size.y == maxSize.y)
                tdrawbuffer_move_cstr(&b, (ushort)(width - 5),
                                     tv_sv(tframe_unZoomIcon), cFrame, 0xFFFF, 0);
            else
                tdrawbuffer_move_cstr(&b, (ushort)(width - 5),
                                     tv_sv(tframe_zoomIcon), cFrame, 0xFFFF, 0);
        }
    }

    tview_write_line(&self->view, 0, 0, self->view.size.x, 1, b.data);

    for (i = 1; i <= self->view.size.y - 2; i++) {
        tframe_frame_line(self, b.data, i, (short)(f + 3), cFrame.lo);
        tview_write_line(&self->view, 0, i, self->view.size.x, 1, b.data);
    }

    tframe_frame_line(self, b.data, (short)(self->view.size.y - 1),
                      (short)(f + 6), cFrame.lo);

    if ((self->view.state & sfActive) != 0) {
        if ((win->flags & wfGrow) != 0) {
            tdrawbuffer_move_cstr(&b, 0, tv_sv(tframe_dragLeftIcon), cFrame, 0xFFFF, 0);
            tdrawbuffer_move_cstr(&b, (ushort)(width - 2),
                                 tv_sv(tframe_dragIcon), cFrame, 0xFFFF, 0);
        }
    }
    tview_write_line(&self->view, 0, (short)(self->view.size.y - 1),
                     self->view.size.x, 1, b.data);

    tdrawbuffer_destroy(&b);
}

static void tframe_drag_window(TFrame *self, TEvent *event, uchar mode)
{
    TView *owner = self->view.owner;       /* The TWindow that owns this frame */
    TGroup *ownerOwner = (TGroup *)owner->owner;  /* desktop/group containing the window */
    TRect limits = tview_get_extent(&ownerOwner->view);
    TPoint minP, maxP;

    const TViewVTable *ovt = (const TViewVTable *)owner->base.vtable;
    if (ovt && ovt->sizeLimits)
        ovt->sizeLimits(owner, &minP, &maxP);
    else
        tview_size_limits(owner, &minP, &maxP);

    tview_drag_view(owner, event, owner->dragMode | mode,
                    &limits, minP, maxP);
    tview_clear_event(&self->view, event);
}

void tframe_handle_event(TFrame *self, TEvent *event)
{
    tview_handle_event(&self->view, event);

    if (event->what == evMouseDown) {
        TPoint mouse = tview_make_local(&self->view, event->mouse.where);
        TWindow *win = (TWindow *)self->view.owner;

        TV_LOG("FRAME_HE: mouse local=(%d,%d) state=0x%04X flags=0x%04X active=%d\n",
               mouse.x, mouse.y, self->view.state, win->flags,
               (self->view.state & sfActive) != 0);

        if (mouse.y == 0) {
            if ((win->flags & wfClose) != 0 &&
                (self->view.state & sfActive) &&
                mouse.x >= 2 && mouse.x <= 4)
            {
                /* Close button: generate cmClose immediately on click.
                 * The C++ version uses mouseEvent loop to wait for release,
                 * but with ncurses SGR mouse, press and release are separate
                 * terminal events — the mouseEvent loop would block. */
                event->what = evCommand;
                event->message.command = cmClose;
                event->message.infoPtr = self->view.owner;
                const TViewVTable *vt = (const TViewVTable *)self->view.base.vtable;
                if (vt && vt->putEvent)
                    vt->putEvent(&self->view, event);
                tview_clear_event(&self->view, event);
            } else if ((win->flags & wfZoom) != 0 &&
                       (self->view.state & sfActive) &&
                       ((mouse.x >= self->view.size.x - 5 &&
                         mouse.x <= self->view.size.x - 3) ||
                        (event->mouse.eventFlags & meDoubleClick)))
            {
                event->what = evCommand;
                event->message.command = cmZoom;
                event->message.infoPtr = self->view.owner;
                const TViewVTable *vt = (const TViewVTable *)self->view.base.vtable;
                if (vt && vt->putEvent)
                    vt->putEvent(&self->view, event);
                tview_clear_event(&self->view, event);
            } else if ((win->flags & wfMove) != 0) {
                tframe_drag_window(self, event, dmDragMove);
            }
        } else if ((self->view.state & sfActive) &&
                   mouse.y >= self->view.size.y - 1 &&
                   (win->flags & wfGrow) != 0)
        {
            if (mouse.x >= self->view.size.x - 2)
                tframe_drag_window(self, event, dmDragGrow);
            else if (mouse.x <= 1)
                tframe_drag_window(self, event, dmDragGrowLeft);
        }
    }
}

void tframe_set_state(TFrame *self, ushort aState, Boolean enable)
{
    tview_set_state(&self->view, aState, enable);
    if ((aState & (sfActive | sfDragging)) != 0)
        tview_draw_view(&self->view);
}
