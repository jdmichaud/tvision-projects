/*------------------------------------------------------------*/
/* filename -       tcluster.c                                */
/*                                                            */
/* function(s)                                                */
/*                  TCluster member functions                  */
/*------------------------------------------------------------*/

#include <tvision/tv.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

/* TSItem */

TSItem *tsitem_create(const char *aValue, TSItem *aNext)
{
    TSItem *item = (TSItem *)malloc(sizeof(TSItem));
    if (item == NULL)
        return aNext;
    item->value = aValue;
    item->next = aNext;
    return item;
}

void tsitem_destroy(TSItem *item)
{
    free(item);
}

/* cpCluster: maps cluster indices to dialog-level palette indices.
 * Matches C++ cpCluster = "\x10\x11\x12\x12\x1f" */
static const uchar cpCluster[] = { 0x10, 0x11, 0x12, 0x12, 0x1F };

/* Defined in views.c */
extern void tcluster_set_vtable(TCluster *self);

/* TCluster constructor */
void tcluster_init(TCluster *self, TRect bounds, TSItem *aStrings)
{
    tview_init(&self->view, bounds);
    tcluster_set_vtable(self);
    self->view.palette = cpCluster;
    self->view.paletteLen = sizeof(cpCluster);
    self->value = 0;
    self->sel = 0;
    self->view.options |= ofSelectable | ofFirstClick | ofPreProcess | ofPostProcess;

    /* Count items */
    short count = 0;
    TSItem *p;
    for (p = aStrings; p != NULL; p = p->next)
        count++;

    self->strings = (TStringCollection *)malloc(sizeof(TStringCollection));
    if (self->strings != NULL)
    {
        tstringcollection_init(self->strings, count, 0);

        /* Transfer strings from TSItem list into the collection */
        while (aStrings != NULL)
        {
            p = aStrings;
            char *s = tv_new_str(aStrings->value);
            tcollection_at_insert(&self->strings->sorted.base,
                                  self->strings->sorted.base.count, s);
            aStrings = aStrings->next;
            tsitem_destroy(p);
        }
    }

    tview_set_cursor(&self->view, 2, 0);
    tview_show_cursor(&self->view);
    self->enableMask = 0xFFFFFFFFUL;

    /* Set default virtual method callbacks */
    self->press = tcluster_press;
    self->mark = tcluster_mark;
    self->movedTo = tcluster_moved_to;
}

/* TCluster destructor */
void tcluster_destroy(TCluster *self)
{
    if (self->strings != NULL)
    {
        tstringcollection_destroy(self->strings);
        free(self->strings);
        self->strings = NULL;
    }
}

/* TCluster::dataSize */
ushort tcluster_data_size(TCluster *self)
{
    (void)self;
    return sizeof(ushort);
}

/* TCluster::getData */
void tcluster_get_data(TCluster *self, void *rec)
{
    *(ushort *)rec = (ushort)self->value;
    tview_draw_view(&self->view);
}

/* TCluster::setData */
void tcluster_set_data(TCluster *self, void *rec)
{
    self->value = *(ushort *)rec;
    tview_draw_view(&self->view);
}

/* TCluster::setState */
void tcluster_set_state(TCluster *self, ushort aState, Boolean enable)
{
    tview_set_state(&self->view, aState, enable);
    if (aState == sfSelected)
        tview_draw_view(&self->view);
}

/* TCluster::mark (default: always False) */
Boolean tcluster_mark(TCluster *self, int item)
{
    (void)self;
    (void)item;
    return False;
}

/* TCluster::multiMark — dispatches through virtual mark() */
uchar tcluster_multi_mark(TCluster *self, int item)
{
    return (uchar)(self->mark(self, item) == True);
}

/* TCluster::press (default: no-op) */
void tcluster_press(TCluster *self, int item)
{
    (void)self;
    (void)item;
}

/* TCluster::movedTo (default: no-op) */
void tcluster_moved_to(TCluster *self, int item)
{
    (void)self;
    (void)item;
}

/* TCluster::column */
int tcluster_column(TCluster *self, int item)
{
    if (item < self->view.size.y)
        return 0;
    else
    {
        int width = 0;
        int col = -6;
        int l = 0;
        int i;
        for (i = 0; i <= item; i++)
        {
            if (i % self->view.size.y == 0)
            {
                col += width + 6;
                width = 0;
            }
            if (i < self->strings->sorted.base.count)
                l = tv_cstrlen(tv_sv((const char *)tcollection_at(&self->strings->sorted.base, i)));
            if (l > width)
                width = l;
        }
        return col;
    }
}

/* TCluster::row */
int tcluster_row(TCluster *self, int item)
{
    return item % self->view.size.y;
}

/* TCluster::findSel */
int tcluster_find_sel(TCluster *self, TPoint p)
{
    TRect r = tview_get_extent(&self->view);
    if (p.x < r.a.x || p.y < r.a.y || p.x >= r.b.x || p.y >= r.b.y)
        return -1;
    else
    {
        int i = 0;
        while (p.x >= tcluster_column(self, i + self->view.size.y))
            i += self->view.size.y;
        int s = i + p.y;
        if (s >= self->strings->sorted.base.count)
            return -1;
        else
            return s;
    }
}

/* TCluster::buttonState */
Boolean tcluster_button_state(TCluster *self, int item)
{
    if (item < 32)
    {
        uint32_t mask = 1;
        while (item--)
            mask <<= 1;
        if (self->enableMask & mask)
            return True;
        else
            return False;
    }
    else
        return False;
}

/* TCluster::setButtonState */
void tcluster_set_button_state(TCluster *self, uint32_t aMask, Boolean enable)
{
    if (!enable)
        self->enableMask &= ~aMask;
    else
        self->enableMask |= aMask;

    int n = self->strings->sorted.base.count;
    if (n < 32)
    {
        uint32_t testMask = ((uint32_t)1 << n) - 1;
        if ((self->enableMask & testMask) != 0)
            self->view.options |= ofSelectable;
        else
            self->view.options &= ~ofSelectable;
    }
}

/* TCluster::drawBox */
void tcluster_draw_box(TCluster *self, const char *icon, char marker)
{
    char s[3];
    s[0] = ' ';
    s[1] = marker;
    s[2] = '\0';
    tcluster_draw_multi_box(self, icon, s);
}

/* TCluster::drawMultiBox */
void tcluster_draw_multi_box(TCluster *self, const char *icon, const char *marker)
{
    TDrawBuffer b;
    TAttrPair color;
    int i, j, cur;

    TAttrPair cNorm, cSel, cDis;
    cNorm.lo = tview_map_color(&self->view, 3);
    cNorm.hi = tview_map_color(&self->view, 1);
    cSel.lo = tview_map_color(&self->view, 4);
    cSel.hi = tview_map_color(&self->view, 2);
    cDis.lo = tview_map_color(&self->view, 5);
    cDis.hi = tview_map_color(&self->view, 5);

    tdrawbuffer_init(&b);

    int count = self->strings->sorted.base.count;

    for (i = 0; i < self->view.size.y; i++)
    {
        tdrawbuffer_move_char(&b, 0, ' ', cNorm.lo, (ushort)self->view.size.x);
        for (j = 0; j <= (count - 1) / self->view.size.y + 1; j++)
        {
            cur = j * self->view.size.y + i;
            if (cur < count)
            {
                int col = tcluster_column(self, cur);
                if (col < self->view.size.x)
                {
                    if (!tcluster_button_state(self, cur))
                        color = cDis;
                    else if (cur == self->sel && (self->view.state & sfSelected) != 0)
                        color = cSel;
                    else
                        color = cNorm;

                    tdrawbuffer_move_char(&b, (ushort)col, ' ', color.lo,
                                          (ushort)(self->view.size.x - col));
                    tdrawbuffer_move_cstr(&b, (ushort)col, tv_sv(icon), color, 0, 0);
                    /* Put the marker character at col+2 */
                    uchar mi = tcluster_multi_mark(self, cur);
                    if (mi < strlen(marker))
                    {
                        /* Write marker char via moveChar at col+2, 1 char */
                        tdrawbuffer_move_char(&b, (ushort)(col + 2), marker[mi],
                                              color.lo, 1);
                    }
                    tdrawbuffer_move_cstr(&b, (ushort)(col + 5),
                                          tv_sv((const char *)tcollection_at(&self->strings->sorted.base, cur)),
                                          color, 0, 0);
                }
            }
        }
        tview_write_buf(&self->view, 0, (short)i, (short)self->view.size.x, 1, b.data);
    }

    tview_set_cursor(&self->view,
                     tcluster_column(self, self->sel) + 2,
                     tcluster_row(self, self->sel));

    tdrawbuffer_destroy(&b);
}

/* moveSel helper */
static void tcluster_move_sel(TCluster *self, int i, int s)
{
    if (i <= self->strings->sorted.base.count)
    {
        self->sel = s;
        self->movedTo(self, self->sel);
        tview_draw_view(&self->view);
    }
}

/* TCluster::handleEvent */
void tcluster_handle_event(TCluster *self, TEvent *event)
{
    tview_handle_event(&self->view, event);
    if (!(self->view.options & ofSelectable))
        return;

    int count = self->strings->sorted.base.count;

    if (event->what == evMouseDown)
    {
        TPoint mouse = tview_make_local(&self->view, event->mouse.where);
        int i = tcluster_find_sel(self, mouse);
        if (i != -1 && tcluster_button_state(self, i))
            self->sel = i;
        tview_draw_view(&self->view);
        /* Simplified: skip mouse tracking loop */
        mouse = tview_make_local(&self->view, event->mouse.where);
        if (tcluster_find_sel(self, mouse) == self->sel)
        {
            self->press(self, self->sel);
            tview_draw_view(&self->view);
        }
        tview_clear_event(&self->view, event);
    }
    else if (event->what == evKeyDown)
    {
        int s = self->sel;
        ushort kc = tv_ctrl_to_arrow(event->keyDown.keyCode);
        switch (kc)
        {
        case kbUp:
            if ((self->view.state & sfFocused) != 0)
            {
                int i = 0;
                do {
                    i++;
                    s--;
                    if (s < 0)
                        s = count - 1;
                } while (!(tcluster_button_state(self, s) || i > count));
                tcluster_move_sel(self, i, s);
                tview_clear_event(&self->view, event);
            }
            break;
        case kbDown:
            if ((self->view.state & sfFocused) != 0)
            {
                int i = 0;
                do {
                    i++;
                    s++;
                    if (s >= count)
                        s = 0;
                } while (!(tcluster_button_state(self, s) || i > count));
                tcluster_move_sel(self, i, s);
                tview_clear_event(&self->view, event);
            }
            break;
        case kbRight:
            if ((self->view.state & sfFocused) != 0)
            {
                int i = 0;
                do {
                    i++;
                    s += self->view.size.y;
                    if (s >= count)
                        s = 0;
                } while (!(tcluster_button_state(self, s) || i > count));
                tcluster_move_sel(self, i, s);
                tview_clear_event(&self->view, event);
            }
            break;
        case kbLeft:
            if ((self->view.state & sfFocused) != 0)
            {
                int i = 0;
                do {
                    i++;
                    if (s > 0)
                    {
                        s -= self->view.size.y;
                        if (s < 0)
                        {
                            s = ((count + self->view.size.y - 1) /
                                 self->view.size.y) * self->view.size.y + s - 1;
                            if (s >= count)
                                s = count - 1;
                        }
                    }
                    else
                        s = count - 1;
                } while (!(tcluster_button_state(self, s) || i > count));
                tcluster_move_sel(self, i, s);
                tview_clear_event(&self->view, event);
            }
            break;
        default:
            /* Check for hot key match */
            {
                int i;
                for (i = 0; i < count; i++)
                {
                    char c = tv_hot_key(tv_sv((const char *)tcollection_at(&self->strings->sorted.base, i)));
                    if (event->keyDown.keyCode != 0 &&
                        (tv_get_alt_code(c) == event->keyDown.keyCode ||
                         (((self->view.owner != NULL &&
                            ((TGroup *)self->view.owner)->phase == phPostProcess) ||
                           (self->view.state & sfFocused) != 0) &&
                          c != 0 &&
                          c == (char)toupper(event->keyDown.charScan.charCode))))
                    {
                        if (tcluster_button_state(self, i))
                        {
                            if (tview_focus(&self->view))
                            {
                                self->sel = i;
                                self->movedTo(self, self->sel);
                                self->press(self, self->sel);
                                tview_draw_view(&self->view);
                            }
                            tview_clear_event(&self->view, event);
                        }
                        return;
                    }
                }
                if (event->keyDown.charScan.charCode == ' ' &&
                    (self->view.state & sfFocused) != 0)
                {
                    self->press(self, self->sel);
                    tview_draw_view(&self->view);
                    tview_clear_event(&self->view, event);
                }
            }
            break;
        }
    }
}
