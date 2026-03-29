/*-------------------------------------------------------*/
/*   mmenu.c: TMultiMenu implementation (C99)            */
/*-------------------------------------------------------*/

#include <stdlib.h>
#include <string.h>

#include "mmenu.h"

TMultiMenu *tmultimenu_init_menus(TMultiMenu *self, const TRect *bounds,
                                  TMenu *aMenu[], int nMenus)
{
    int i;
    if (!self) return NULL;
    memset(self, 0, sizeof(*self));

    /* TODO: tmenubar_init(&self->base, bounds, aMenu[0]); */

    if (nMenus == 0)
        for (nMenus = 0; aMenu[nMenus] != NULL; nMenus++)
            ;

    self->mList = (TMenu **)malloc(sizeof(TMenu *) * (size_t)nMenus);
    self->numMenus = nMenus;
    for (i = 0; i < nMenus; i++)
        self->mList[i] = aMenu[i];

    (void)bounds;
    return self;
}

void tmultimenu_destroy(TMultiMenu *self)
{
    int i;
    for (i = 0; i < self->numMenus; i++)
        if (self->mList[i] != self->base.menuview.menu)
            ; /* TODO: tmenu_destroy(self->mList[i]); */

    free(self->mList);
}

void tmultimenu_handle_event(TMultiMenu *self, TEvent *event)
{
    if (event->what == evBroadcast &&
        event->message.command == cmMMChangeMenu) {
        int idx = event->message.infoInt;
        if (idx >= 0 && idx < self->numMenus) {
            if (self->base.menuview.menu != self->mList[idx]) {
                self->base.menuview.menu = self->mList[idx];
                /* tview_draw_view(&self->base.base); */
            }
        }
        /* tv_clear_event(event); */
    } else {
        /* TODO: tmenubar_handle_event(&self->base, event); */
    }
}
