/*----------------------------------------------------------*/
/*   tvedit1.c: main, constructor, file ops, handleEvent    */
/*----------------------------------------------------------*/

#include <stdlib.h>
#include <string.h>
#include <stdio.h>

#include "tvedit.h"

/* TEditWindow is defined in teditwnd.c; we need the struct layout */
typedef struct TEditWindow {
    TWindow window;
    void *editor; /* TEditor* */
} TEditWindow;
extern void teditwnd_init(TEditWindow *self, TRect bounds, const char *fileName, int aNumber);

/* TFileDialog is defined in tfildlg.c */
typedef struct TFileDialog {
    TDialog dialog;
    char wildCard[260];
    const char *directory;
    void *fileInput;
    void *fileList;
} TFileDialog;
extern void tfiledialog_init(TFileDialog *self, TStringView aWildCard, TStringView aTitle,
                              ushort aOptions, uchar histId);
extern void tfiledialog_get_filename(TFileDialog *self, char *s);

/* TChDirDialog is defined in tchdrdlg.c */
typedef struct TChDirDialog {
    TDialog dialog;
    void *dirList;
    void *dirInput;
    void *okButton;
    void *chDirButton;
} TChDirDialog;
extern void tchdrdialog_init(TChDirDialog *self, ushort opts, ushort histId);

/* Editor dialog callback pointer from teditor1.c */
extern ushort (*teditor_editor_dialog)(int, ...);

void *teditorapp_open_editor(TEditorApp *self, const char *fileName, int visible)
{
    TRect r = tview_get_extent(&tprogram_desktop->group.view);
    TEditWindow *ew = (TEditWindow *)calloc(1, sizeof(TEditWindow));
    if (!ew)
        return NULL;
    teditwnd_init(ew, r, fileName, wnNoNumber);
    TView *p = tprogram_valid_view(&self->base.program, (TView *)ew);
    if (p == NULL) {
        free(ew);
        return NULL;
    }
    if (!visible)
        tview_hide(p);
    tgroup_insert(&tprogram_desktop->group, p);
    return ew;
}

void teditorapp_file_open(TEditorApp *self)
{
    char fileName[260];
    strcpy(fileName, "*.*");

    TFileDialog *fd = (TFileDialog *)calloc(1, sizeof(TFileDialog));
    tfiledialog_init(fd, tv_sv("*.*"), tv_sv("Open file"), fdOpenButton, 100);

    ushort result = exec_dialog((TDialog *)fd, fileName);
    if (result != cmCancel) {
        teditorapp_open_editor(self, fileName, 1);
    }
}

void teditorapp_file_new(TEditorApp *self)
{
    teditorapp_open_editor(self, NULL, 1);
}

void teditorapp_change_dir(TEditorApp *self)
{
    (void)self;
    TChDirDialog *cd = (TChDirDialog *)calloc(1, sizeof(TChDirDialog));
    tchdrdialog_init(cd, cdNormal, 0);
    exec_dialog((TDialog *)cd, NULL);
}

void teditorapp_handle_event(TEditorApp *self, TEvent *event)
{
    tapplication_handle_event(&self->base, event);
    if (event->what != evCommand)
        return;
    switch (event->message.command) {
    case cmOpen:
        teditorapp_file_open(self);
        break;
    case cmNew:
        teditorapp_file_new(self);
        break;
    case cmChangeDrct:
        teditorapp_change_dir(self);
        break;
    default:
        return;
    }
    event->what = evNothing;
}

/* Vtable-compatible handleEvent wrapper */
static void teditorapp_handle_event_impl(TView *self, TEvent *event)
{
    teditorapp_handle_event((TEditorApp *)self, event);
}

/* Custom vtable with overridden handleEvent */
static TGroupVTable teditorapp_vtable;

static void teditorapp_install_vtable(TApplication *app)
{
    memcpy(&teditorapp_vtable, app->program.group.view.base.vtable,
           sizeof(TGroupVTable));
    teditorapp_vtable.base.handleEvent = teditorapp_handle_event_impl;
    app->program.group.view.base.vtable =
        (const TObjectVTable *)&teditorapp_vtable;
}

int main(int argc, char **argv)
{
    TEditorApp edApp;
    memset(&edApp, 0, sizeof(edApp));

    tapplication_init_ex(&edApp.base,
        teditorapp_init_status_line,
        teditorapp_init_menu_bar,
        NULL);
    teditorapp_install_vtable(&edApp.base);

    /* Set the editor dialog callback */
    teditor_editor_dialog = do_edit_dialog;

    /* Open files specified on command line */
    int i = 1;
    while (i < argc) {
        teditorapp_open_editor(&edApp, argv[i], 1);
        i++;
    }

    /* Cascade if multiple files opened */
    if (argc > 2)
        tapplication_cascade(&edApp.base);

    tapplication_run(&edApp.base);
    tapplication_destroy(&edApp.base);
    return 0;
}
