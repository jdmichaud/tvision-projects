/*------------------------------------------------------------*/
/* filename -       thstview.c                                */
/*                                                            */
/* function(s)                                                */
/*            THistoryViewer member functions                 */
/*------------------------------------------------------------*/

#include <tvision/dialogs.h>
#include <tvision/views.h>
#include <tvision/tkeys.h>
#include <stdlib.h>
#include <string.h>

/*
 * THistoryViewer is a simplified list viewer that shows
 * history entries. In C++ it extends TListViewer.
 * Here we implement the key functions using the
 * THistoryViewer struct from dialogs.h.
 */

void thistoryviewer_init(THistoryViewer *self, TRect bounds,
                         TScrollBar *aHScrollBar, TScrollBar *aVScrollBar,
                         ushort aHistoryId)
{
    tview_init(&self->view, bounds);
    self->historyId = aHistoryId;
    self->focused = 0;
    self->range = (short)history_count((uchar)aHistoryId);
    if (self->range > 1)
        self->focused = 1;

    (void)aHScrollBar;
    (void)aVScrollBar;
}

void thistoryviewer_destroy(THistoryViewer *self)
{
    (void)self;
}

void thistoryviewer_get_text(THistoryViewer *self, char *dest,
                             short item, short maxChars)
{
    const char *str = history_str((uchar)self->historyId, item);
    if (str != NULL) {
        strncpy(dest, str, (size_t)maxChars);
        dest[maxChars] = '\0';
    } else {
        *dest = '\0';
    }
}

void thistoryviewer_handle_event(THistoryViewer *self, TEvent *event)
{
    if (event->what == evMouseDown &&
        (event->mouse.eventFlags & meDoubleClick)) {
        tview_end_modal(&self->view, cmOK);
        event->what = evNothing;
        return;
    }
    if (event->what == evKeyDown) {
        if (event->keyDown.keyCode == kbEnter) {
            tview_end_modal(&self->view, cmOK);
            event->what = evNothing;
            return;
        }
        if (event->keyDown.keyCode == kbEsc) {
            tview_end_modal(&self->view, cmCancel);
            event->what = evNothing;
            return;
        }
    }
    if (event->what == evCommand && event->message.command == cmCancel) {
        tview_end_modal(&self->view, cmCancel);
        event->what = evNothing;
        return;
    }
    tview_handle_event(&self->view, event);
}

int thistoryviewer_history_width(THistoryViewer *self)
{
    int width = 0;
    int count = (int)history_count((uchar)self->historyId);
    for (int i = 0; i < count; i++) {
        const char *str = history_str((uchar)self->historyId, i);
        if (str != NULL) {
            int len = (int)strlen(str);
            if (len > width)
                width = len;
        }
    }
    return width;
}
