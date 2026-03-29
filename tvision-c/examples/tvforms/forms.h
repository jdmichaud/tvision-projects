/*-------------------------------------------------------*/
/*   Forms.h: Header for forms.c (C99)                   */
/*-------------------------------------------------------*/

#ifndef FORMS_H
#define FORMS_H

#include <tvision/tv.h>

typedef struct TForm {
    TDialog       base;
    void         *listDialog;   /* TListDialog * */
    void         *prevData;
    unsigned short keyWidth;
} TForm;

TForm *tform_init(TForm *self, const TRect *bounds, const char *aTitle);
int    tform_changed(TForm *self);
void   tform_handle_event(TForm *self, TEvent *event);
int    tform_valid(TForm *self, unsigned short command);

#endif /* FORMS_H */
