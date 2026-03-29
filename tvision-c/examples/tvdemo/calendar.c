/*---------------------------------------------------------*/
/*   Calendar.c: TCalendarView / TCalendarWindow (C99)     */
/*---------------------------------------------------------*/

#include <string.h>
#include <stdlib.h>
#include <stdio.h>
#include <time.h>

#include "calendar.h"

static const char *monthNames[] = {
    "",
    "January",  "February", "March",    "April",    "May",      "June",
    "July",     "August",   "September","October",  "November", "December"
};

static unsigned char daysInMonth[] = {
    0, 31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31
};

int day_of_week(int day, int month, int year)
{
    int century, yr, dw;

    if (month < 3) {
        month += 10;
        --year;
    } else {
        month -= 2;
    }

    century = year / 100;
    yr = year % 100;
    dw = (((26 * month - 2) / 10) + day + yr + (yr / 4) + (century / 4) -
                (2 * century)) % 7;

    if (dw < 0)
        dw += 7;

    return dw;
}

/*
 * TCalendarView vtable overrides
 */
static void tcalendarview_draw_impl(TView *self)
{
    tcalendarview_draw((TCalendarView *)self);
}

static void tcalendarview_handle_event_impl(TView *self, TEvent *event)
{
    tcalendarview_handle_event((TCalendarView *)self, event);
}

static TViewVTable tcalendarview_vtable;

static void tcalendarview_set_vtable(TCalendarView *self)
{
    if (tcalendarview_vtable.base.destroy == NULL) {
        memcpy(&tcalendarview_vtable, self->base.base.vtable, sizeof(TViewVTable));
        tcalendarview_vtable.draw = tcalendarview_draw_impl;
        tcalendarview_vtable.handleEvent = tcalendarview_handle_event_impl;
    }
    self->base.base.vtable = (const TObjectVTable *)&tcalendarview_vtable;
}

TCalendarView *tcalendarview_init(TCalendarView *self, TRect *r)
{
    if (!self) return NULL;
    tview_init(&self->base, *r);
    tcalendarview_set_vtable(self);
    self->base.options |= ofSelectable;
    self->base.eventMask |= evMouseAuto;

    time_t timestamp = time(0);
    struct tm calendar = *localtime(&timestamp);
    self->year = self->curYear = (unsigned)(calendar.tm_year + 1900);
    self->month = self->curMonth = (unsigned)(calendar.tm_mon + 1);
    self->curDay = (unsigned)calendar.tm_mday;

    return self;
}

void tcalendarview_draw(TCalendarView *self)
{
    char str[23];
    char current = (char)(1 - day_of_week(1, (int)self->month, (int)self->year));
    char days = (char)(daysInMonth[self->month] +
                ((self->year % 4 == 0 && self->month == 2) ? 1 : 0));
    TColorAttr color, boldColor;
    short i, j;
    TDrawBuffer buf;

    color = tview_map_color(&self->base, 6);
    boldColor = tview_map_color(&self->base, 7);

    tdrawbuffer_init(&buf);

    /* Header: month name, year, arrow chars */
    tdrawbuffer_move_char(&buf, 0, ' ', color, 22);
    snprintf(str, sizeof(str), "%9s %4u %c  %c ",
        monthNames[self->month], self->year, (char)30, (char)31);
    tdrawbuffer_move_str(&buf, 0, tv_sv(str), color, 22, 0);
    tview_write_line(&self->base, 0, 0, 22, 1, buf.data);

    /* Day names */
    tdrawbuffer_move_char(&buf, 0, ' ', color, 22);
    tdrawbuffer_move_str(&buf, 0, tv_sv("Su Mo Tu We Th Fr Sa"), color, 22, 0);
    tview_write_line(&self->base, 0, 1, 22, 1, buf.data);

    /* Calendar grid */
    for (i = 1; i <= 6; i++) {
        tdrawbuffer_move_char(&buf, 0, ' ', color, 22);
        for (j = 0; j <= 6; j++) {
            if (current < 1 || current > days) {
                tdrawbuffer_move_str(&buf, (ushort)(j * 3), tv_sv("   "), color, 3, 0);
            } else {
                snprintf(str, sizeof(str), "%2d", (int)current);
                if (self->year == self->curYear &&
                    self->month == self->curMonth &&
                    (unsigned)current == self->curDay)
                    tdrawbuffer_move_str(&buf, (ushort)(j * 3), tv_sv(str), boldColor, 3, 0);
                else
                    tdrawbuffer_move_str(&buf, (ushort)(j * 3), tv_sv(str), color, 3, 0);
            }
            current++;
        }
        tview_write_line(&self->base, 0, (short)(i + 1), 22, 1, buf.data);
    }
    tdrawbuffer_destroy(&buf);
}

void tcalendarview_handle_event(TCalendarView *self, TEvent *event)
{
    TPoint point;

    tview_handle_event(&self->base, event);
    if (self->base.state & sfSelected) {
        if (event->what & (evMouseDown | evMouseAuto)) {
            point = tview_make_local(&self->base, event->mouse.where);
            if (point.x == 15 && point.y == 0) {
                ++self->month;
                if (self->month > 12) {
                    ++self->year;
                    self->month = 1;
                }
                tview_draw_view(&self->base);
            } else if (point.x == 18 && point.y == 0) {
                if (self->month <= 1) {
                    --self->year;
                    self->month = 12;
                } else {
                    --self->month;
                }
                tview_draw_view(&self->base);
            }
        } else if (event->what == evKeyboard) {
            if (event->keyDown.charScan.charCode == '+' ||
                event->keyDown.keyCode == kbDown) {
                ++self->month;
                if (self->month > 12) {
                    ++self->year;
                    self->month = 1;
                }
            } else if (event->keyDown.charScan.charCode == '-' ||
                       event->keyDown.keyCode == kbUp) {
                if (self->month <= 1) {
                    --self->year;
                    self->month = 12;
                } else {
                    --self->month;
                }
            }
            tview_draw_view(&self->base);
        }
    }
}

/*
 * TCalendarWindow
 */

TCalendarWindow *tcalendarwindow_init(TCalendarWindow *self)
{
    TRect wr, r;

    if (!self) return NULL;

    wr = tv_rect(1, 1, 23, 11);
    twindow_init(&self->base, wr, "Calendar", wnNoNumber);

    self->base.flags &= ~(wfZoom | wfGrow);
    self->base.group.view.growMode = 0;
    twindow_set_palette(&self->base, wpCyanWindow);

    r = tview_get_extent(&self->base.group.view);
    tv_rect_grow(&r, -1, -1);
    tgroup_insert(&self->base.group,
        (TView *)tcalendarview_init(
            (TCalendarView *)calloc(1, sizeof(TCalendarView)), &r));

    return self;
}
