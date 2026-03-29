#ifndef TVISION_EDITORS_H
#define TVISION_EDITORS_H

#include <tvision/views.h>

/* Editor line ending types */
typedef enum {
    eolLf   = 0,
    eolCrLf = 1,
    eolCr   = 2,
    eolMixed = 3
} TEditorLineEndingType;

/* TEditor structure */
typedef struct TEditor {
    TView view;
    /* Scrollbar pointers (can be NULL) */
    void *hScrollBar;
    void *vScrollBar;
    void *indicator;
    /* Buffer */
    char *buffer;
    uint bufSize;
    uint bufLen;
    uint gapLen;
    /* Cursor */
    uint selStart;
    uint selEnd;
    uint curPtr;
    TPoint curPos;
    TPoint delta;
    TPoint limit;
    /* State */
    int drawLine;
    uint drawPtr;
    uint delCount;
    uint insCount;
    Boolean isValid;
    Boolean canUndo;
    Boolean modified;
    Boolean selecting;
    Boolean overwrite;
    Boolean autoIndent;
    Boolean encoding; /* 0=utf8, 1=single-byte */
    TEditorLineEndingType lineEndingType;
    uchar tabSize;
    /* Undo */
    uint undoCount;
    uint undoBufLen;
    uint undoGapLen;
    /* Internal */
    Boolean lockCount;
    Boolean updateFlags;
    int keyState;
} TEditor;

void teditor_init(TEditor *self, TRect bounds, void *hScrollBar, void *vScrollBar, void *indicator, uint aBufSize);
void teditor_destroy(TEditor *self);
void teditor_handle_event(TEditor *self, TEvent *event);
void teditor_draw(TEditor *self);
Boolean teditor_insert_text(TEditor *self, const char *text, uint length, Boolean selectText);
void teditor_new_line(TEditor *self);
void teditor_set_buf_len(TEditor *self, uint newLen);
void teditor_set_cur_ptr(TEditor *self, uint p, uchar selectMode);
void teditor_scroll_to(TEditor *self, int x, int y);
void teditor_undo(TEditor *self);

/* Internal helpers */
uint teditor_line_end(TEditor *self, uint p);
uint teditor_line_start(TEditor *self, uint p);
uint teditor_next_char(TEditor *self, uint p);
uint teditor_prev_char(TEditor *self, uint p);
uint teditor_char_pos(TEditor *self, uint p, uint target);
uint teditor_char_ptr(TEditor *self, uint p, int target);

#endif /* TVISION_EDITORS_H */
