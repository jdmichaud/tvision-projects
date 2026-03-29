/*-------------------------------------------------------*/
/*   palette.c: Example module for palette system (C99)  */
/*-------------------------------------------------------*/

#include <string.h>
#include <stdlib.h>
#include <stdio.h>

#include "palette.h"

/* #define cpTestView "\x9\xA\xB\xC\xD\xE" */

TTestView *ttestview_init(TTestView *self, TRect *r)
{
    if (!self) return NULL;
    memset(self, 0, sizeof(*self));
    /* TODO: tview_init(&self->base, r); */
    (void)r;
    return self;
}

void ttestview_draw(TTestView *self)
{
    /* TODO:
       TDrawBuffer buf;
       char textAttr, text[128];
       for (int i = 1; i <= 6; i++) {
           textAttr = tview_get_color(&self->base, i);
           snprintf(text, sizeof(text),
               " This line uses index %02X, color is %02X ", i, (unsigned char)textAttr);
           tdrawbuffer_move_str(&buf, 0, text, textAttr);
           tview_write_line(&self->base, 0, i-1, self->base.size.x, 1, &buf);
       }
       tdrawbuffer_move_str(&buf, 0,
           "   This line bypasses the palettes!    ", 5);
       tview_write_line(&self->base, 0, 6, self->base.size.x, 7, &buf);
    */
    (void)self;
}

/*
 * TTestWindow
 */

TTestWindow *ttestwindow_init(TTestWindow *self)
{
    if (!self) return NULL;
    memset(self, 0, sizeof(*self));

    /* TODO:
       TRect wr = tv_rect(0, 0, TEST_WIDTH, TEST_HEIGHT);
       twindow_init(&self->base, &wr, NULL, wnNoNumber);
       TRect r = tview_get_extent(&self->base.base);
       tv_rect_grow(&r, -2, -2);
       tgroup_insert(&self->base.base,
           (TView *)ttestview_init(malloc(sizeof(TTestView)), &r));
       self->base.base.base.options |= ofCentered;
       self->base.flags = wfMove | wfClose;
    */
    return self;
}
