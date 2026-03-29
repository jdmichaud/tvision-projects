/*------------------------------------------------------------*/
/* filename -       stddlg.c                                  */
/*                                                            */
/* function(s)                                                */
/*            TFileInputLine member functions                 */
/*            TSortedListBox member functions                 */
/*            TFileInfoPane member functions                  */
/*------------------------------------------------------------*/

#include <tvision/dialogs.h>
#include <tvision/collections.h>
#include <tvision/views.h>
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <ctype.h>

/* ---- TFileInputLine ---- */

typedef struct TFileInputLine {
    TInputLine inputline;
} TFileInputLine;

void tfileinputline_init(TFileInputLine *self, TRect bounds, short aMaxLen)
{
    tinputline_init(&self->inputline, bounds, aMaxLen);
    self->inputline.view.eventMask |= evBroadcast;
}

void tfileinputline_destroy(TFileInputLine *self)
{
    tinputline_destroy(&self->inputline);
}

void tfileinputline_handle_event(TFileInputLine *self, TEvent *event)
{
    tinputline_handle_event(&self->inputline, event);
    if (event->what == evBroadcast &&
        event->message.command == cmFileFocused &&
        !(self->inputline.view.state & sfSelected)) {
        TSearchRec *rec = (TSearchRec *)event->message.infoPtr;
        if (rec != NULL && self->inputline.data != NULL) {
            strncpy(self->inputline.data, rec->name, (size_t)self->inputline.maxLen);
            self->inputline.data[self->inputline.maxLen] = '\0';
            tinputline_select_all(&self->inputline, False);
            tview_draw_view(&self->inputline.view);
        }
    }
}

/* ---- TSortedListBox ---- */

typedef struct TSortedListBox {
    TListBox listbox;
    ushort shiftState;
    short searchPos;
} TSortedListBox;

void tsortedlistbox_init(TSortedListBox *self, TRect bounds,
                         ushort aNumCols, TScrollBar *aScrollBar)
{
    tlistbox_init(&self->listbox, bounds, aNumCols, aScrollBar);
    self->shiftState = 0;
    self->searchPos = -1;
    tview_show_cursor(&self->listbox.listviewer.view);
    tview_set_cursor(&self->listbox.listviewer.view, 1, 0);
}

void tsortedlistbox_destroy(TSortedListBox *self)
{
    tlistbox_destroy(&self->listbox);
}

void tsortedlistbox_handle_event(TSortedListBox *self, TEvent *event)
{
    short oldValue = self->listbox.listviewer.focused;
    tlistviewer_handle_event(&self->listbox.listviewer, event);
    if (oldValue != self->listbox.listviewer.focused)
        self->searchPos = -1;
    /* Simplified: no incremental search in C version */
}

/* ---- TFileInfoPane ---- */

typedef struct TFileInfoPane {
    TView view;
    TSearchRec file_block;
} TFileInfoPane;

void tfileinfopane_init(TFileInfoPane *self, TRect bounds)
{
    tview_init(&self->view, bounds);
    self->view.eventMask |= evBroadcast;
    memset(&self->file_block, 0, sizeof(TSearchRec));
}

void tfileinfopane_destroy(TFileInfoPane *self)
{
    (void)self;
}

void tfileinfopane_draw(TFileInfoPane *self)
{
    /* Simplified draw: just display filename and size */
    (void)self;
    /* Full implementation would use TDrawBuffer to display file info */
}

void tfileinfopane_handle_event(TFileInfoPane *self, TEvent *event)
{
    tview_handle_event(&self->view, event);
    if (event->what == evBroadcast && event->message.command == cmFileFocused) {
        TSearchRec *rec = (TSearchRec *)event->message.infoPtr;
        if (rec != NULL)
            self->file_block = *rec;
        tview_draw_view(&self->view);
    }
}
