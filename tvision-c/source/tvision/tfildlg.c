/*------------------------------------------------------------*/
/* filename -       tfildlg.c                                 */
/*                                                            */
/* function(s)                                                */
/*            TFileDialog member functions                    */
/*------------------------------------------------------------*/

#include <tvision/dialogs.h>
#include <tvision/views.h>
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <dirent.h>
#include <sys/stat.h>
#include <unistd.h>

/* TFileDialog - file selection dialog */
typedef struct TFileDialog {
    TDialog dialog;
    char wildCard[260];
    const char *directory;
    TInputLine *fileInput;
    void *fileList;    /* TFileList* - not yet fully implemented */
} TFileDialog;

/* Forward declarations */
static void tfiledialog_handle_event_impl(TView *self, TEvent *event);
static Boolean tfiledialog_valid_impl(TView *self, ushort command);

/* Vtable for TFileDialog */
static TGroupVTable tfiledialog_vtable;
static Boolean tfiledialog_vtable_inited = False;

void tfiledialog_init(TFileDialog *self, TStringView aWildCard, TStringView aTitle,
                      ushort aOptions, uchar histId)
{
    TRect bounds = tv_rect(15, 1, 64, 20);
    tdialog_init(&self->dialog, bounds, aTitle.str);
    self->dialog.window.group.view.options |= ofCenterX | ofCenterY;
    self->directory = "";

    /* Install custom vtable */
    if (!tfiledialog_vtable_inited) {
        memcpy(&tfiledialog_vtable, self->dialog.window.group.view.base.vtable,
               sizeof(TGroupVTable));
        tfiledialog_vtable.base.handleEvent = tfiledialog_handle_event_impl;
        tfiledialog_vtable.base.valid = tfiledialog_valid_impl;
        tfiledialog_vtable_inited = True;
    }
    self->dialog.window.group.view.base.vtable =
        (const TObjectVTable *)&tfiledialog_vtable;

    /* Copy wildcard */
    size_t len = aWildCard.len;
    if (len >= sizeof(self->wildCard))
        len = sizeof(self->wildCard) - 1;
    memcpy(self->wildCard, aWildCard.str, len);
    self->wildCard[len] = '\0';

    self->fileInput = NULL;
    self->fileList = NULL;

    /* Create label */
    TLabel *lbl = (TLabel *)calloc(1, sizeof(TLabel));
    TInputLine *inp = (TInputLine *)calloc(1, sizeof(TInputLine));
    tinputline_init(inp, tv_rect(3, 3, 44, 4), 259);
    self->fileInput = inp;
    tlabel_init(lbl, tv_rect(2, 2, 15, 3), "~N~ame", (TView *)inp);
    tgroup_insert(&self->dialog.window.group, (TView *)inp);
    tgroup_insert(&self->dialog.window.group, (TView *)lbl);

    /* History */
    THistory *hist = (THistory *)calloc(1, sizeof(THistory));
    thistory_init(hist, tv_rect(44, 3, 47, 4), inp, histId);
    tgroup_insert(&self->dialog.window.group, (TView *)hist);

    /* Buttons */
    int buttonY = 16;
    if (aOptions & fdOpenButton) {
        TButton *btn = (TButton *)calloc(1, sizeof(TButton));
        tbutton_init(btn, tv_rect(35, 6, 46, 8), "~O~pen", cmFileOpen, bfDefault);
        tgroup_insert(&self->dialog.window.group, (TView *)btn);
    }
    if (aOptions & fdOKButton) {
        TButton *btn = (TButton *)calloc(1, sizeof(TButton));
        tbutton_init(btn, tv_rect(35, 6, 46, 8), "O~K~", cmOK, bfDefault);
        tgroup_insert(&self->dialog.window.group, (TView *)btn);
    }
    if (aOptions & fdReplaceButton) {
        TButton *btn = (TButton *)calloc(1, sizeof(TButton));
        tbutton_init(btn, tv_rect(35, 9, 46, 11), "~R~eplace", cmFileReplace, bfNormal);
        tgroup_insert(&self->dialog.window.group, (TView *)btn);
    }
    if (aOptions & fdClearButton) {
        TButton *btn = (TButton *)calloc(1, sizeof(TButton));
        tbutton_init(btn, tv_rect(35, 12, 46, 14), "~C~lear", cmFileClear, bfNormal);
        tgroup_insert(&self->dialog.window.group, (TView *)btn);
    }

    /* Always add Cancel */
    TButton *cancel = (TButton *)calloc(1, sizeof(TButton));
    tbutton_init(cancel, tv_rect(35, buttonY, 46, buttonY + 2), "Cancel", cmCancel, bfNormal);
    tgroup_insert(&self->dialog.window.group, (TView *)cancel);

    /* Pre-fill input with wildcard */
    if (inp->data) {
        strncpy(inp->data, self->wildCard, (size_t)inp->maxLen);
        inp->data[inp->maxLen] = '\0';
    }

    tgroup_select_next(&self->dialog.window.group, False);

    (void)buttonY;
}

void tfiledialog_destroy(TFileDialog *self)
{
    tdialog_destroy(&self->dialog);
}

void tfiledialog_handle_event(TFileDialog *self, TEvent *event)
{
    tdialog_handle_event(&self->dialog, event);
    if (event->what == evCommand) {
        switch (event->message.command) {
        case cmFileOpen:
        case cmFileReplace:
        case cmFileClear:
            /* End modal with cmOK so caller gets a non-cancel result */
            tview_end_modal(&self->dialog.window.group.view, event->message.command);
            event->what = evNothing;
            break;
        default:
            break;
        }
    } else if (event->what == evBroadcast &&
               event->message.command == cmFileDoubleClicked) {
        event->what = evCommand;
        event->message.command = cmOK;
        tgroup_put_event(&self->dialog.window.group, event);
        event->what = evNothing;
    }
}

void tfiledialog_get_filename(TFileDialog *self, char *s)
{
    if (self->fileInput && self->fileInput->data)
        strcpy(s, self->fileInput->data);
    else
        strcpy(s, self->wildCard);
}

Boolean tfiledialog_valid(TFileDialog *self, ushort command)
{
    if (command == 0)
        return True;
    return tdialog_valid(&self->dialog, command);
}

static void tfiledialog_handle_event_impl(TView *self, TEvent *event)
{
    tfiledialog_handle_event((TFileDialog *)self, event);
}

static Boolean tfiledialog_valid_impl(TView *self, ushort command)
{
    return tfiledialog_valid((TFileDialog *)self, command);
}
