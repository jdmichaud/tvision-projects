/*------------------------------------------------------------*/
/* filename -       tmenubox.c                                */
/*                                                            */
/* function(s)                                                */
/*                  TMenuBox member functions                 */
/*------------------------------------------------------------*/

#include <tvision/tv.h>
#include <stdlib.h>
#include <string.h>

/* Forward: tmenuview_execute from menus.c */
extern ushort tmenuview_execute(TMenuView *self);

/* TMenuBox vtable */
static void tmenubox_draw_impl(TView *self)
{
    tmenubox_draw((TMenuBox *)self);
}

static void tmenubox_handle_event_dispatch(TView *self, TEvent *event)
{
    tmenuview_handle_event((TMenuView *)self, event);
}

static TViewVTable tmenubox_vtable_data;
static Boolean tmenubox_vtable_ready = False;

static void tmenubox_ensure_vtable(void)
{
    if (!tmenubox_vtable_ready)
    {
        TView tmp;
        tview_init(&tmp, tv_rect(0,0,1,1));
        memcpy(&tmenubox_vtable_data, tmp.base.vtable, sizeof(TViewVTable));
        tmenubox_vtable_data.base.destroy = (void (*)(TObject *))tmenubox_destroy;
        tmenubox_vtable_data.handleEvent = tmenubox_handle_event_dispatch;
        tmenubox_vtable_data.draw = tmenubox_draw_impl;
        tmenubox_vtable_ready = True;
    }
}

/* Frame characters defined in tvtext1.c, declared extern in menus.h */

/* Compute the bounding rect for a menu box given its menu contents */
static TRect tmenubox_get_rect(TRect bounds, TMenu *aMenu)
{
    short w = 10;
    short h = 2;

    if (aMenu != NULL)
    {
        TMenuItem *p;
        for (p = aMenu->items; p != NULL; p = p->next)
        {
            if (p->name != NULL)
            {
                short l = (short)tv_cstrlen(tv_sv(p->name)) + 6;
                if (p->command == 0)
                    l += 3;
                else if (p->param != NULL)
                    l += (short)tv_cstrlen(tv_sv(p->param)) + 2;
                if (l > w)
                    w = l;
            }
            h++;
        }
    }

    TRect r = bounds;

    if (r.a.x + w < r.b.x)
        r.b.x = r.a.x + w;
    else
        r.a.x = r.b.x - w;

    if (r.a.y + h < r.b.y)
        r.b.y = r.a.y + h;
    else
        r.a.y = r.b.y - h;

    return r;
}

void tmenubox_init(TMenuBox *self, TRect bounds, TMenu *aMenu, TMenuView *aParentMenu)
{
    TRect r = tmenubox_get_rect(bounds, aMenu);
    tmenuview_init(&self->menuview, r, aMenu, aParentMenu);
    tmenubox_ensure_vtable();
    self->menuview.view.base.vtable = (const TObjectVTable *)&tmenubox_vtable_data;
    self->menuview.view.state |= sfShadow;
    self->menuview.view.options |= ofPreProcess;
}

void tmenubox_destroy(TMenuBox *self)
{
    tmenuview_destroy(&self->menuview);
}

/* Draw a frame line into the draw buffer */
static void tmenubox_frame_line(TMenuBox *self, TDrawBuffer *b,
                                 short n, TAttrPair cNormal, TAttrPair color)
{
    short sx = self->menuview.view.size.x;
    tdrawbuffer_move_buf(b, 0, &tmenubox_frameChars[n], cNormal.lo, 2);
    tdrawbuffer_move_char(b, 2, tmenubox_frameChars[n + 2], color.lo,
                          (ushort)(sx - 4));
    tdrawbuffer_move_buf(b, (ushort)(sx - 2), &tmenubox_frameChars[n + 3],
                         cNormal.lo, 2);
}

void tmenubox_draw(TMenuBox *self)
{
    TMenuView *mv = &self->menuview;
    TDrawBuffer b;
    TAttrPair cNormal, cSelect, cNormDisabled, cSelDisabled, color;
    short y;

    tdrawbuffer_init(&b);

    /* C++ getColor(0x0301): lo=mapColor(1), hi=mapColor(3) */
    cNormal.lo = tview_map_color(&mv->view, 1);
    cNormal.hi = tview_map_color(&mv->view, 3);
    cSelect.lo = tview_map_color(&mv->view, 4);
    cSelect.hi = tview_map_color(&mv->view, 6);
    cNormDisabled.lo = tview_map_color(&mv->view, 2);
    cNormDisabled.hi = tview_map_color(&mv->view, 2);
    cSelDisabled.lo = tview_map_color(&mv->view, 5);
    cSelDisabled.hi = tview_map_color(&mv->view, 5);

    y = 0;
    color = cNormal;
    tmenubox_frame_line(self, &b, 0, cNormal, color);
    tview_write_buf(&mv->view, 0, y++, mv->view.size.x, 1, b.data);

    if (mv->menu != NULL)
    {
        TMenuItem *p;
        for (p = mv->menu->items; p != NULL; p = p->next)
        {
            color = cNormal;
            if (p->name == NULL)
            {
                /* Separator line */
                tmenubox_frame_line(self, &b, 15, cNormal, color);
            }
            else
            {
                if (p->disabled)
                {
                    if (p == mv->current)
                        color = cSelDisabled;
                    else
                        color = cNormDisabled;
                }
                else if (p == mv->current)
                    color = cSelect;

                tmenubox_frame_line(self, &b, 10, cNormal, color);
                tdrawbuffer_move_cstr(&b, 3, tv_sv(p->name), color, 0, 0);

                if (p->command == 0)
                {
                    /* Submenu indicator: ► (char 16 in CP437) */
                    TColorAttr noAttr;
                    noAttr.value = 0;
                    tdrawbuffer_move_char(&b, (ushort)(mv->view.size.x - 4),
                                          (char)16, noAttr, 1);
                }
                else if (p->param != NULL)
                {
                    short paramPos = (short)(mv->view.size.x - 3 -
                                    tv_cstrlen(tv_sv(p->param)));
                    tdrawbuffer_move_cstr(&b, (ushort)paramPos,
                                          tv_sv(p->param), color, 0, 0);
                }
            }
            tview_write_buf(&mv->view, 0, y++, mv->view.size.x, 1, b.data);
        }
    }

    color = cNormal;
    tmenubox_frame_line(self, &b, 5, cNormal, color);
    tview_write_buf(&mv->view, 0, y, mv->view.size.x, 1, b.data);

    tdrawbuffer_destroy(&b);
}

TRect tmenubox_get_item_rect(TMenuBox *self, TMenuItem *item)
{
    short y = 1;
    TMenuItem *p = self->menuview.menu->items;

    while (p != item)
    {
        y++;
        p = p->next;
    }
    return tv_rect(2, y, self->menuview.view.size.x - 2, y + 1);
}
