/*------------------------------------------------------------*/
/* filename -       tchdrdlg.c                                */
/*                                                            */
/* function(s)                                                */
/*            TChDirDialog member functions                   */
/*------------------------------------------------------------*/

#include <tvision/dialogs.h>
#include <tvision/views.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <unistd.h>

/* Text constants */
static const char *changeDirTitle = "Change Directory";

/* TChDirDialog structure */
typedef struct TChDirDialog {
    TDialog dialog;
    void *dirList;      /* TDirListBox* */
    TInputLine *dirInput;
    TButton *okButton;
    TButton *chDirButton;
} TChDirDialog;

/* Forward declarations */
static void tchdrdialog_handle_event_impl(TView *self, TEvent *event);
static Boolean tchdrdialog_valid_impl(TView *self, ushort command);

/* Vtable for TChDirDialog */
static TGroupVTable tchdrdialog_vtable;
static Boolean tchdrdialog_vtable_inited = False;

static void trim_end_separator(char *path)
{
    int len = (int)strlen(path);
    if (len > 1 && (path[len - 1] == '/' || path[len - 1] == '\\'))
        path[len - 1] = '\0';
}

void tchdrdialog_init(TChDirDialog *self, ushort opts, ushort histId)
{
    TRect bounds = tv_rect(16, 2, 64, 20);
    tdialog_init(&self->dialog, bounds, changeDirTitle);
    self->dialog.window.group.view.options |= ofCenterX | ofCenterY;

    /* Install custom vtable */
    if (!tchdrdialog_vtable_inited) {
        memcpy(&tchdrdialog_vtable, self->dialog.window.group.view.base.vtable,
               sizeof(TGroupVTable));
        tchdrdialog_vtable.base.handleEvent = tchdrdialog_handle_event_impl;
        tchdrdialog_vtable.base.valid = tchdrdialog_valid_impl;
        tchdrdialog_vtable_inited = True;
    }
    self->dialog.window.group.view.base.vtable =
        (const TObjectVTable *)&tchdrdialog_vtable;

    self->dirList = NULL;

    /* Label for input */
    TLabel *lbl = (TLabel *)calloc(1, sizeof(TLabel));

    /* Create input line for directory */
    self->dirInput = (TInputLine *)calloc(1, sizeof(TInputLine));
    tinputline_init(self->dirInput, tv_rect(3, 3, 42, 4), 259);
    self->dirInput->view.growMode = gfGrowHiX;
    tlabel_init(lbl, tv_rect(2, 2, 23, 3), "Directory ~n~ame", (TView *)self->dirInput);
    tgroup_insert(&self->dialog.window.group, (TView *)self->dirInput);
    tgroup_insert(&self->dialog.window.group, (TView *)lbl);

    /* Pre-fill with current directory */
    char curDir[260];
    if (getcwd(curDir, sizeof(curDir)) != NULL && self->dirInput->data) {
        strncpy(self->dirInput->data, curDir, (size_t)self->dirInput->maxLen);
        self->dirInput->data[self->dirInput->maxLen] = '\0';
    }

    /* Create OK button */
    self->okButton = (TButton *)calloc(1, sizeof(TButton));
    tbutton_init(self->okButton, tv_rect(35, 6, 45, 8), "O~K~", cmOK, bfDefault);
    tgroup_insert(&self->dialog.window.group, (TView *)self->okButton);

    /* Create chdir button */
    self->chDirButton = (TButton *)calloc(1, sizeof(TButton));
    tbutton_init(self->chDirButton, tv_rect(35, 9, 45, 11), "~C~hdir", cmChangeDir, bfNormal);
    tgroup_insert(&self->dialog.window.group, (TView *)self->chDirButton);

    /* Revert button */
    TButton *revertBtn = (TButton *)calloc(1, sizeof(TButton));
    tbutton_init(revertBtn, tv_rect(35, 12, 45, 14), "~R~evert", cmRevert, bfNormal);
    tgroup_insert(&self->dialog.window.group, (TView *)revertBtn);

    /* Cancel button */
    TButton *cancelBtn = (TButton *)calloc(1, sizeof(TButton));
    tbutton_init(cancelBtn, tv_rect(35, 15, 45, 17), "Cancel", cmCancel, bfNormal);
    tgroup_insert(&self->dialog.window.group, (TView *)cancelBtn);

    tgroup_select_next(&self->dialog.window.group, False);

    (void)opts;
    (void)histId;
}

void tchdrdialog_destroy(TChDirDialog *self)
{
    /* Children are destroyed by the group */
    self->dirInput = NULL;
    self->okButton = NULL;
    self->chDirButton = NULL;
    tdialog_destroy(&self->dialog);
}

void tchdrdialog_handle_event(TChDirDialog *self, TEvent *event)
{
    tdialog_handle_event(&self->dialog, event);
    if (event->what == evCommand) {
        char curDir[260];
        switch (event->message.command) {
        case cmRevert:
            if (getcwd(curDir, sizeof(curDir)) == NULL)
                curDir[0] = '\0';
            if (self->dirInput && self->dirInput->data) {
                strncpy(self->dirInput->data, curDir,
                        (size_t)self->dirInput->maxLen);
                self->dirInput->data[self->dirInput->maxLen] = '\0';
                tview_draw_view(&self->dirInput->view);
            }
            event->what = evNothing;
            break;
        case cmChangeDir:
            /* Apply the directory change now */
            if (self->dirInput && self->dirInput->data) {
                char path[260];
                strncpy(path, self->dirInput->data, sizeof(path) - 1);
                path[sizeof(path) - 1] = '\0';
                trim_end_separator(path);
                if (chdir(path) != 0) {
                    tv_message_box("Invalid directory.", mfError | mfOKButton);
                } else {
                    /* Update input to show canonical path */
                    if (getcwd(curDir, sizeof(curDir)) != NULL) {
                        strncpy(self->dirInput->data, curDir,
                                (size_t)self->dirInput->maxLen);
                        self->dirInput->data[self->dirInput->maxLen] = '\0';
                        tview_draw_view(&self->dirInput->view);
                    }
                }
            }
            event->what = evNothing;
            break;
        default:
            break;
        }
    }
}

Boolean tchdrdialog_valid(TChDirDialog *self, ushort command)
{
    if (command != cmOK)
        return True;

    if (self->dirInput == NULL || self->dirInput->data == NULL)
        return False;

    char path[260];
    strncpy(path, self->dirInput->data, sizeof(path) - 1);
    path[sizeof(path) - 1] = '\0';
    trim_end_separator(path);

    if (chdir(path) != 0) {
        tv_message_box("Invalid directory.", mfError | mfOKButton);
        return False;
    }

    return True;
}

ushort tchdrdialog_data_size(TChDirDialog *self)
{
    (void)self;
    return 0;
}

void tchdrdialog_get_data(TChDirDialog *self, void *rec)
{
    (void)self;
    (void)rec;
}

void tchdrdialog_set_data(TChDirDialog *self, void *rec)
{
    (void)self;
    (void)rec;
}

static void tchdrdialog_handle_event_impl(TView *self, TEvent *event)
{
    tchdrdialog_handle_event((TChDirDialog *)self, event);
}

static Boolean tchdrdialog_valid_impl(TView *self, ushort command)
{
    return tchdrdialog_valid((TChDirDialog *)self, command);
}
