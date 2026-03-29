/*------------------------------------------------------------*/
/* filename -  framelin.c                                     */
/*                                                            */
/* function(s)                                                */
/*             TFrame frameLine member function                */
/*------------------------------------------------------------*/

#include <tvision/tv.h>
#include <stdlib.h>
#include <string.h>

void tframe_frame_line(TFrame *self, TScreenCell *frameBuf, short y,
                       short n, TColorAttr color)
{
    int x;
    if (self->view.size.x <= 0)
        return;

    /* Allocate frame mask on stack */
    uchar *frameMask = (uchar *)malloc((size_t)self->view.size.x);
    if (frameMask == NULL)
        return;

    frameMask[0] = (uchar)tframe_initFrame[n];
    for (x = 1; x < self->view.size.x - 1; ++x)
        frameMask[x] = (uchar)tframe_initFrame[n + 1];
    frameMask[self->view.size.x - 1] = (uchar)tframe_initFrame[n + 2];

    /* Walk sibling views that are before us in Z-order */
    if (self->view.owner != NULL) {
        TGroup *grp = (TGroup *)self->view.owner;
        if (grp->last != NULL) {
            TView *v = grp->last->next;
            while (v != (TView *)self) {
                if ((v->options & ofFramed) && (v->state & sfVisible)) {
                    ushort mask = 0;
                    if (y < v->origin.y) {
                        if (y == v->origin.y - 1)
                            mask = 0x0A06;
                    } else if (y < v->origin.y + v->size.y) {
                        mask = 0x0005;
                    } else if (y == v->origin.y + v->size.y) {
                        mask = 0x0A03;
                    }

                    if (mask) {
                        int start = v->origin.x > 1 ? v->origin.x : 1;
                        int end = (v->origin.x + v->size.x) < (self->view.size.x - 1)
                                  ? (v->origin.x + v->size.x)
                                  : (self->view.size.x - 1);
                        if (start < end) {
                            uchar maskLow = mask & 0x00FF;
                            uchar maskHigh = (mask & 0xFF00) >> 8;
                            frameMask[start - 1] |= maskLow;
                            frameMask[end] |= (uchar)(maskLow ^ maskHigh);
                            if (maskLow) {
                                int i;
                                for (i = start; i < end; ++i)
                                    frameMask[i] |= maskHigh;
                            }
                        }
                    }
                }
                v = v->next;
            }
        }
    }

    for (x = 0; x < self->view.size.x; ++x) {
        screencell_set_char(&frameBuf[x], tframe_frameChars[frameMask[x]]);
        screencell_set_attr(&frameBuf[x], color);
    }

    free(frameMask);
}
