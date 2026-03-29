/*-------------------------------------------------------------------*/
/*                                                                   */
/*   Gadgets.c: Heap and clock views for TVDemo (C99)                */
/*                                                                   */
/*-------------------------------------------------------------------*/

#include <string.h>
#include <stdlib.h>
#include <stdio.h>
#include <time.h>

#include "gadgets.h"

#if defined(__GLIBC__) && !defined(__UCLIBC__) && !defined(__MUSL__)
#include <malloc.h>
#endif

/*
 * ------------- Heap Viewer functions
 */

THeapView *theapview_init(THeapView *self, TRect *r)
{
    if (!self) return NULL;
    /* TODO: tview_init(&self->base, r); */
    memset(self, 0, sizeof(*self));
    self->oldMem = 0;
    self->newMem = theapview_heap_size(self);
    (void)r;
    return self;
}

void theapview_draw(THeapView *self)
{
    /* TODO: TDrawBuffer buf;
       TColorAttr c = tview_get_color(&self->base, 2);
       tdrawbuffer_move_char(&buf, 0, ' ', c, self->base.size.x);
       tdrawbuffer_move_str(&buf, 0, self->heapStr, c);
       tview_write_line(&self->base, 0, 0, self->base.size.x, 1, &buf);
    */
    (void)self;
}

void theapview_update(THeapView *self)
{
    self->newMem = theapview_heap_size(self);
    if (self->newMem != self->oldMem) {
        self->oldMem = self->newMem;
        /* TODO: tview_draw_view(&self->base); */
    }
}

uint32_t theapview_heap_size(THeapView *self)
{
#if defined(__GLIBC__) && !defined(__UCLIBC__) && !defined(__MUSL__)
#if __GLIBC__ > 2 || (__GLIBC__ == 2 && __GLIBC_MINOR__ >= 33)
    size_t allocatedSize = mallinfo2().uordblks;
#else
    size_t allocatedSize = (unsigned int)mallinfo().uordblks;
#endif
    snprintf(self->heapStr, sizeof(self->heapStr), "%12zu", allocatedSize);
    return (uint32_t)allocatedSize;
#else
    self->heapStr[0] = '\0';
    return 0;
#endif
}

/*
 * -------------- Clock Viewer functions
 */

TClockView *tclockview_init(TClockView *self, TRect *r)
{
    if (!self) return NULL;
    /* TODO: tview_init(&self->base, r); */
    memset(self, 0, sizeof(*self));
    strcpy(self->lastTime, "        ");
    strcpy(self->curTime, "        ");
    (void)r;
    return self;
}

void tclockview_draw(TClockView *self)
{
    /* TODO: TDrawBuffer buf;
       TColorAttr c = tview_get_color(&self->base, 2);
       tdrawbuffer_move_char(&buf, 0, ' ', c, self->base.size.x);
       tdrawbuffer_move_str(&buf, 0, self->curTime, c);
       tview_write_line(&self->base, 0, 0, self->base.size.x, 1, &buf);
    */
    (void)self;
}

void tclockview_update(TClockView *self)
{
    time_t t = time(0);
    char *date = ctime(&t);

    date[19] = '\0';
    strcpy(self->curTime, &date[11]);

    if (strcmp(self->lastTime, self->curTime) != 0) {
        tclockview_draw(self);
        strcpy(self->lastTime, self->curTime);
    }
}
