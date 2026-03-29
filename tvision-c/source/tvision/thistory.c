/*------------------------------------------------------------*/
/* filename -       thistory.c                                */
/*                                                            */
/* function(s)                                                */
/*                  THistory member functions                  */
/*------------------------------------------------------------*/

#include <tvision/tv.h>
#include <stdlib.h>
#include <string.h>

/* THistory constructor */
void thistory_init(THistory *self, TRect bounds, void *aLink, ushort aHistoryId)
{
    tview_init(&self->view, bounds);
    self->link = aLink;
    self->historyId = aHistoryId;
    self->view.options |= ofPostProcess;
    self->view.eventMask |= evBroadcast;
}

/* THistory destructor */
void thistory_destroy(THistory *self)
{
    self->link = NULL;
}

/* THistory::handleEvent */
void thistory_handle_event(THistory *self, TEvent *event)
{
    tview_handle_event(&self->view, event);

    TInputLine *link = (TInputLine *)self->link;

    if (event->what == evMouseDown ||
        (event->what == evKeyDown &&
         tv_ctrl_to_arrow(event->keyDown.keyCode) == kbDown &&
         link != NULL &&
         (link->view.state & sfFocused) != 0))
    {
        if (link == NULL)
        {
            tview_clear_event(&self->view, event);
            return;
        }
        if (!tview_focus(&link->view))
        {
            tview_clear_event(&self->view, event);
            return;
        }
        /* Record current data to history */
        history_add((uchar)self->historyId, link->data);

        /* Build a history window rect */
        TRect r = tview_get_bounds(&link->view);
        r.a.x--;
        r.b.x++;
        r.b.y += 7;
        r.a.y--;
        if (self->view.owner != NULL)
        {
            TRect p = tview_get_extent(self->view.owner);
            /* intersect r with p */
            if (r.a.x < p.a.x) r.a.x = p.a.x;
            if (r.a.y < p.a.y) r.a.y = p.a.y;
            if (r.b.x > p.b.x) r.b.x = p.b.x;
            if (r.b.y > p.b.y) r.b.y = p.b.y;
        }
        r.b.y--;

        /* Create and execute history window */
        THistoryWindow *histWin = (THistoryWindow *)malloc(sizeof(THistoryWindow));
        if (histWin != NULL)
        {
            thistorywindow_init(histWin, r, self->historyId);
            ushort c = cmCancel;
            if (self->view.owner != NULL)
            {
                TGroup *ownerGrp = (TGroup *)self->view.owner;
                c = tgroup_exec_view_fn(ownerGrp, (TView *)histWin, NULL);
            }
            if (c == cmOK)
            {
                char rslt[256];
                thistorywindow_get_selection(histWin, rslt);
                tv_strnzcpy(link->data, tv_sv(rslt), (size_t)(link->maxLen + 1));
                tinputline_select_all(link, True);
                tview_draw_view(&link->view);
            }
            thistorywindow_destroy(histWin);
            free(histWin);
        }
        tview_clear_event(&self->view, event);
    }
    else if (event->what == evBroadcast)
    {
        if ((event->message.command == cmReleasedFocus &&
             event->message.infoPtr == link) ||
            event->message.command == cmRecordHistory)
        {
            if (link != NULL)
                history_add((uchar)self->historyId, link->data);
        }
    }
}
