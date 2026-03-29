/*----------------------------------------------------------*/
/*   tvedit2.c: exec_dialog, create find/replace dialogs    */
/*----------------------------------------------------------*/

#include <stdlib.h>
#include <string.h>

#include "tvedit.h"

/* TFileDialog layout - must match tfildlg.c */
typedef struct TFileDialog {
    TDialog dialog;
    char wildCard[260];
    const char *directory;
    TInputLine *fileInput;
    void *fileList;
} TFileDialog;
extern void tfiledialog_get_filename(TFileDialog *self, char *s);

unsigned short exec_dialog(TDialog *d, void *data)
{
    TView *p = tprogram_valid_view(tprogram_application, (TView *)d);
    if (p == NULL)
        return cmCancel;

    /* For file dialogs, set the input data if provided */
    if (data != NULL) {
        TFileDialog *fd = (TFileDialog *)d;
        if (fd->fileInput && fd->fileInput->data) {
            char *fname = (char *)data;
            strncpy(fd->fileInput->data, fname, (size_t)fd->fileInput->maxLen);
            fd->fileInput->data[fd->fileInput->maxLen] = '\0';
        }
    }

    ushort result = tgroup_exec_view(&tprogram_desktop->group, p);

    if (result != cmCancel && data != NULL) {
        /* Get filename back from file dialog */
        TFileDialog *fd = (TFileDialog *)d;
        if (fd->fileInput && fd->fileInput->data) {
            strcpy((char *)data, fd->fileInput->data);
        }
    }

    /* Destroy the dialog */
    TGroup *owner = (TGroup *)p->owner;
    if (owner)
        tgroup_remove(owner, p);
    free(d);

    return result;
}

TDialog *create_find_dialog(void)
{
    TDialog *d = (TDialog *)calloc(1, sizeof(TDialog));
    tdialog_init(d, tv_rect(0, 0, 38, 12), "Find");
    d->window.group.view.options |= ofCenterX | ofCenterY;

    TInputLine *control = (TInputLine *)calloc(1, sizeof(TInputLine));
    tinputline_init(control, tv_rect(3, 3, 32, 4), 80);
    tgroup_insert(&d->window.group, (TView *)control);

    TLabel *lbl = (TLabel *)calloc(1, sizeof(TLabel));
    tlabel_init(lbl, tv_rect(2, 2, 15, 3), "~T~ext to find", (TView *)control);
    tgroup_insert(&d->window.group, (TView *)lbl);

    THistory *hist = (THistory *)calloc(1, sizeof(THistory));
    thistory_init(hist, tv_rect(32, 3, 35, 4), control, 10);
    tgroup_insert(&d->window.group, (TView *)hist);

    TCheckBoxes *cb = (TCheckBoxes *)calloc(1, sizeof(TCheckBoxes));
    tcheckboxes_init(cb, tv_rect(3, 5, 35, 7),
        tsitem_create("~C~ase sensitive",
        tsitem_create("~W~hole words only", NULL)));
    tgroup_insert(&d->window.group, (TView *)cb);

    TButton *ok = (TButton *)calloc(1, sizeof(TButton));
    tbutton_init(ok, tv_rect(14, 9, 24, 11), "O~K~", cmOK, bfDefault);
    tgroup_insert(&d->window.group, (TView *)ok);

    TButton *cancel = (TButton *)calloc(1, sizeof(TButton));
    tbutton_init(cancel, tv_rect(26, 9, 36, 11), "Cancel", cmCancel, bfNormal);
    tgroup_insert(&d->window.group, (TView *)cancel);

    tgroup_select_next(&d->window.group, False);
    return d;
}

TDialog *create_replace_dialog(void)
{
    TDialog *d = (TDialog *)calloc(1, sizeof(TDialog));
    tdialog_init(d, tv_rect(0, 0, 40, 16), "Replace");
    d->window.group.view.options |= ofCenterX | ofCenterY;

    /* Text to find */
    TInputLine *findCtrl = (TInputLine *)calloc(1, sizeof(TInputLine));
    tinputline_init(findCtrl, tv_rect(3, 3, 34, 4), 80);
    tgroup_insert(&d->window.group, (TView *)findCtrl);

    TLabel *findLbl = (TLabel *)calloc(1, sizeof(TLabel));
    tlabel_init(findLbl, tv_rect(2, 2, 15, 3), "~T~ext to find", (TView *)findCtrl);
    tgroup_insert(&d->window.group, (TView *)findLbl);

    THistory *findHist = (THistory *)calloc(1, sizeof(THistory));
    thistory_init(findHist, tv_rect(34, 3, 37, 4), findCtrl, 10);
    tgroup_insert(&d->window.group, (TView *)findHist);

    /* New text */
    TInputLine *replCtrl = (TInputLine *)calloc(1, sizeof(TInputLine));
    tinputline_init(replCtrl, tv_rect(3, 6, 34, 7), 80);
    tgroup_insert(&d->window.group, (TView *)replCtrl);

    TLabel *replLbl = (TLabel *)calloc(1, sizeof(TLabel));
    tlabel_init(replLbl, tv_rect(2, 5, 12, 6), "~N~ew text", (TView *)replCtrl);
    tgroup_insert(&d->window.group, (TView *)replLbl);

    THistory *replHist = (THistory *)calloc(1, sizeof(THistory));
    thistory_init(replHist, tv_rect(34, 6, 37, 7), replCtrl, 11);
    tgroup_insert(&d->window.group, (TView *)replHist);

    /* Options */
    TCheckBoxes *cb = (TCheckBoxes *)calloc(1, sizeof(TCheckBoxes));
    tcheckboxes_init(cb, tv_rect(3, 8, 37, 12),
        tsitem_create("~C~ase sensitive",
        tsitem_create("~W~hole words only",
        tsitem_create("~P~rompt on replace",
        tsitem_create("~R~eplace all", NULL)))));
    tgroup_insert(&d->window.group, (TView *)cb);

    /* Buttons */
    TButton *ok = (TButton *)calloc(1, sizeof(TButton));
    tbutton_init(ok, tv_rect(17, 13, 27, 15), "O~K~", cmOK, bfDefault);
    tgroup_insert(&d->window.group, (TView *)ok);

    TButton *cancel = (TButton *)calloc(1, sizeof(TButton));
    tbutton_init(cancel, tv_rect(28, 13, 38, 15), "Cancel", cmCancel, bfNormal);
    tgroup_insert(&d->window.group, (TView *)cancel);

    tgroup_select_next(&d->window.group, False);
    return d;
}
