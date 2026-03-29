/*---------------------------------------------------------*/
/*                                                         */
/*   Fileview.h: Header file for fileview.c (C99)          */
/*                                                         */
/*---------------------------------------------------------*/

#ifndef FILEVIEW_H
#define FILEVIEW_H

#include <tvision/tv.h>

enum { hlChangeDir_fv = cmChangeDir };

typedef struct TLineCollection {
    TCollection base;
} TLineCollection;

TLineCollection *tlinecollection_init(TLineCollection *self, short lim, short delta);

typedef struct TFileViewer {
    TScroller base;
    char *fileName;
    TCollection *fileLines;
    int isValid;    /* Boolean */
} TFileViewer;

TFileViewer *tfileviewer_init(TFileViewer *self, const TRect *bounds,
                              TScrollBar *aHScrollBar, TScrollBar *aVScrollBar,
                              const char *aFileName);
void          tfileviewer_destroy(TFileViewer *self);
void          tfileviewer_draw(TFileViewer *self);
void          tfileviewer_read_file(TFileViewer *self, const char *fName);
void          tfileviewer_set_state(TFileViewer *self, unsigned short aState, int enable);
void          tfileviewer_scroll_draw(TFileViewer *self);
int           tfileviewer_valid(TFileViewer *self, unsigned short command);

typedef struct TFileWindow {
    TWindow base;
} TFileWindow;

TFileWindow *tfilewindow_init(TFileWindow *self, const char *fileName);

#endif /* FILEVIEW_H */
