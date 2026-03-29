/*------------------------------------------------------------*/
/* filename -       tfiledtr.c                                */
/*                                                            */
/* function(s)                                                */
/*            TFileEditor member functions                    */
/*------------------------------------------------------------*/

#include <tvision/editors.h>
#include <tvision/views.h>
#include <tvision/dialogs.h>
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <limits.h>

/* Editor dialog IDs */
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

/* Externs from teditor1.c */
extern ushort teditor_editor_flags;
extern ushort (*teditor_editor_dialog)(int, ...);
extern Boolean teditor_is_clipboard(TEditor *self);

/* TFileEditor structure */
typedef struct TFileEditor {
    TEditor editor;
    char fileName[260]; /* MAXPATH */
} TFileEditor;

/* Forward declarations */
static void tfiledtr_handle_event_impl(TView *self, TEvent *event);
static Boolean tfiledtr_valid_impl(TView *self, ushort command);
static Boolean tfiledtr_save_file(TFileEditor *self);
Boolean tfiledtr_save(TFileEditor *self);
Boolean tfiledtr_save_as(TFileEditor *self);

/* Vtable for TFileEditor - extends teditor's vtable */
static TViewVTable tfiledtr_vtable;
static Boolean tfiledtr_vtable_inited = False;

static Boolean tfiledtr_load_file(TFileEditor *self)
{
    FILE *f = fopen(self->fileName, "rb");
    if (f == NULL) {
        teditor_set_buf_len(&self->editor, 0);
        return True; /* New file */
    }

    fseek(f, 0, SEEK_END);
    long fSize = ftell(f);
    fseek(f, 0, SEEK_SET);

    if (fSize < 0 || (unsigned long)fSize > UINT_MAX - 0x1F) {
        fclose(f);
        if (teditor_editor_dialog)
            teditor_editor_dialog(edReadError, self->fileName);
        return False;
    }

    /* Ensure buffer is large enough */
    uint newSize = (uint)fSize + 0x1000;
    newSize = (newSize + 0x0FFF) & ~0x0FFF;

    if (newSize > self->editor.bufSize) {
        char *temp = (char *)realloc(self->editor.buffer, newSize);
        if (temp == NULL) {
            fclose(f);
            if (teditor_editor_dialog)
                teditor_editor_dialog(edOutOfMemory);
            return False;
        }
        self->editor.buffer = temp;
        self->editor.bufSize = newSize;
    }

    /* Read file into end of buffer (gap buffer scheme: data goes at end) */
    size_t readCount = fread(&self->editor.buffer[newSize - (uint)fSize],
                             1, (size_t)fSize, f);
    fclose(f);

    if (readCount != (size_t)fSize) {
        if (teditor_editor_dialog)
            teditor_editor_dialog(edReadError, self->fileName);
        return False;
    }

    teditor_set_buf_len(&self->editor, (uint)fSize);
    return True;
}

void tfiledtr_init(TFileEditor *self, TRect bounds, void *hScrollBar,
                   void *vScrollBar, void *indicator, TStringView aFileName)
{
    teditor_init(&self->editor, bounds, hScrollBar, vScrollBar, indicator, 0x1000);

    /* Install TFileEditor vtable */
    if (!tfiledtr_vtable_inited) {
        memcpy(&tfiledtr_vtable, self->editor.view.base.vtable, sizeof(TViewVTable));
        tfiledtr_vtable.handleEvent = tfiledtr_handle_event_impl;
        tfiledtr_vtable.valid = tfiledtr_valid_impl;
        tfiledtr_vtable_inited = True;
    }
    self->editor.view.base.vtable = (const TObjectVTable *)&tfiledtr_vtable;

    if (aFileName.len == 0 || aFileName.str == NULL) {
        self->fileName[0] = '\0';
    } else {
        size_t len = aFileName.len;
        if (len >= sizeof(self->fileName))
            len = sizeof(self->fileName) - 1;
        memcpy(self->fileName, aFileName.str, len);
        self->fileName[len] = '\0';
    }

    /* Load file if name provided */
    if (self->fileName[0] != '\0') {
        tfiledtr_load_file(self);
    }
}

void tfiledtr_destroy(TFileEditor *self)
{
    teditor_destroy(&self->editor);
}

static Boolean tfiledtr_save_file(TFileEditor *self)
{
    FILE *f = fopen(self->fileName, "wb");
    if (f == NULL) {
        if (teditor_editor_dialog)
            teditor_editor_dialog(edCreateError, self->fileName);
        return False;
    }

    /* Write data before gap */
    if (self->editor.curPtr > 0)
        fwrite(self->editor.buffer, 1, self->editor.curPtr, f);

    /* Write data after gap */
    uint afterGap = self->editor.bufLen - self->editor.curPtr;
    if (afterGap > 0)
        fwrite(self->editor.buffer + self->editor.curPtr + self->editor.gapLen,
               1, afterGap, f);

    if (ferror(f)) {
        fclose(f);
        if (teditor_editor_dialog)
            teditor_editor_dialog(edWriteError, self->fileName);
        return False;
    }
    fclose(f);

    self->editor.modified = False;
    return True;
}

Boolean tfiledtr_save(TFileEditor *self)
{
    if (self->fileName[0] == '\0')
        return tfiledtr_save_as(self);
    return tfiledtr_save_file(self);
}

Boolean tfiledtr_save_as(TFileEditor *self)
{
    /* Use editor dialog to get new filename */
    if (teditor_editor_dialog) {
        ushort result = teditor_editor_dialog(edSaveAs, self->fileName);
        if (result != cmCancel)
            return tfiledtr_save_file(self);
    }
    return False;
}

void tfiledtr_handle_event(TFileEditor *self, TEvent *event)
{
    teditor_handle_event(&self->editor, event);
    if (event->what == evCommand) {
        switch (event->message.command) {
        case cmSave:
            tfiledtr_save(self);
            break;
        case cmSaveAs:
            tfiledtr_save_as(self);
            break;
        default:
            return;
        }
        event->what = evNothing;
    }
}

Boolean tfiledtr_valid(TFileEditor *self, ushort command)
{
    if (command == cmValid)
        return self->editor.isValid;

    if (self->editor.modified == True) {
        ushort d;
        if (self->fileName[0] == '\0')
            d = teditor_editor_dialog ? teditor_editor_dialog(edSaveUntitled) : cmYes;
        else
            d = teditor_editor_dialog ? teditor_editor_dialog(edSaveModify, self->fileName) : cmYes;

        switch (d) {
        case cmYes:
            return tfiledtr_save(self);
        case cmNo:
            self->editor.modified = False;
            return True;
        case cmCancel:
            return False;
        }
    }
    return True;
}

static void tfiledtr_handle_event_impl(TView *self, TEvent *event)
{
    tfiledtr_handle_event((TFileEditor *)self, event);
}

static Boolean tfiledtr_valid_impl(TView *self, ushort command)
{
    return tfiledtr_valid((TFileEditor *)self, command);
}
