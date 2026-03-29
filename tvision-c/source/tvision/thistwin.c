/*------------------------------------------------------------*/
/* filename -       thistwin.c                                */
/*                                                            */
/* function(s)                                                */
/*            THistoryWindow member functions                 */
/*------------------------------------------------------------*/

#include <tvision/dialogs.h>
#include <tvision/views.h>
#include <stdlib.h>
#include <string.h>

void thistorywindow_init(THistoryWindow *self, TRect bounds, ushort historyId)
{
    twindow_init(&self->window, bounds, NULL, wnNoNumber);
    self->window.flags = wfClose;

    /* Create a history viewer inside the window */
    TRect r = tview_get_extent(&self->window.group.view);
    r.a.x += 1; r.a.y += 1;
    r.b.x -= 1; r.b.y -= 1;

    self->viewer = (THistoryViewer *)malloc(sizeof(THistoryViewer));
    if (self->viewer) {
        self->viewer->view = (TView){0};
        tview_init(&self->viewer->view, r);
        self->viewer->historyId = historyId;
        self->viewer->focused = 0;
        self->viewer->range = (short)history_count((uchar)historyId);
        if (self->viewer->range > 1)
            self->viewer->focused = 1;
    }
}

void thistorywindow_destroy(THistoryWindow *self)
{
    if (self->viewer) {
        free(self->viewer);
        self->viewer = NULL;
    }
    twindow_destroy(&self->window);
}

void thistorywindow_get_selection(THistoryWindow *self, char *dest)
{
    if (self->viewer == NULL) {
        *dest = '\0';
        return;
    }
    const char *str = history_str((uchar)self->viewer->historyId,
                                  self->viewer->focused);
    if (str != NULL)
        strcpy(dest, str);
    else
        *dest = '\0';
}

void thistorywindow_handle_event(THistoryWindow *self, TEvent *event)
{
    twindow_handle_event(&self->window, event);
    if (event->what == evMouseDown &&
        !tview_contains_mouse(&self->window.group.view, event)) {
        tview_end_modal(&self->window.group.view, cmCancel);
        event->what = evNothing;
    }
}
