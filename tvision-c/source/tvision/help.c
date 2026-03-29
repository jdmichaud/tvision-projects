/*------------------------------------------------------------*/
/* filename -       help.c                                    */
/*                                                            */
/* function(s)                                                */
/*            THelpViewer member functions                    */
/*            THelpWindow member functions                    */
/*------------------------------------------------------------*/

#include <tvision/views.h>
#include <tvision/dialogs.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* THelpTopic - represents a help topic */
typedef struct THelpTopic {
    char *text;
    int numLines;
    int longestLine;
} THelpTopic;

/* THelpFile - represents a help file */
typedef struct THelpFile {
    FILE *stream;
} THelpFile;

/* THelpViewer - scrolling viewer for help text */
typedef struct THelpViewer {
    TScroller scroller;
    THelpFile *hFile;
    THelpTopic *topic;
    short selected;
} THelpViewer;

/* THelpWindow - window containing help viewer */
typedef struct THelpWindow {
    TWindow window;
    THelpViewer *viewer;
} THelpWindow;

/* Text constants */
static const char *helpWinTitle = "Help";
static const char *invalidContext = "\n No help available in this context.";

/* THelpTopic functions */
static THelpTopic *thelptopic_create(void)
{
    THelpTopic *t = (THelpTopic *)malloc(sizeof(THelpTopic));
    if (t) {
        t->text = NULL;
        t->numLines = 0;
        t->longestLine = 0;
    }
    return t;
}

static void thelptopic_destroy(THelpTopic *t)
{
    if (t) {
        free(t->text);
        free(t);
    }
}

/* THelpFile functions */
static THelpFile *thelpfile_create(const char *fileName)
{
    THelpFile *hf = (THelpFile *)malloc(sizeof(THelpFile));
    if (hf) {
        if (fileName && *fileName)
            hf->stream = fopen(fileName, "rb");
        else
            hf->stream = NULL;
    }
    return hf;
}

static void thelpfile_destroy(THelpFile *hf)
{
    if (hf) {
        if (hf->stream)
            fclose(hf->stream);
        free(hf);
    }
}

static THelpTopic *thelpfile_get_topic(THelpFile *hf, ushort context)
{
    (void)hf;
    (void)context;
    /* Simplified: return a topic with the "no help" message */
    THelpTopic *t = thelptopic_create();
    if (t) {
        t->text = strdup(invalidContext);
        t->numLines = 1;
        t->longestLine = (int)strlen(invalidContext);
    }
    return t;
}

/* THelpViewer functions */
void thelpviewer_init(THelpViewer *self, TRect bounds,
                      TScrollBar *aHScrollBar, TScrollBar *aVScrollBar,
                      THelpFile *aHelpFile, ushort context)
{
    tscroller_init(&self->scroller, bounds, aHScrollBar, aVScrollBar);
    self->scroller.view.options |= ofSelectable;
    self->scroller.view.growMode = gfGrowHiX | gfGrowHiY;
    self->hFile = aHelpFile;
    self->topic = thelpfile_get_topic(aHelpFile, context);
    self->selected = 1;
    if (self->topic)
        tscroller_set_limit(&self->scroller, self->topic->longestLine,
                            self->topic->numLines);
}

void thelpviewer_destroy(THelpViewer *self)
{
    thelpfile_destroy(self->hFile);
    thelptopic_destroy(self->topic);
    tscroller_destroy(&self->scroller);
}

void thelpviewer_draw(THelpViewer *self)
{
    /* Simplified draw - in full version would render help text with
       keyword highlighting */
    (void)self;
}

void thelpviewer_handle_event(THelpViewer *self, TEvent *event)
{
    tscroller_handle_event(&self->scroller, event);
}

/* THelpWindow functions */
void thelpwindow_init(THelpWindow *self, TRect bounds,
                      const char *fileName, ushort context)
{
    twindow_init(&self->window, bounds, helpWinTitle, wnNoNumber);
    self->window.group.view.options |= ofCenterX | ofCenterY;

    /* Create help file and viewer */
    THelpFile *hf = thelpfile_create(fileName);

    TRect r = tview_get_extent(&self->window.group.view);
    r.a.x += 1; r.a.y += 1;
    r.b.x -= 1; r.b.y -= 1;

    self->viewer = (THelpViewer *)malloc(sizeof(THelpViewer));
    if (self->viewer)
        thelpviewer_init(self->viewer, r, NULL, NULL, hf, context);
}

void thelpwindow_destroy(THelpWindow *self)
{
    if (self->viewer) {
        thelpviewer_destroy(self->viewer);
        free(self->viewer);
        self->viewer = NULL;
    }
    twindow_destroy(&self->window);
}

/* helpWinTitle and invalidContext used above */
