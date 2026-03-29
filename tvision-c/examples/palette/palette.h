/*-------------------------------------------------------*/
/*   palette.h: Example view with own palette (C99)      */
/*-------------------------------------------------------*/

#ifndef PALETTE_H
#define PALETTE_H

#include <tvision/tv.h>

#define TEST_WIDTH   42
#define TEST_HEIGHT  11

typedef struct TTestView {
    TView base;
} TTestView;

TTestView *ttestview_init(TTestView *self, TRect *r);
void        ttestview_draw(TTestView *self);
/* TODO: TPalette *ttestview_get_palette(const TTestView *self); */

typedef struct TTestWindow {
    TWindow base;
} TTestWindow;

TTestWindow *ttestwindow_init(TTestWindow *self);
/* TODO: TPalette *ttestwindow_get_palette(const TTestWindow *self); */

#endif /* PALETTE_H */
