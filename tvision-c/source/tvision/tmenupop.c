/*------------------------------------------------------------*/
/* filename -       tmenupop.c                                */
/*                                                            */
/* function(s)                                                */
/*                  TMenuPopup member functions               */
/*------------------------------------------------------------*/

#include <tvision/tv.h>
#include <stdlib.h>
#include <string.h>

void tmenupopup_init(TMenuPopup *self, TRect bounds, TMenu *aMenu, TMenuView *aParentMenu)
{
    tmenubox_init(&self->menubox, bounds, aMenu, aParentMenu);
}

void tmenupopup_destroy(TMenuPopup *self)
{
    /* TMenuPopup owns its menu, so destroy it */
    TMenuView *mv = &self->menubox.menuview;
    if (mv->menu != NULL)
    {
        tmenu_destroy(mv->menu);
        mv->menu = NULL;
    }
    tmenubox_destroy(&self->menubox);
}

ushort tmenupopup_execute(TMenuPopup *self)
{
    TMenuView *mv = &self->menubox.menuview;
    /* Do not highlight the default entry */
    if (mv->menu != NULL)
        mv->menu->deflt = NULL;
    return tmenuview_execute(mv);
}

void tmenupopup_handle_event(TMenuPopup *self, TEvent *event)
{
    /* Let TMenuBox (i.e., TMenuView) handle the event */
    tmenuview_handle_event(&self->menubox.menuview, event);
}
