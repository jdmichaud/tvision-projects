/*------------------------------------------------------------*/
/* filename -       tlstview.c                                */
/*                                                            */
/* function(s)                                                */
/*                  TListViewer member functions               */
/*------------------------------------------------------------*/

#include <tvision/tv.h>
#include <stdlib.h>
#include <string.h>

/* cpListViewer: maps list viewer indices to dialog-level palette indices.
 * Matches C++ cpListViewer = "\x1A\x1A\x1B\x1C\x1D" */
static const uchar cpListViewer[] = { 0x1A, 0x1A, 0x1B, 0x1C, 0x1D };

/* Vtable forward declarations */
static void tlistviewer_draw_impl(TView *self);
static void tlistviewer_handle_event_impl(TView *self, TEvent *event);
static void tlistviewer_set_state_impl(TView *self, ushort aState, Boolean enable);

static TViewVTable tlistviewer_vtable;
static Boolean tlistviewer_vtable_inited = False;

/* TListViewer constructor */
void tlistviewer_init(TListViewer *self, TRect bounds, ushort aNumCols,
                      TScrollBar *aHScrollBar, TScrollBar *aVScrollBar)
{
    short arStep, pgStep;

    tview_init(&self->view, bounds);

    /* Install vtable */
    if (!tlistviewer_vtable_inited) {
        memcpy(&tlistviewer_vtable, self->view.base.vtable, sizeof(TViewVTable));
        tlistviewer_vtable.draw = tlistviewer_draw_impl;
        tlistviewer_vtable.handleEvent = tlistviewer_handle_event_impl;
        tlistviewer_vtable.setState = tlistviewer_set_state_impl;
        tlistviewer_vtable_inited = True;
    }
    self->view.base.vtable = (const TObjectVTable *)&tlistviewer_vtable;

    self->view.palette = cpListViewer;
    self->view.paletteLen = sizeof(cpListViewer);
    self->numCols = (short)aNumCols;
    self->topItem = 0;
    self->focused = 0;
    self->range = 0;

    /* Set default virtual method callbacks */
    self->getText = tlistviewer_get_text;
    self->focusItemCb = tlistviewer_focus_item;
    self->isSelectedCb = tlistviewer_is_selected;
    self->handleEventCb = NULL;

    self->view.options |= ofFirstClick | ofSelectable;
    self->view.eventMask |= evBroadcast;

    if (aVScrollBar != NULL)
    {
        if (aNumCols == 1)
        {
            pgStep = (short)(self->view.size.y - 1);
            arStep = 1;
        }
        else
        {
            pgStep = (short)(self->view.size.y * aNumCols);
            arStep = (short)self->view.size.y;
        }
        tscrollbar_set_step(aVScrollBar, pgStep, arStep);
    }

    if (aHScrollBar != NULL)
        tscrollbar_set_step(aHScrollBar, (short)(self->view.size.x / aNumCols), 1);

    self->hScrollBar = aHScrollBar;
    self->vScrollBar = aVScrollBar;
}

/* TListViewer destructor */
void tlistviewer_destroy(TListViewer *self)
{
    (void)self;
}

/* TListViewer::changeBounds */
void tlistviewer_change_bounds(TListViewer *self, TRect bounds)
{
    tview_change_bounds(&self->view, bounds);
    if (self->hScrollBar != NULL)
        tscrollbar_set_step(self->hScrollBar,
                            (short)(self->view.size.x / self->numCols),
                            self->hScrollBar->arStep);
    if (self->vScrollBar != NULL)
        tscrollbar_set_step(self->vScrollBar,
                            (short)self->view.size.y,
                            self->vScrollBar->arStep);
}

/* TListViewer::getText (default: empty string) */
void tlistviewer_get_text(TListViewer *self, char *dest, short item, short maxLen)
{
    (void)self;
    (void)item;
    (void)maxLen;
    *dest = '\0';
}

/* TListViewer::isSelected */
Boolean tlistviewer_is_selected(TListViewer *self, short item)
{
    return (Boolean)(item == self->focused);
}

/* TListViewer::draw */
void tlistviewer_draw(TListViewer *self)
{
    short i, j, item;
    TColorAttr normalColor, selectedColor, focusedColor, color;
    short colWidth, curCol, indent;
    TDrawBuffer b;
    Boolean focusedVis;

    tdrawbuffer_init(&b);

    if ((self->view.state & (sfSelected | sfActive)) == (sfSelected | sfActive))
    {
        normalColor = tview_map_color(&self->view, 1);
        focusedColor = tview_map_color(&self->view, 3);
        selectedColor = tview_map_color(&self->view, 4);
    }
    else
    {
        normalColor = tview_map_color(&self->view, 2);
        selectedColor = tview_map_color(&self->view, 4);
        focusedColor = tv_colorattr(0); /* Unused */
    }

    if (self->hScrollBar != NULL)
        indent = (short)self->hScrollBar->value;
    else
        indent = 0;

    focusedVis = False;
    colWidth = (short)(self->view.size.x / self->numCols + 1);

    for (i = 0; i < self->view.size.y; i++)
    {
        for (j = 0; j < self->numCols; j++)
        {
            item = j * self->view.size.y + i + self->topItem;
            curCol = j * colWidth;

            if ((self->view.state & (sfSelected | sfActive)) == (sfSelected | sfActive) &&
                self->focused == item &&
                self->range > 0)
            {
                color = focusedColor;
                tview_set_cursor(&self->view, curCol + 1, i);
                focusedVis = True;
            }
            else if (item < self->range && self->isSelectedCb(self, item))
            {
                color = selectedColor;
            }
            else
            {
                color = normalColor;
            }

            tdrawbuffer_move_char(&b, (ushort)curCol, ' ', color, (ushort)colWidth);
            if (item < self->range)
            {
                if (indent < 255)
                {
                    char text[256];
                    self->getText(self, text, item, 255);
                    tdrawbuffer_move_str(&b, (ushort)(curCol + 1), tv_sv(text),
                                         color, (ushort)colWidth, (ushort)indent);
                }
            }

            /* Column separator */
            tdrawbuffer_move_char(&b, (ushort)(curCol + colWidth - 1), '\xB3',
                                  tview_map_color(&self->view, 5), 1);
        }
        tview_write_line(&self->view, 0, i, (short)self->view.size.x, 1, b.data);
    }

    if (!focusedVis)
        tview_set_cursor(&self->view, -1, -1);

    tdrawbuffer_destroy(&b);
}

/* TListViewer::focusItem */
void tlistviewer_focus_item(TListViewer *self, short item)
{
    self->focused = item;
    if (self->vScrollBar != NULL)
        tscrollbar_set_value(self->vScrollBar, item);
    else
        tview_draw_view(&self->view);

    if (self->view.size.y > 0)
    {
        if (item < self->topItem)
        {
            if (self->numCols == 1)
                self->topItem = item;
            else
                self->topItem = item - item % self->view.size.y;
        }
        else if (item >= self->topItem + self->view.size.y * self->numCols)
        {
            if (self->numCols == 1)
                self->topItem = item - (short)self->view.size.y + 1;
            else
                self->topItem = item - item % self->view.size.y -
                                (short)(self->view.size.y * (self->numCols - 1));
        }
    }
}

/* TListViewer::focusItemNum */
void tlistviewer_focus_item_num(TListViewer *self, short item)
{
    if (item < 0)
        item = 0;
    else if (item >= self->range && self->range > 0)
        item = self->range - 1;

    if (self->range != 0)
        self->focusItemCb(self, item);
}

/* TListViewer::selectItem */
void tlistviewer_select_item(TListViewer *self, short item)
{
    (void)item;
    tv_message(self->view.owner, evBroadcast, cmListItemSelected, self);
}

/* TListViewer::setRange */
void tlistviewer_set_range(TListViewer *self, short aRange)
{
    self->range = aRange;
    if (self->focused >= aRange)
        self->focused = 0;
    if (self->vScrollBar != NULL)
        tscrollbar_set_params(self->vScrollBar, self->focused, 0, aRange - 1,
                              self->vScrollBar->pgStep, self->vScrollBar->arStep);
    else
        tview_draw_view(&self->view);
}

/* TListViewer::setState */
void tlistviewer_set_state(TListViewer *self, ushort aState, Boolean enable)
{
    tview_set_state(&self->view, aState, enable);
    if ((aState & (sfSelected | sfActive | sfVisible)) != 0)
    {
        if (self->hScrollBar != NULL)
        {
            if ((self->view.state & sfActive) && (self->view.state & sfVisible))
                tview_show(& self->hScrollBar->view);
            else
                tview_hide(&self->hScrollBar->view);
        }
        if (self->vScrollBar != NULL)
        {
            if ((self->view.state & sfActive) && (self->view.state & sfVisible))
                tview_show(&self->vScrollBar->view);
            else
                tview_hide(&self->vScrollBar->view);
        }
        tview_draw_view(&self->view);
    }
}

/* TListViewer::handleEvent */
void tlistviewer_handle_event(TListViewer *self, TEvent *event)
{
    short newItem = 0;

    tview_handle_event(&self->view, event);

    /* Dispatch to subclass handler if set (for additional event processing) */
    if (self->handleEventCb)
        self->handleEventCb(self, event);

    if (event->what == evMouseDown)
    {
        TPoint mouse;
        ushort colWidth = (ushort)(self->view.size.x / self->numCols + 1);

        mouse = tview_make_local(&self->view, event->mouse.where);
        if (tview_mouse_in_view(&self->view, event->mouse.where))
            newItem = (short)(mouse.y + (self->view.size.y * (mouse.x / (int)colWidth)) + self->topItem);
        else
            newItem = self->focused;

        tlistviewer_focus_item_num(self, newItem);
        tview_draw_view(&self->view);

        if ((event->mouse.eventFlags & meDoubleClick) && self->range > newItem)
            tlistviewer_select_item(self, newItem);

        tview_clear_event(&self->view, event);
    }
    else if (event->what == evKeyDown)
    {
        if (event->keyDown.charScan.charCode == ' ' && self->focused < self->range)
        {
            tlistviewer_select_item(self, self->focused);
            newItem = self->focused;
        }
        else
        {
            switch (tv_ctrl_to_arrow(event->keyDown.keyCode))
            {
            case kbUp:
                newItem = self->focused - 1;
                break;
            case kbDown:
                newItem = self->focused + 1;
                break;
            case kbRight:
                if (self->numCols > 1)
                    newItem = self->focused + (short)self->view.size.y;
                else
                    return;
                break;
            case kbLeft:
                if (self->numCols > 1)
                    newItem = self->focused - (short)self->view.size.y;
                else
                    return;
                break;
            case kbPgDn:
                newItem = self->focused + (short)(self->view.size.y * self->numCols);
                break;
            case kbPgUp:
                newItem = self->focused - (short)(self->view.size.y * self->numCols);
                break;
            case kbHome:
                newItem = self->topItem;
                break;
            case kbEnd:
                newItem = self->topItem + (short)(self->view.size.y * self->numCols) - 1;
                break;
            case kbCtrlPgDn:
                newItem = self->range - 1;
                break;
            case kbCtrlPgUp:
                newItem = 0;
                break;
            default:
                return;
            }
        }
        tlistviewer_focus_item_num(self, newItem);
        tview_draw_view(&self->view);
        tview_clear_event(&self->view, event);
    }
    else if (event->what == evBroadcast)
    {
        if ((self->view.options & ofSelectable) != 0)
        {
            if (event->message.command == cmScrollBarClicked &&
                (event->message.infoPtr == self->hScrollBar ||
                 event->message.infoPtr == self->vScrollBar))
            {
                tview_select(&self->view);
            }
            else if (event->message.command == cmScrollBarChanged)
            {
                if (self->vScrollBar == event->message.infoPtr)
                {
                    tlistviewer_focus_item_num(self, (short)self->vScrollBar->value);
                    tview_draw_view(&self->view);
                }
                else if (self->hScrollBar == event->message.infoPtr)
                {
                    tview_draw_view(&self->view);
                }
            }
        }
    }
}

/* TListViewer::shutDown */
void tlistviewer_shut_down(TListViewer *self)
{
    self->hScrollBar = NULL;
    self->vScrollBar = NULL;
    tview_shut_down(&self->view);
}

/* Vtable impl wrappers */
static void tlistviewer_draw_impl(TView *self)
{
    tlistviewer_draw((TListViewer *)self);
}

static void tlistviewer_handle_event_impl(TView *self, TEvent *event)
{
    tlistviewer_handle_event((TListViewer *)self, event);
}

static void tlistviewer_set_state_impl(TView *self, ushort aState, Boolean enable)
{
    tlistviewer_set_state((TListViewer *)self, aState, enable);
}
