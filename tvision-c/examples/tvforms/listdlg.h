/*-------------------------------------------------------*/
/*   Listdlg.h: Header for listdlg.c (C99)              */
/*-------------------------------------------------------*/

#ifndef LISTDLG_H
#define LISTDLG_H

#include <tvision/tv.h>
#include "datacoll.h"
#include "forms.h"

/* TODO: TSortedListBox not yet in library; using TListBox as base */
typedef struct TListKeyBox {
    TListBox base;
} TListKeyBox;

TListKeyBox *tlistkeybox_init(TListKeyBox *self, const TRect *bounds,
                              unsigned short aNumCols, TScrollBar *sb);
void  tlistkeybox_get_text(TListKeyBox *self, char *dest, short item, short maxLen);
void  tlistkeybox_new_list(TListKeyBox *self, TDataCollection *aList);

typedef struct TListDialog {
    TDialog          base;
    TDataCollection *dataCollection;
    char            *fileName;
    void            *formDataFile;  /* TResourceFile * */
    int              isValid;       /* Boolean */
    TListKeyBox     *list;
    int              modified;      /* Boolean */
} TListDialog;

TListDialog *tlistdialog_init(TListDialog *self, char *rezName, char *title);
void          tlistdialog_destroy(TListDialog *self);
void          tlistdialog_close(TListDialog *self);
void          tlistdialog_delete_selection(TListDialog *self);
TForm        *tlistdialog_editing_form(TListDialog *self);
void          tlistdialog_form_open(TListDialog *self, int newForm);
void          tlistdialog_handle_event(TListDialog *self, TEvent *event);
int           tlistdialog_save_list(TListDialog *self);
int           tlistdialog_save_form(TListDialog *self, TDialog *f);
void          tlistdialog_stack_on_prev(TListDialog *self, TDialog *f);
int           tlistdialog_valid(TListDialog *self, unsigned short command);

#endif /* LISTDLG_H */
