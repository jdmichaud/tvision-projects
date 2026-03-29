/*------------------------------------------------------------*/
/* filename -       tdialog.c                                 */
/*                                                            */
/* function(s)                                                */
/*                  TDialog member functions                  */
/*------------------------------------------------------------*/

#include <tvision/tv.h>
#include <stdlib.h>
#include <string.h>

/* TDialog::handleEvent */
void tdialog_handle_event(TDialog *self, TEvent *event)
{
    TWindow *win = &self->window;

    /* Call TWindow::handleEvent first */
    twindow_handle_event(win, event);

    switch (event->what)
    {
    case evKeyDown:
        switch (event->keyDown.keyCode)
        {
        case kbEsc:
            event->what = evCommand;
            event->message.command = cmCancel;
            event->message.infoPtr = NULL;
            /* putEvent */
            if (win->group.view.owner != NULL)
                tgroup_put_event((TGroup *)win->group.view.owner, event);
            /* clearEvent */
            event->what = evNothing;
            event->message.infoPtr = self;
            break;
        case kbEnter:
            event->what = evBroadcast;
            event->message.command = cmDefault;
            event->message.infoPtr = NULL;
            if (win->group.view.owner != NULL)
                tgroup_put_event((TGroup *)win->group.view.owner, event);
            event->what = evNothing;
            event->message.infoPtr = self;
            break;
        }
        break;

    case evCommand:
        switch (event->message.command)
        {
        case cmOK:
        case cmCancel:
        case cmYes:
        case cmNo:
            if ((win->group.view.state & sfModal) != 0)
            {
                tgroup_end_modal(&win->group, event->message.command);
                event->what = evNothing;
                event->message.infoPtr = self;
            }
            break;
        }
        break;
    }
}

/* TDialog::valid */
Boolean tdialog_valid(TDialog *self, ushort command)
{
    if (command == cmCancel)
        return True;
    else
        return tgroup_valid(&self->window.group, command);
}

/* Dialog palettes: map dialog-level indices to application-level indices.
 * Matches C++ cpGrayDialog, cpBlueDialog, cpCyanDialog (32 entries each) */
static const uchar cpGrayDialog[] = {
    0x20, 0x21, 0x22, 0x23, 0x24, 0x25, 0x26, 0x27,
    0x28, 0x29, 0x2A, 0x2B, 0x2C, 0x2D, 0x2E, 0x2F,
    0x30, 0x31, 0x32, 0x33, 0x34, 0x35, 0x36, 0x37,
    0x38, 0x39, 0x3A, 0x3B, 0x3C, 0x3D, 0x3E, 0x3F
};
static const uchar cpBlueDialog[] = {
    0x40, 0x41, 0x42, 0x43, 0x44, 0x45, 0x46, 0x47,
    0x48, 0x49, 0x4A, 0x4B, 0x4C, 0x4D, 0x4E, 0x4F,
    0x50, 0x51, 0x52, 0x53, 0x54, 0x55, 0x56, 0x57,
    0x58, 0x59, 0x5A, 0x5B, 0x5C, 0x5D, 0x5E, 0x5F
};
static const uchar cpCyanDialog[] = {
    0x60, 0x61, 0x62, 0x63, 0x64, 0x65, 0x66, 0x67,
    0x68, 0x69, 0x6A, 0x6B, 0x6C, 0x6D, 0x6E, 0x6F,
    0x70, 0x71, 0x72, 0x73, 0x74, 0x75, 0x76, 0x77,
    0x78, 0x79, 0x7A, 0x7B, 0x7C, 0x7D, 0x7E, 0x7F
};
static const uchar *dialogPalettes[] = { cpBlueDialog, cpCyanDialog, cpGrayDialog };

/* TDialog constructor */
void tdialog_init(TDialog *self, TRect bounds, const char *aTitle)
{
    twindow_init(&self->window, bounds, aTitle, wnNoNumber);
    tdialog_set_vtable(self);
    self->window.group.view.growMode = 0;
    self->window.flags = wfMove | wfClose;
    self->window.palette = dpGrayDialog;
    self->window.group.view.palette = dialogPalettes[self->window.palette];
    self->window.group.view.paletteLen = 32;
}

/* TDialog destructor */
void tdialog_destroy(TDialog *self)
{
    twindow_destroy(&self->window);
}
