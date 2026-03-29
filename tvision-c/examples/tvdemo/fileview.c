/*---------------------------------------------------------*/
/*                                                         */
/*   Fileview.c: TFileViewer, TFileWindow (C99)            */
/*                                                         */
/*---------------------------------------------------------*/

#include <stdio.h>
#include <string.h>
#include <stdlib.h>

#include "tvcmds.h"
#include "fileview.h"

#define MAX_LINE_LENGTH 256

static short winNumber = 0;

/* String collection vtable for line collection (freeItem = free) */
static void linecollection_free_item(TCollection *self, void *item)
{
    (void)self;
    free(item);
}

static const TCollectionVTable linecollection_vtable = {
    linecollection_free_item,
    NULL,
    NULL
};

TLineCollection *tlinecollection_init(TLineCollection *self, short lim, short delta)
{
    if (!self) return NULL;
    tcollection_init(&self->base, lim, delta);
    self->base.vtable = &linecollection_vtable;
    return self;
}

/*
 * TFileViewer vtable overrides
 */
static void tfileviewer_destroy_impl(TObject *obj)
{
    tfileviewer_destroy((TFileViewer *)obj);
    tscroller_destroy(&((TFileViewer *)obj)->base);
}

static void tfileviewer_draw_impl(TView *self)
{
    tfileviewer_draw((TFileViewer *)self);
}

static void tfileviewer_set_state_impl(TView *self, ushort aState, Boolean enable)
{
    tfileviewer_set_state((TFileViewer *)self, aState, enable);
}

static Boolean tfileviewer_valid_impl(TView *self, ushort command)
{
    return tfileviewer_valid((TFileViewer *)self, command);
}

static TViewVTable tfileviewer_vtable_inst;

static void tfileviewer_set_vtable(TFileViewer *self)
{
    if (tfileviewer_vtable_inst.base.destroy == NULL) {
        memcpy(&tfileviewer_vtable_inst, self->base.view.base.vtable, sizeof(TViewVTable));
        tfileviewer_vtable_inst.base.destroy = tfileviewer_destroy_impl;
        tfileviewer_vtable_inst.draw = tfileviewer_draw_impl;
        tfileviewer_vtable_inst.setState = tfileviewer_set_state_impl;
        tfileviewer_vtable_inst.valid = tfileviewer_valid_impl;
    }
    self->base.view.base.vtable = (const TObjectVTable *)&tfileviewer_vtable_inst;
}

TFileViewer *tfileviewer_init(TFileViewer *self, const TRect *bounds,
                              TScrollBar *aHScrollBar, TScrollBar *aVScrollBar,
                              const char *aFileName)
{
    if (!self) return NULL;
    tscroller_init(&self->base, *bounds, aHScrollBar, aVScrollBar);
    tfileviewer_set_vtable(self);
    self->base.view.growMode = gfGrowHiX | gfGrowHiY;
    self->isValid = 1;
    self->fileName = NULL;
    self->fileLines = NULL;
    tfileviewer_read_file(self, aFileName);
    return self;
}

void tfileviewer_destroy(TFileViewer *self)
{
    free(self->fileName);
    self->fileName = NULL;
    if (self->fileLines) {
        tcollection_destroy(self->fileLines);
        free(self->fileLines);
        self->fileLines = NULL;
    }
}

void tfileviewer_draw(TFileViewer *self)
{
    TDrawBuffer b;
    TColorAttr c = tview_map_color(&self->base.view, 1);

    tdrawbuffer_init(&b);
    for (short i = 0; i < self->base.view.size.y; i++) {
        tdrawbuffer_move_char(&b, 0, ' ', c, (ushort)self->base.view.size.x);
        if (self->fileLines &&
            self->base.delta.y + i < tcollection_get_count(self->fileLines)) {
            char *p = (char *)tcollection_at(self->fileLines,
                self->base.delta.y + i);
            if (p) {
                tdrawbuffer_move_str(&b, 0, tv_sv(p), c,
                    (ushort)self->base.view.size.x, (ushort)self->base.delta.x);
            }
        }
        tview_write_buf(&self->base.view, 0, i, (short)self->base.view.size.x, 1, b.data);
    }
    tdrawbuffer_destroy(&b);
}

void tfileviewer_scroll_draw(TFileViewer *self)
{
    tscroller_scroll_draw(&self->base);
    tfileviewer_draw(self);
}

void tfileviewer_read_file(TFileViewer *self, const char *fName)
{
    FILE *fp;
    char line[MAX_LINE_LENGTH];

    free(self->fileName);
    self->fileName = NULL;
    self->base.limit.x = 0;

    if (fName) {
        size_t len = strlen(fName);
        self->fileName = (char *)malloc(len + 1);
        if (self->fileName)
            strcpy(self->fileName, fName);
    }

    /* Create the line collection */
    if (self->fileLines) {
        tcollection_destroy(self->fileLines);
        free(self->fileLines);
    }
    self->fileLines = (TCollection *)calloc(1, sizeof(TLineCollection));
    tlinecollection_init((TLineCollection *)self->fileLines, 5, 5);

    fp = fopen(fName, "r");
    if (!fp) {
        self->isValid = 0;
    } else {
        while (fgets(line, sizeof(line), fp)) {
            /* Strip trailing newline */
            size_t slen = strlen(line);
            while (slen > 0 && (line[slen - 1] == '\n' || line[slen - 1] == '\r'))
                line[--slen] = '\0';
            {
                int w = tv_strwidth(tv_sv(line));
                if (w > self->base.limit.x)
                    self->base.limit.x = w;
            }
            tcollection_insert(self->fileLines, tv_new_str(line));
        }
        self->isValid = 1;
        fclose(fp);
    }
    self->base.limit.y = tcollection_get_count(self->fileLines);
}

void tfileviewer_set_state(TFileViewer *self, unsigned short aState, int enable)
{
    tscroller_set_state(&self->base, aState, enable);
    if (enable && (aState & sfExposed))
        tscroller_set_limit(&self->base, self->base.limit.x, self->base.limit.y);
}

int tfileviewer_valid(TFileViewer *self, unsigned short command)
{
    (void)command;
    return self->isValid;
}

TFileWindow *tfilewindow_init(TFileWindow *self, const char *fileName)
{
    TRect r, ir;
    TScrollBar *hsb, *vsb;

    if (!self) return NULL;

    r = tview_get_extent(&tprogram_desktop->group.view);
    twindow_init(&self->base, r, fileName, winNumber++);

    self->base.group.view.options |= ofTileable;

    /* Create horizontal scroll bar */
    ir = tview_get_extent(&self->base.group.view);
    {
        TRect hsbr = tv_rect(ir.a.x + 1, ir.b.y - 1, ir.b.x - 1, ir.b.y);
        hsb = (TScrollBar *)calloc(1, sizeof(TScrollBar));
        tscrollbar_init(hsb, hsbr);
        hsb->view.options |= sbHandleKeyboard;
        hsb->view.growMode = gfGrowLoY | gfGrowHiX | gfGrowHiY;
        tgroup_insert(&self->base.group, (TView *)hsb);
    }

    /* Create vertical scroll bar */
    {
        TRect vsbr = tv_rect(ir.b.x - 1, ir.a.y + 1, ir.b.x, ir.b.y - 1);
        vsb = (TScrollBar *)calloc(1, sizeof(TScrollBar));
        tscrollbar_init(vsb, vsbr);
        vsb->view.options |= sbHandleKeyboard;
        vsb->view.growMode = gfGrowLoX | gfGrowHiX | gfGrowHiY;
        tgroup_insert(&self->base.group, (TView *)vsb);
    }

    tv_rect_grow(&ir, -1, -1);
    {
        TFileViewer *fv = tfileviewer_init(
            (TFileViewer *)calloc(1, sizeof(TFileViewer)),
            &ir, hsb, vsb, fileName);
        tgroup_insert(&self->base.group, (TView *)fv);
    }

    return self;
}
