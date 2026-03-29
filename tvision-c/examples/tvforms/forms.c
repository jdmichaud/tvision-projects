/*-------------------------------------------------------*/
/*   Forms.c: TForm implementation (C99)                  */
/*-------------------------------------------------------*/

#include <string.h>
#include <stdlib.h>

#include "forms.h"
#include "listdlg.h"
#include "formcmds.h"

TForm *tform_init(TForm *self, const TRect *bounds, const char *aTitle)
{
    if (!self) return NULL;
    memset(self, 0, sizeof(*self));
    /* TODO: tdialog_init(&self->base, bounds, aTitle); */
    (void)bounds;
    (void)aTitle;
    return self;
}

int tform_changed(TForm *self)
{
    /* TODO:
       unsigned short compSize = tdialog_data_size(&self->base);
       void *curData = malloc(compSize);
       tdialog_get_data(&self->base, curData);
       int newForm = (self->prevData == NULL);
       void *prev = self->prevData;
       if (newForm) {
           prev = calloc(1, compSize);
       }
       int result = (memcmp(prev, curData, compSize) != 0);
       free(curData);
       if (newForm) free(prev);
       return result;
    */
    (void)self;
    return 0;
}

void tform_handle_event(TForm *self, TEvent *event)
{
    /* Respond to CANCEL button and ESC */
    if ((event->what == evKeyDown && event->keyDown.keyCode == kbEsc) ||
        (event->what == evCommand && event->message.command == cmCancel)) {
        /* tv_clear_event(event); */
        /* tobject_destroy((TObject *)self); */
        (void)self;
        return;
    }

    /* Respond to SAVE button */
    if (event->what == evCommand && event->message.command == cmFormSave) {
        /* tv_clear_event(event);
           if (tform_changed(self)) {
               if (tlistdialog_save_form((TListDialog *)self->listDialog, (TDialog *)self)) {
                   tobject_destroy((TObject *)self);
                   return;
               }
           } else {
               tobject_destroy((TObject *)self);
               return;
           }
        */
    }

    /* TODO: tdialog_handle_event(&self->base, event); */

    /* Respond to broadcast messages */
    if (event->what == evBroadcast) {
        if (event->message.command == cmEditingForm) {
            if (self->prevData && event->message.infoPtr == self->prevData) {
                /* tv_clear_event(event); */
            }
        } else if (self->listDialog == event->message.infoPtr) {
            if (event->message.command == cmTopForm) {
                /* tv_clear_event(event); */
            } else if (event->message.command == cmCanCloseForm) {
                /* if (!tform_valid(self, cmClose)) tv_clear_event(event); */
            } else if (event->message.command == cmCloseForm) {
                /* tobject_destroy((TObject *)self); */
            }
        }
    }
}

int tform_valid(TForm *self, unsigned short command)
{
    unsigned short action = cmYes;
    if (command == cmClose) {
        if (tform_changed(self)) {
            /* TODO:
               tview_select(&self->base.base.base);
               action = messageBox("Form data has been modified. Save? ",
                                   mfYesNoCancel);
               -- handle cmYes (save), cmNo (abandon), else cancel --
            */
        } else {
            action = cmNo;
        }
    }
    if (action == cmYes) {
        /* TODO: return tdialog_valid(&self->base, command); */
        return 1;
    }
    return (action != cmCancel) ? 1 : 0;
}
