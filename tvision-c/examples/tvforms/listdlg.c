/*-------------------------------------------------------*/
/*   Listdlg.c: TListKeyBox, TListDialog (C99)           */
/*-------------------------------------------------------*/

#include <string.h>
#include <stdlib.h>
#include <stdio.h>

#include "listdlg.h"
#include "formcmds.h"

/* TListKeyBox */

TListKeyBox *tlistkeybox_init(TListKeyBox *self, const TRect *bounds,
                              unsigned short aNumCols, TScrollBar *sb)
{
    if (!self) return NULL;
    memset(self, 0, sizeof(*self));
    /* TODO: tsortedlistbox_init(&self->base, bounds, aNumCols, sb); */
    (void)bounds;
    (void)aNumCols;
    (void)sb;
    return self;
}

void tlistkeybox_get_text(TListKeyBox *self, char *dest, short item, short maxLen)
{
    /* TODO: get text from data collection based on key type */
    (void)self;
    (void)item;
    (void)maxLen;
    dest[0] = '\0';
}

void tlistkeybox_new_list(TListKeyBox *self, TDataCollection *aList)
{
    /* TODO: tsortedlistbox_new_list(&self->base, (TSortedCollection *)aList); */
    (void)self;
    (void)aList;
}

/* TListDialog */

TListDialog *tlistdialog_init(TListDialog *self, char *rezName, char *title)
{
    if (!self) return NULL;
    memset(self, 0, sizeof(*self));

    /* TODO:
       TRect wr = tv_rect(2, 2, 32, 15);
       tdialog_init(&self->base, &wr, title);
       self->fileName = tv_new_str(rezName);
       self->isValid = 0;
       self->modified = 0;
       -- Read data from resource stream, build list box and buttons --
    */
    (void)rezName;
    (void)title;
    return self;
}

void tlistdialog_destroy(TListDialog *self)
{
    /* TODO:
       if (self->dataCollection) tobject_destroy((TObject *)self->dataCollection);
       if (self->formDataFile) tobject_destroy((TObject *)self->formDataFile);
       free(self->fileName);
    */
    (void)self;
}

void tlistdialog_close(TListDialog *self)
{
    if (tlistdialog_valid(self, cmClose)) {
        /* TODO:
           tprogram_deskTop_lock();
           tv_message(tprogram_deskTop, evBroadcast, cmCloseForm, self);
           tprogram_deskTop_unlock();
           tobject_destroy((TObject *)self);
        */
    }
}

TForm *tlistdialog_editing_form(TListDialog *self)
{
    /* TODO: return (TForm *)tv_message(tprogram_deskTop, evBroadcast,
             cmEditingForm, tcollection_at(self->dataCollection, self->list->base.focused)); */
    (void)self;
    return NULL;
}

void tlistdialog_form_open(TListDialog *self, int newForm)
{
    /* TODO: Open form from resource file, set data, insert into desktop */
    (void)self;
    (void)newForm;
}

void tlistdialog_delete_selection(TListDialog *self)
{
    /* TODO: Confirm and delete selected item from collection */
    (void)self;
}

void tlistdialog_handle_event(TListDialog *self, TEvent *event)
{
    if (event->what == evKeyDown && event->keyDown.keyCode == kbEsc) {
        event->what = evCommand;
        event->message.command = cmClose;
        event->message.infoPtr = NULL;
    }

    /* TODO: tdialog_handle_event(&self->base, event); */

    switch (event->what) {
    case evCommand:
        switch (event->message.command) {
        case cmFormEdit:
            tlistdialog_form_open(self, 0);
            break;
        case cmFormNew:
            tlistdialog_form_open(self, 1);
            break;
        case cmFormDel:
            tlistdialog_delete_selection(self);
            break;
        case cmListSave:
            if (self->modified)
                tlistdialog_save_list(self);
            break;
        default:
            return;
        }
        /* tv_clear_event(event); */
        break;
    case evKeyDown:
        if (event->keyDown.keyCode == kbIns) {
            tlistdialog_form_open(self, 1);
            /* tv_clear_event(event); */
        }
        break;
    case evBroadcast:
        switch (event->message.command) {
        case cmListItemSelected:
            tlistdialog_form_open(self, 0);
            break;
        case cmEditingFile:
            if (self->fileName &&
                strcmp(self->fileName, (char *)event->message.infoPtr) == 0)
                /* tv_clear_event(event); */ ;
            break;
        case cmTopList:
            /* tv_clear_event(event); */
            break;
        }
        break;
    }
}

int tlistdialog_save_list(TListDialog *self)
{
    /* TODO: Save collection to resource file with .BAK rename */
    (void)self;
    return 0;
}

int tlistdialog_save_form(TListDialog *self, TDialog *f)
{
    /* TODO: Validate, extract data, handle duplicates, insert into collection */
    (void)self;
    (void)f;
    return 0;
}

void tlistdialog_stack_on_prev(TListDialog *self, TDialog *f)
{
    /* TODO: Stack form on top of previous topmost form or beside list dialog */
    (void)self;
    (void)f;
}

int tlistdialog_valid(TListDialog *self, unsigned short command)
{
    int ok = 1;

    switch (command) {
    case cmValid:
        ok = self->isValid;
        break;
    case cmQuit:
    case cmClose:
        /* TODO: Check if any forms open that cannot close,
           prompt to save if modified */
        break;
    }

    if (ok) {
        /* TODO: return tdialog_valid(&self->base, command); */
        return 1;
    }
    return 0;
}
