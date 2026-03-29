/*---------------------------------------------------------*/
/*   Evntview.h : Header file for evntview.c (C99)         */
/*---------------------------------------------------------*/

#ifndef EVNTVIEW_H
#define EVNTVIEW_H

#include <tvision/tv.h>

typedef struct TEventViewer {
    TWindow     base;
    int         stopped;        /* Boolean */
    size_t      eventCount;
    unsigned short bufSize;
    TTerminal  *interior;
    TScrollBar *scrollBar;
} TEventViewer;

TEventViewer *teventviewer_init(TEventViewer *self, const TRect *bounds,
                                unsigned short aBufSize);
void          teventviewer_destroy(TEventViewer *self);
void          teventviewer_handle_event(TEventViewer *self, TEvent *ev);
void          teventviewer_toggle(TEventViewer *self);
void          teventviewer_print(TEventViewer *self, const TEvent *ev);

#endif /* EVNTVIEW_H */
