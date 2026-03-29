/*-------------------------------------------------------*/
/*   Calendar.h: Header file for calendar.c (C99)        */
/*-------------------------------------------------------*/

#ifndef CALENDAR_H
#define CALENDAR_H

#include <tvision/tv.h>

typedef struct TCalendarView {
    TView    base;
    unsigned days, month, year;
    unsigned curDay, curMonth, curYear;
} TCalendarView;

TCalendarView *tcalendarview_init(TCalendarView *self, TRect *r);
void            tcalendarview_handle_event(TCalendarView *self, TEvent *event);
void            tcalendarview_draw(TCalendarView *self);

typedef struct TCalendarWindow {
    TWindow base;
} TCalendarWindow;

TCalendarWindow *tcalendarwindow_init(TCalendarWindow *self);

int day_of_week(int day, int month, int year);

#endif /* CALENDAR_H */
