/*------------------------------------------------------------*/
/* filename -       tlistbox.c                                */
/*                                                            */
/* function(s)                                                */
/*                  TListBox member functions                  */
/*------------------------------------------------------------*/

#include <tvision/tv.h>
#include <stdlib.h>
#include <string.h>

/* TListBox constructor */
void tlistbox_init(TListBox *self, TRect bounds, ushort aNumCols, TScrollBar *aScrollBar)
{
    tlistviewer_init(&self->listviewer, bounds, aNumCols, NULL, aScrollBar);
    self->items = NULL;
    tlistviewer_set_range(&self->listviewer, 0);
}

/* TListBox destructor */
void tlistbox_destroy(TListBox *self)
{
    (void)self;
    /* Does not own items */
}

/* TListBox::dataSize */
ushort tlistbox_data_size(TListBox *self)
{
    (void)self;
    return (ushort)sizeof(TListBoxRec);
}

/* TListBox::getData */
void tlistbox_get_data(TListBox *self, void *rec)
{
    TListBoxRec *p = (TListBoxRec *)rec;
    p->items = self->items;
    p->selection = (ushort)self->listviewer.focused;
}

/* TListBox::getText */
void tlistbox_get_text(TListBox *self, char *dest, short item, short maxLen)
{
    if (self->items != NULL)
    {
        strncpy(dest, (const char *)tcollection_at(self->items, item), (size_t)maxLen);
        dest[maxLen] = '\0';
    }
    else
    {
        *dest = '\0';
    }
}

/* TListBox::newList */
void tlistbox_new_list(TListBox *self, TCollection *aList)
{
    if (self->items != NULL)
    {
        tcollection_destroy(self->items);
        free(self->items);
    }
    self->items = aList;
    if (aList != NULL)
        tlistviewer_set_range(&self->listviewer, (short)aList->count);
    else
        tlistviewer_set_range(&self->listviewer, 0);
    if (self->listviewer.range > 0)
        tlistviewer_focus_item(&self->listviewer, 0);
    tview_draw_view(&self->listviewer.view);
}

/* TListBox::setData */
void tlistbox_set_data(TListBox *self, void *rec)
{
    TListBoxRec *p = (TListBoxRec *)rec;
    tlistbox_new_list(self, p->items);
    tlistviewer_focus_item(&self->listviewer, (short)p->selection);
    tview_draw_view(&self->listviewer.view);
}
