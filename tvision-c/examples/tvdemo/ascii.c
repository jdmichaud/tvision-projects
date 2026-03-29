/*----------------------------------------------------------*/
/*                                                          */
/*   Ascii.c: TTable, TReport, TAsciiChart (C99)            */
/*                                                          */
/*----------------------------------------------------------*/

#include <string.h>
#include <stdlib.h>
#include <ctype.h>
#include <stdio.h>

#include "ascii.h"

/*
 * TTable vtable overrides
 */
static void ttable_draw_impl(TView *self)
{
    ttable_draw((TTable *)self);
}

static void ttable_handle_event_impl(TView *self, TEvent *event)
{
    ttable_handle_event((TTable *)self, event);
}

static TViewVTable ttable_vtable;

static void ttable_set_vtable(TTable *self)
{
    if (ttable_vtable.base.destroy == NULL) {
        memcpy(&ttable_vtable, self->base.base.vtable, sizeof(TViewVTable));
        ttable_vtable.draw = ttable_draw_impl;
        ttable_vtable.handleEvent = ttable_handle_event_impl;
    }
    self->base.base.vtable = (const TObjectVTable *)&ttable_vtable;
}

/*
 * TTable functions
 */

TTable *ttable_init(TTable *self, TRect *r)
{
    if (!self) return NULL;
    tview_init(&self->base, *r);
    ttable_set_vtable(self);
    self->base.eventMask |= evKeyboard;
    return self;
}

void ttable_draw(TTable *self)
{
    TDrawBuffer buf;
    TColorAttr color = tview_map_color(&self->base, 6);

    tdrawbuffer_init(&buf);
    for (ushort y = 0; y <= (ushort)(self->base.size.y - 1); y++) {
        tdrawbuffer_move_char(&buf, 0, ' ', color, (ushort)self->base.size.x);
        for (ushort x = 0; x <= (ushort)(self->base.size.x - 1); x++)
            tdrawbuffer_move_char(&buf, x, (char)(32 * y + x), color, 1);
        tview_write_line(&self->base, 0, (short)y, (short)self->base.size.x, 1, buf.data);
    }
    tdrawbuffer_destroy(&buf);
    tview_show_cursor(&self->base);
}

void ttable_char_focused(TTable *self)
{
    tv_message((TView *)self->base.owner, evBroadcast,
        cmAsciiTableCmdBase + cmCharFocused,
        (void *)(size_t)(self->base.cursor.x + 32 * self->base.cursor.y));
}

void ttable_handle_event(TTable *self, TEvent *event)
{
    tview_handle_event(&self->base, event);

    if (event->what == evMouseDown) {
        do {
            if (tview_mouse_in_view(&self->base, event->mouse.where)) {
                TPoint spot = tview_make_local(&self->base, event->mouse.where);
                tview_set_cursor(&self->base, spot.x, spot.y);
                ttable_char_focused(self);
            }
        } while (tview_mouse_event(&self->base, event, evMouseMove));
        event->what = evNothing;
    } else if (event->what == evKeyboard) {
        switch (event->keyDown.keyCode) {
        case kbHome:
            tview_set_cursor(&self->base, 0, 0);
            break;
        case kbEnd:
            tview_set_cursor(&self->base, self->base.size.x - 1, self->base.size.y - 1);
            break;
        case kbUp:
            if (self->base.cursor.y > 0)
                tview_set_cursor(&self->base, self->base.cursor.x, self->base.cursor.y - 1);
            break;
        case kbDown:
            if (self->base.cursor.y < self->base.size.y - 1)
                tview_set_cursor(&self->base, self->base.cursor.x, self->base.cursor.y + 1);
            break;
        case kbLeft:
            if (self->base.cursor.x > 0)
                tview_set_cursor(&self->base, self->base.cursor.x - 1, self->base.cursor.y);
            break;
        case kbRight:
            if (self->base.cursor.x < self->base.size.x - 1)
                tview_set_cursor(&self->base, self->base.cursor.x + 1, self->base.cursor.y);
            break;
        default:
            tview_set_cursor(&self->base,
                event->keyDown.charScan.charCode % 32,
                event->keyDown.charScan.charCode / 32);
            break;
        }
        ttable_char_focused(self);
        event->what = evNothing;
    }
}

/*
 * TReport vtable overrides
 */
static void treport_draw_impl(TView *self)
{
    treport_draw((TReport *)self);
}

static void treport_handle_event_impl(TView *self, TEvent *event)
{
    treport_handle_event((TReport *)self, event);
}

static TViewVTable treport_vtable;

static void treport_set_vtable(TReport *self)
{
    if (treport_vtable.base.destroy == NULL) {
        memcpy(&treport_vtable, self->base.base.vtable, sizeof(TViewVTable));
        treport_vtable.draw = treport_draw_impl;
        treport_vtable.handleEvent = treport_handle_event_impl;
    }
    self->base.base.vtable = (const TObjectVTable *)&treport_vtable;
}

/*
 * TReport functions
 */

TReport *treport_init(TReport *self, TRect *r)
{
    if (!self) return NULL;
    tview_init(&self->base, *r);
    treport_set_vtable(self);
    self->asciiChar = 0;
    return self;
}

void treport_draw(TReport *self)
{
    TDrawBuffer buf;
    TColorAttr color = tview_map_color(&self->base, 6);
    char str[80];

    snprintf(str, sizeof(str), "  Char: %c Decimal: %3d Hex %02X     ",
        (self->asciiChar == 0) ? 0x20 : self->asciiChar,
        (int)self->asciiChar,
        (int)self->asciiChar);

    tdrawbuffer_init(&buf);
    tdrawbuffer_move_str(&buf, 0, tv_sv(str), color, 32, 0);
    tview_write_line(&self->base, 0, 0, 32, 1, buf.data);
    tdrawbuffer_destroy(&buf);
}

void treport_handle_event(TReport *self, TEvent *event)
{
    tview_handle_event(&self->base, event);
    if (event->what == evBroadcast) {
        if (event->message.command == cmAsciiTableCmdBase + cmCharFocused) {
            self->asciiChar = (unsigned char)(size_t)event->message.infoPtr;
            tview_draw_view(&self->base);
        }
    }
}

/*
 * TAsciiChart vtable overrides
 */
static void tasciichart_handle_event_impl(TView *self, TEvent *event)
{
    tasciichart_handle_event((TAsciiChart *)self, event);
}

static TGroupVTable tasciichart_vtable;

static void tasciichart_set_vtable(TAsciiChart *self)
{
    if (tasciichart_vtable.base.base.destroy == NULL) {
        memcpy(&tasciichart_vtable, self->base.group.view.base.vtable, sizeof(TGroupVTable));
        tasciichart_vtable.base.handleEvent = tasciichart_handle_event_impl;
    }
    self->base.group.view.base.vtable = (const TObjectVTable *)&tasciichart_vtable;
}

/*
 * TAsciiChart functions
 */

TAsciiChart *tasciichart_init(TAsciiChart *self)
{
    TRect wr, r;
    TReport *report;
    TTable *table;

    if (!self) return NULL;

    wr = tv_rect(0, 0, 34, 12);
    twindow_init(&self->base, wr, "ASCII Chart", wnNoNumber);
    tasciichart_set_vtable(self);

    self->base.flags &= ~(wfGrow | wfZoom);
    self->base.group.view.growMode = 0;
    twindow_set_palette(&self->base, wpGrayWindow);

    r = tview_get_extent(&self->base.group.view);
    tv_rect_grow(&r, -1, -1);
    r.a.y = r.b.y - 1;
    report = treport_init((TReport *)calloc(1, sizeof(TReport)), &r);
    report->base.options |= ofFramed;
    report->base.eventMask |= evBroadcast;
    tgroup_insert(&self->base.group, (TView *)report);

    r = tview_get_extent(&self->base.group.view);
    tv_rect_grow(&r, -1, -1);
    r.b.y = r.b.y - 2;
    table = ttable_init((TTable *)calloc(1, sizeof(TTable)), &r);
    table->base.options |= ofFramed;
    table->base.options |= ofSelectable;
    tview_block_cursor(&table->base);
    tgroup_insert(&self->base.group, (TView *)table);
    tview_select(&table->base);

    return self;
}

void tasciichart_handle_event(TAsciiChart *self, TEvent *event)
{
    twindow_handle_event(&self->base, event);
}
