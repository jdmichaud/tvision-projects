/*---------------------------------------------------------*/
/*                                                         */
/*   Gadgets.h : Header file for gadgets.c (C99)           */
/*                                                         */
/*---------------------------------------------------------*/

#ifndef GADGETS_H
#define GADGETS_H

#include <tvision/tv.h>

typedef struct THeapView {
    TView base;
    uint32_t oldMem;
    uint32_t newMem;
    char heapStr[16];
} THeapView;

THeapView *theapview_init(THeapView *self, TRect *r);
void       theapview_update(THeapView *self);
void       theapview_draw(THeapView *self);
uint32_t   theapview_heap_size(THeapView *self);

typedef struct TClockView {
    TView base;
    char lastTime[9];
    char curTime[9];
} TClockView;

TClockView *tclockview_init(TClockView *self, TRect *r);
void        tclockview_draw(TClockView *self);
void        tclockview_update(TClockView *self);

#endif /* GADGETS_H */
