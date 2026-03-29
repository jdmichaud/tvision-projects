/*------------------------------------------------------------*/
/* filename -       tmemo.c                                   */
/*                                                            */
/* function(s)                                                */
/*            TMemo member functions                          */
/*------------------------------------------------------------*/

#include <tvision/editors.h>
#include <tvision/tkeys.h>
#include <stdlib.h>
#include <string.h>

/* TMemo - a simplified editor that ignores Tab key */
typedef struct TMemo {
    TEditor editor;
} TMemo;

/* TMemoData - data transfer structure */
typedef struct TMemoData {
    ushort length;
    char buffer[1]; /* flexible array concept - actual size is bufSize */
} TMemoData;

void tmemo_init(TMemo *self, TRect bounds, void *hScrollBar, void *vScrollBar,
                void *indicator, ushort aBufSize)
{
    teditor_init(&self->editor, bounds, hScrollBar, vScrollBar, indicator, aBufSize);
}

void tmemo_destroy(TMemo *self)
{
    teditor_destroy(&self->editor);
}

ushort tmemo_data_size(TMemo *self)
{
    return self->editor.bufSize + sizeof(ushort);
}

void tmemo_get_data(TMemo *self, void *rec)
{
    TMemoData *data = (TMemoData *)rec;
    data->length = (ushort)self->editor.bufLen;
    memcpy(data->buffer, self->editor.buffer, self->editor.curPtr);
    memcpy(&data->buffer[self->editor.curPtr],
           self->editor.buffer + (self->editor.curPtr + self->editor.gapLen),
           self->editor.bufLen - self->editor.curPtr);
    memset(&data->buffer[self->editor.bufLen], 0,
           self->editor.bufSize - self->editor.bufLen);
}

void tmemo_set_data(TMemo *self, void *rec)
{
    TMemoData *data = (TMemoData *)rec;
    if (data->length <= self->editor.bufSize) {
        memcpy(&self->editor.buffer[self->editor.bufSize - data->length],
               data->buffer, data->length);
        teditor_set_buf_len(&self->editor, data->length);
    }
}

void tmemo_handle_event(TMemo *self, TEvent *event)
{
    /* Ignore Tab key */
    if (event->what != evKeyDown || event->keyDown.keyCode != kbTab)
        teditor_handle_event(&self->editor, event);
}
