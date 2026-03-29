/*------------------------------------------------------------*/
/* filename -       tscrlbar.c                                */
/*                                                            */
/* function(s)                                                */
/*                  TScrollBar member functions                */
/*------------------------------------------------------------*/

#include <tvision/tv.h>
#include <stdlib.h>
#include <string.h>

/* tscrollbar_vChars and tscrollbar_hChars are defined in tvtext1.c */

/* cpScrollBar: maps scrollbar indices to window-level palette indices.
 * Matches C++ cpScrollBar = "\x04\x05\x05" */
static const uchar cpScrollBar[] = { 0x04, 0x05, 0x05 };

/* Scrollbar vtable */
static void tscrollbar_draw_dispatch(TView *self) {
    tscrollbar_draw((TScrollBar *)self);
}
static void tscrollbar_handle_event_dispatch(TView *self, TEvent *event) {
    tscrollbar_handle_event((TScrollBar *)self, event);
}

static TViewVTable tscrollbar_vtable;
static Boolean tscrollbar_vtable_ready = False;

static void tscrollbar_ensure_vtable(void)
{
    if (!tscrollbar_vtable_ready) {
        TView tmp;
        tview_init(&tmp, tv_rect(0, 0, 1, 1));
        memcpy(&tscrollbar_vtable, tmp.base.vtable, sizeof(TViewVTable));
        tscrollbar_vtable.draw = tscrollbar_draw_dispatch;
        tscrollbar_vtable.handleEvent = tscrollbar_handle_event_dispatch;
        tscrollbar_vtable_ready = True;
    }
}

void tscrollbar_init(TScrollBar *self, TRect bounds)
{
    tview_init(&self->view, bounds);
    tscrollbar_ensure_vtable();
    self->view.base.vtable = (const TObjectVTable *)&tscrollbar_vtable;
    self->view.palette = cpScrollBar;
    self->view.paletteLen = sizeof(cpScrollBar);
    self->value = 0;
    self->minVal = 0;
    self->maxVal = 0;
    self->pgStep = 1;
    self->arStep = 1;

    if (self->view.size.x == 1) {
        self->view.growMode = gfGrowLoX | gfGrowHiX | gfGrowHiY;
        memcpy(self->chars, tscrollbar_vChars, sizeof(TScrollChars));
    } else {
        self->view.growMode = gfGrowLoY | gfGrowHiX | gfGrowHiY;
        memcpy(self->chars, tscrollbar_hChars, sizeof(TScrollChars));
    }
    self->view.eventMask |= evMouseWheel;
}

void tscrollbar_destroy(TScrollBar *self)
{
    (void)self;
}

int tscrollbar_get_size(TScrollBar *self)
{
    int s;
    if (self->view.size.x == 1)
        s = self->view.size.y;
    else
        s = self->view.size.x;
    return s > 3 ? s : 3;
}

int tscrollbar_get_pos(TScrollBar *self)
{
    int r = self->maxVal - self->minVal;
    if (r == 0)
        return 1;
    return (int)(((long)(self->value - self->minVal) *
                  (tscrollbar_get_size(self) - 3) + (r >> 1)) / r) + 1;
}

static void tscrollbar_draw_pos(TScrollBar *self, int pos)
{
    TDrawBuffer b;
    tdrawbuffer_init(&b);

    int s = tscrollbar_get_size(self) - 1;
    tdrawbuffer_move_char(&b, 0, self->chars[0], tview_map_color(&self->view, 2), 1);
    if (self->maxVal == self->minVal)
        tdrawbuffer_move_char(&b, 1, self->chars[4], tview_map_color(&self->view, 1),
                              (ushort)(s - 1));
    else {
        tdrawbuffer_move_char(&b, 1, self->chars[2], tview_map_color(&self->view, 1),
                              (ushort)(s - 1));
        tdrawbuffer_move_char(&b, (ushort)pos, self->chars[3],
                              tview_map_color(&self->view, 3), 1);
    }
    tdrawbuffer_move_char(&b, (ushort)s, self->chars[1],
                          tview_map_color(&self->view, 2), 1);

    tview_write_buf(&self->view, 0, 0, self->view.size.x, self->view.size.y,
                    b.data);

    tdrawbuffer_destroy(&b);
}

void tscrollbar_draw(TScrollBar *self)
{
    tscrollbar_draw_pos(self, tscrollbar_get_pos(self));
}

int tscrollbar_scroll_step(TScrollBar *self, int part)
{
    int step;
    if (!(part & 2))
        step = self->arStep;
    else
        step = self->pgStep;
    if (!(part & 1))
        return -step;
    else
        return step;
}

void tscrollbar_scroll_draw(TScrollBar *self)
{
    tgroup_message(self->view.owner, evBroadcast, cmScrollBarChanged, self);
}

void tscrollbar_set_params(TScrollBar *self, int aValue, int aMin, int aMax,
                           int aPgStep, int aArStep)
{
    int sValue;

    if (aMax < aMin) aMax = aMin;
    if (aValue < aMin) aValue = aMin;
    if (aValue > aMax) aValue = aMax;
    sValue = self->value;
    if (sValue != aValue || self->minVal != aMin || self->maxVal != aMax) {
        self->value = aValue;
        self->minVal = aMin;
        self->maxVal = aMax;
        tview_draw_view(&self->view);
        if (sValue != aValue)
            tscrollbar_scroll_draw(self);
    }
    self->pgStep = aPgStep;
    self->arStep = aArStep;
}

void tscrollbar_set_value(TScrollBar *self, int aValue)
{
    tscrollbar_set_params(self, aValue, self->minVal, self->maxVal,
                          self->pgStep, self->arStep);
}

void tscrollbar_set_range(TScrollBar *self, int aMin, int aMax)
{
    tscrollbar_set_params(self, self->value, aMin, aMax,
                          self->pgStep, self->arStep);
}

void tscrollbar_set_step(TScrollBar *self, int aPgStep, int aArStep)
{
    tscrollbar_set_params(self, self->value, self->minVal, self->maxVal,
                          aPgStep, aArStep);
}

void tscrollbar_handle_event(TScrollBar *self, TEvent *event)
{
    int clickPart, step = 0;
    int i;

    tview_handle_event(&self->view, event);

    switch (event->what) {
    case evMouseWheel:
        /* Wheel events are handled by TScroller, which checks mouse position
         * and forwards to the correct scrollbar. Don't handle here to avoid
         * the wrong scrollbar intercepting events meant for another panel. */
        break;

    case evMouseDown:
        tgroup_message(self->view.owner, evBroadcast, cmScrollBarClicked, self);
        {
            TPoint mouse = tview_make_local(&self->view, event->mouse.where);
            TRect extent = tview_get_extent(&self->view);
            extent.a.x -= 1; extent.a.y -= 1;
            extent.b.x += 1; extent.b.y += 1;
            int s = tscrollbar_get_size(self) - 1;
            int p = tscrollbar_get_pos(self);
            int mark = (self->view.size.x == 1) ? mouse.y : mouse.x;

            if (mark == p)
                clickPart = sbIndicator;
            else if (mark < 1)
                clickPart = sbLeftArrow;
            else if (mark < p)
                clickPart = sbPageLeft;
            else if (mark < s)
                clickPart = sbPageRight;
            else
                clickPart = sbRightArrow;

            if (self->view.size.x == 1)
                clickPart += 4;

            switch (clickPart) {
            case sbLeftArrow:
            case sbRightArrow:
            case sbUpArrow:
            case sbDownArrow:
                /* Arrow: repeat while mouse held — matching C++ */
                do {
                    mouse = tview_make_local(&self->view, event->mouse.where);
                    {
                        int newMark = (self->view.size.x == 1) ? mouse.y : mouse.x;
                        int newPart;
                        if (newMark == p) newPart = sbIndicator;
                        else if (newMark < 1) newPart = sbLeftArrow;
                        else if (newMark < p) newPart = sbPageLeft;
                        else if (newMark < s) newPart = sbPageRight;
                        else newPart = sbRightArrow;
                        if (self->view.size.x == 1) newPart += 4;
                        if (newPart == clickPart)
                            tscrollbar_set_value(self, self->value +
                                tscrollbar_scroll_step(self, clickPart));
                    }
                } while (tview_mouse_event(&self->view, event, evMouseAuto));
                break;
            default:
                /* Thumb/page: drag while mouse held — matching C++ */
                do {
                    mouse = tview_make_local(&self->view, event->mouse.where);
                    i = (self->view.size.x == 1) ? mouse.y : mouse.x;
                    if (i < 1) i = 1;
                    if (i > s - 1) i = s - 1;
                    p = i;
                    if (s > 2)
                        tscrollbar_set_value(self,
                            (int)(((long)(p - 1) * (self->maxVal - self->minVal) +
                                   ((s - 2) >> 1)) / (s - 2)) + self->minVal);
                    tscrollbar_draw_pos(self, p);
                } while (tview_mouse_event(&self->view, event, evMouseMove));
                break;
            }
        }
        tview_clear_event(&self->view, event);
        break;

    case evKeyDown:
        if ((self->view.state & sfVisible) != 0) {
            clickPart = sbIndicator;
            i = self->value;
            if (self->view.size.y == 1) {
                switch (tv_ctrl_to_arrow(event->keyDown.keyCode)) {
                case kbLeft:     clickPart = sbLeftArrow; break;
                case kbRight:    clickPart = sbRightArrow; break;
                case kbCtrlLeft: clickPart = sbPageLeft; break;
                case kbCtrlRight: clickPart = sbPageRight; break;
                case kbHome:     i = self->minVal; break;
                case kbEnd:      i = self->maxVal; break;
                default: return;
                }
            } else {
                switch (tv_ctrl_to_arrow(event->keyDown.keyCode)) {
                case kbUp:       clickPart = sbUpArrow; break;
                case kbDown:     clickPart = sbDownArrow; break;
                case kbPgUp:     clickPart = sbPageUp; break;
                case kbPgDn:     clickPart = sbPageDown; break;
                case kbCtrlPgUp: i = self->minVal; break;
                case kbCtrlPgDn: i = self->maxVal; break;
                default: return;
                }
            }
            tgroup_message(self->view.owner, evBroadcast, cmScrollBarClicked, self);
            if (clickPart != sbIndicator)
                i = self->value + tscrollbar_scroll_step(self, clickPart);
            tscrollbar_set_value(self, i);
            tview_clear_event(&self->view, event);
        }
        break;
    }
}
