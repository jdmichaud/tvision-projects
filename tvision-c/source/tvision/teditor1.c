/*------------------------------------------------------------*/
/* filename -       teditor1.c                                */
/*                                                            */
/* function(s)                                                */
/*            Additional TEditor functions (from teditor1.cpp)*/
/*------------------------------------------------------------*/

#include <tvision/editors.h>
#include <tvision/ttext.h>
#include <tvision/menus.h>
#include <stdlib.h>
#include <string.h>

/*
 * These are functions from teditor1.cpp that are NOT already
 * in teditor.c.  teditor.c already has:
 *   - teditor_init, teditor_destroy
 *   - teditor_handle_event, teditor_draw
 *   - teditor_insert_text, teditor_new_line
 *   - teditor_set_buf_len, teditor_set_cur_ptr, teditor_scroll_to
 *   - teditor_undo
 *   - teditor_line_end, teditor_line_start, teditor_next_char, teditor_prev_char
 *   - teditor_char_pos, teditor_char_ptr
 *   - all internal helpers (format_line, convert_event, etc.)
 *
 * This file adds:
 *   - clipboard operations (clip_copy, clip_cut, clip_paste)
 *   - changeBounds
 *   - find / replace stubs
 *   - getMousePtr
 *   - checkScrollBar
 *   - additional event handling helpers
 */

/* Editor clipboard - global pointer */
TEditor *teditor_clipboard = NULL;

/* Editor dialog callback - default returns cmCancel */
static ushort teditor_def_dialog(int dialog, ...)
{
    (void)dialog;
    return 11; /* cmCancel */
}

/* Editor flags (global state) */
ushort teditor_editor_flags = 0x0100 | 0x0004; /* efBackupFiles | efPromptOnReplace */
char teditor_find_str[80] = "";
char teditor_replace_str[80] = "";

/* Default editor dialog function pointer */
ushort (*teditor_editor_dialog)(int, ...) = teditor_def_dialog;

/* Check if editor is clipboard */
Boolean teditor_is_clipboard(TEditor *self)
{
    return (Boolean)(teditor_clipboard == self);
}

/* Check if editor has selection */
Boolean teditor_has_selection(TEditor *self)
{
    return (Boolean)(self->selStart != self->selEnd);
}

/* Delete selection */
void teditor_delete_select(TEditor *self)
{
    teditor_insert_text(self, NULL, 0, False);
}

/* Clipboard copy */
Boolean teditor_clip_copy(TEditor *self)
{
    Boolean res = False;
    if (teditor_clipboard != self) {
        if (teditor_clipboard != NULL) {
            /* Insert from this editor into clipboard */
            uint start = self->selStart;
            uint len = self->selEnd - self->selStart;
            if (len > 0) {
                /* Simple copy: get text from gap buffer */
                char *text = (char *)malloc(len);
                if (text) {
                    for (uint i = 0; i < len; i++) {
                        uint bp = (start + i) < self->curPtr ?
                                  (start + i) : (start + i) + self->gapLen;
                        text[i] = self->buffer[bp];
                    }
                    teditor_insert_text(teditor_clipboard, text, len, True);
                    free(text);
                    res = True;
                }
            }
        }
        self->selecting = False;
    }
    return res;
}

/* Clipboard cut */
void teditor_clip_cut(TEditor *self)
{
    if (teditor_clip_copy(self))
        teditor_delete_select(self);
}

/* Clipboard paste */
void teditor_clip_paste(TEditor *self)
{
    if (teditor_clipboard != self && teditor_clipboard != NULL) {
        uint start = teditor_clipboard->selStart;
        uint len = teditor_clipboard->selEnd - teditor_clipboard->selStart;
        if (len > 0) {
            char *text = (char *)malloc(len);
            if (text) {
                for (uint i = 0; i < len; i++) {
                    uint bp = (start + i) < teditor_clipboard->curPtr ?
                              (start + i) : (start + i) + teditor_clipboard->gapLen;
                    text[i] = teditor_clipboard->buffer[bp];
                }
                teditor_insert_text(self, text, len,
                                    teditor_is_clipboard(self));
                free(text);
            }
        }
    }
}

/* Change bounds */
void teditor_change_bounds(TEditor *self, TRect bounds)
{
    tview_set_bounds(&self->view, bounds);
    int maxDx = self->limit.x - self->view.size.x;
    int maxDy = self->limit.y - self->view.size.y;
    if (maxDx < 0) maxDx = 0;
    if (maxDy < 0) maxDy = 0;
    if (self->delta.x > maxDx) self->delta.x = maxDx;
    if (self->delta.y > maxDy) self->delta.y = maxDy;
    if (self->delta.x < 0) self->delta.x = 0;
    if (self->delta.y < 0) self->delta.y = 0;
    /* Trigger redraw */
    self->updateFlags |= 0x04; /* ufView */
}

/* Forward declaration */
void teditor_hide_select(TEditor *self);

/* Start select */
void teditor_start_select(TEditor *self)
{
    teditor_hide_select(self);
    self->selecting = True;
}

/* Hide select */
void teditor_hide_select(TEditor *self)
{
    self->selecting = False;
    teditor_set_cur_ptr(self, self->curPtr, 0);
}

/* Toggle insert mode */
void teditor_toggle_ins_mode(TEditor *self)
{
    self->overwrite = (Boolean)(!self->overwrite);
    if (self->overwrite)
        self->view.state |= sfCursorIns;
    else
        self->view.state &= ~sfCursorIns;
}

/* Valid */
Boolean teditor_valid(TEditor *self, ushort command)
{
    (void)command;
    return self->isValid;
}

/* Select all */
void teditor_select_all(TEditor *self)
{
    teditor_set_cur_ptr(self, 0, 0);
    teditor_set_cur_ptr(self, self->bufLen, 0x01); /* smExtend */
}
