/*-------------------------------------------------------*/
/*                                                       */
/*   Ascii.h: Header file for ascii.c (C99)              */
/*                                                       */
/*-------------------------------------------------------*/

#ifndef ASCII_H
#define ASCII_H

#include <tvision/tv.h>

enum {
    cmAsciiTableCmdBase = 910,
    cmCharFocused       = 0
};

typedef struct TTable {
    TView base;
} TTable;

TTable *ttable_init(TTable *self, TRect *r);
void    ttable_draw(TTable *self);
void    ttable_handle_event(TTable *self, TEvent *event);
void    ttable_char_focused(TTable *self);

typedef struct TReport {
    TView  base;
    unsigned char asciiChar;
} TReport;

TReport *treport_init(TReport *self, TRect *r);
void     treport_draw(TReport *self);
void     treport_handle_event(TReport *self, TEvent *event);

typedef struct TAsciiChart {
    TWindow base;
} TAsciiChart;

TAsciiChart *tasciichart_init(TAsciiChart *self);
void         tasciichart_handle_event(TAsciiChart *self, TEvent *event);

#endif /* ASCII_H */
