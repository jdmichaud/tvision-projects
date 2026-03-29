/*---------------------------------------------------------*/
/*                                                         */
/*   Mousedlg.h : Header file for mousedlg.c (C99)        */
/*                                                         */
/*---------------------------------------------------------*/

#ifndef MOUSEDLG_H
#define MOUSEDLG_H

#include <tvision/tv.h>

typedef struct TClickTester {
    TStaticText base;
    char clicked;
} TClickTester;

TClickTester *tclicktester_init(TClickTester *self, TRect *r, const char *aText);
void           tclicktester_handle_event(TClickTester *self, TEvent *event);
void           tclicktester_draw(TClickTester *self);

typedef struct TMouseDialog {
    TDialog     base;
    TScrollBar *mouseScrollBar;
    short       oldDelay;
} TMouseDialog;

TMouseDialog *tmousedialog_init(TMouseDialog *self);
void           tmousedialog_handle_event(TMouseDialog *self, TEvent *event);

#endif /* MOUSEDLG_H */
