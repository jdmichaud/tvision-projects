/*------------------------------------------------------------*/
/* filename -       tmenubar.c                                */
/*                                                            */
/* function(s)                                                */
/*                  TMenuBar member functions                 */
/*------------------------------------------------------------*/

#include <tvision/tv.h>
#include <stdlib.h>
#include <string.h>

/* Defined in menus.c */
extern TViewVTable tmenubar_vtable_data;
void tmenubar_ensure_vtable(void);

void tmenubar_init(TMenuBar *self, TRect bounds, TMenu *aMenu)
{
    tmenuview_init(&self->menuview, bounds, aMenu, NULL);
    tmenubar_ensure_vtable();
    self->menuview.view.base.vtable = (const TObjectVTable *)&tmenubar_vtable_data;
    self->menuview.menu = aMenu;
    self->menuview.view.growMode = gfGrowHiX;
    self->menuview.view.options |= ofPreProcess;
}

void tmenubar_destroy(TMenuBar *self)
{
    if (self->menuview.menu != NULL)
    {
        tmenu_destroy(self->menuview.menu);
        self->menuview.menu = NULL;
    }
    tmenuview_destroy(&self->menuview);
}

void tmenubar_draw(TMenuBar *self)
{
    TMenuView *mv = &self->menuview;
    TDrawBuffer b;
    TAttrPair cNormal, cSelect, cNormDisabled, cSelDisabled, color;
    short x, l;
    TMenuItem *p;

    tdrawbuffer_init(&b);

    /* C++ getColor(0x0301): lo=mapColor(1), hi=mapColor(3)
     * lo = normal text fill, hi = shortcut highlight */
    cNormal.lo = tview_map_color(&mv->view, 1);
    cNormal.hi = tview_map_color(&mv->view, 3);
    cSelect.lo = tview_map_color(&mv->view, 4);
    cSelect.hi = tview_map_color(&mv->view, 6);
    cNormDisabled.lo = tview_map_color(&mv->view, 2);
    cNormDisabled.hi = tview_map_color(&mv->view, 2);
    cSelDisabled.lo = tview_map_color(&mv->view, 5);
    cSelDisabled.hi = tview_map_color(&mv->view, 5);

    tdrawbuffer_move_char(&b, 0, ' ', cNormal.lo, (ushort)mv->view.size.x);

    if (mv->menu != NULL)
    {
        x = 1;
        p = mv->menu->items;
        while (p != NULL)
        {
            if (p->name != NULL)
            {
                l = (short)tv_cstrlen(tv_sv(p->name));
                if (x + l < mv->view.size.x)
                {
                    if (p->disabled)
                    {
                        if (p == mv->current)
                            color = cSelDisabled;
                        else
                            color = cNormDisabled;
                    }
                    else
                    {
                        if (p == mv->current)
                            color = cSelect;
                        else
                            color = cNormal;
                    }

                    tdrawbuffer_move_char(&b, (ushort)x, ' ', color.lo, 1);
                    tdrawbuffer_move_cstr(&b, (ushort)(x + 1), tv_sv(p->name),
                                          color, 0, 0);
                    tdrawbuffer_move_char(&b, (ushort)(x + l + 1), ' ', color.lo, 1);
                }
                x += l + 2;
            }
            p = p->next;
        }
    }

    tview_write_buf(&mv->view, 0, 0, (short)mv->view.size.x, 1, b.data);
    tdrawbuffer_destroy(&b);
}

TRect tmenubar_get_item_rect(TMenuBar *self, TMenuItem *item)
{
    TRect r = tv_rect(1, 0, 1, 1);
    TMenuItem *p = self->menuview.menu->items;

    while (True)
    {
        r.a.x = r.b.x;
        if (p->name != NULL)
            r.b.x += tv_cstrlen(tv_sv(p->name)) + 2;
        if (p == item)
            return r;
        p = p->next;
    }
}
