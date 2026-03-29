/*----------------------------------------------------------*/
/*   Turbo Vision TVEDIT header file (C99)                  */
/*----------------------------------------------------------*/

#ifndef TVEDIT_H
#define TVEDIT_H

#include <tvision/tv.h>

enum { cmChangeDrct = 102 };

/* Editor dialog codes (from original Turbo Vision editors.h) */
enum {
    edOutOfMemory   = 0,
    edReadError     = 1,
    edWriteError    = 2,
    edCreateError   = 3,
    edSaveModify    = 4,
    edSaveUntitled  = 5,
    edSaveAs        = 6,
    edFind          = 7,
    edSearchFailed  = 8,
    edReplace       = 9,
    edReplacePrompt = 10
};

typedef struct TEditorApp {
    TApplication base;
} TEditorApp;

void         teditorapp_init(TEditorApp *self, int argc, char **argv);
void         teditorapp_handle_event(TEditorApp *self, TEvent *event);
TMenuBar    *teditorapp_init_menu_bar(TRect r);
TStatusLine *teditorapp_init_status_line(TRect r);
void         teditorapp_out_of_memory(TEditorApp *self);

/* Private helpers */
void *teditorapp_open_editor(TEditorApp *self, const char *fileName, int visible);
void  teditorapp_file_open(TEditorApp *self);
void  teditorapp_file_new(TEditorApp *self);
void  teditorapp_change_dir(TEditorApp *self);

/* Dialog helpers */
unsigned short exec_dialog(TDialog *d, void *data);
TDialog       *create_find_dialog(void);
TDialog       *create_replace_dialog(void);
unsigned short do_edit_dialog(int dialog, ...);

#endif /* TVEDIT_H */
