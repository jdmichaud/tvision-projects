/*------------------------------------------------------------*/
/* filename -       teditor.c                                 */
/*                                                            */
/* function(s)                                                */
/*            TEditor member functions                        */
/*------------------------------------------------------------*/

#include <tvision/editors.h>
#include <tvision/ttext.h>
#include <stdlib.h>
#include <string.h>

/* Editor command codes */
enum {
    cmCharLeft     = 500,
    cmCharRight    = 501,
    cmWordLeft     = 502,
    cmWordRight    = 503,
    cmLineStart    = 504,
    cmLineEnd      = 505,
    cmLineUp       = 506,
    cmLineDown     = 507,
    cmPageUp       = 508,
    cmPageDown     = 509,
    cmTextStart    = 510,
    cmTextEnd      = 511,
    cmNewLine      = 512,
    cmBackSpace    = 513,
    cmDelChar      = 514,
    cmDelWord      = 515,
    cmDelStart     = 516,
    cmDelEnd       = 517,
    cmDelLine      = 518,
    cmInsMode      = 519,
    cmStartSelect  = 520,
    cmHideSelect   = 521,
    cmIndentMode   = 522,
    cmSelectAll    = 523,
    cmDelWordLeft  = 524
};

/* Select mode flags */
enum { smExtend = 0x01, smDouble = 0x02, smTriple = 0x04 };

/* Update flags */
enum { ufUpdate = 0x01, ufLine = 0x02, ufView = 0x04 };

/* Maximum line length */
enum { maxLineLength = 4096 };

/* Forward declarations */
static uint teditor_buf_ptr(TEditor *self, uint P);
static char teditor_buf_char(TEditor *self, uint P);
static int count_lines(const char *buf, uint count);
static void teditor_set_select(TEditor *self, uint newStart, uint newEnd, Boolean curStart);
static void teditor_update(TEditor *self, uchar flags);
static void teditor_do_update(TEditor *self);
static uint teditor_next_line(TEditor *self, uint p);
static uint teditor_prev_line(TEditor *self, uint p);
static uint teditor_line_move(TEditor *self, uint p, int count);
static TStringView teditor_get_line_ending(TEditor *self);
static uint teditor_length_with_converted_line_endings(TEditor *self, const char *p, uint length);
static void teditor_copy_and_convert_line_endings(TEditor *self, char *dest, const char *src, uint srcLen);
static Boolean teditor_insert_buffer(TEditor *self, const char *p, uint offset, uint length,
                                     Boolean allowUndo, Boolean selectText);
static void teditor_format_line(TEditor *self, TScreenCell *b, size_t bSize,
                                uint linePtr, int hScroll, int width, TColorAttr normalColor, TColorAttr selColor);

/* Vtable for TEditor */
static void teditor_draw_impl(TView *self);
static void teditor_handle_event_impl(TView *self, TEvent *event);
static void teditor_set_state_impl(TView *self, ushort aState, Boolean enable);

static const TViewVTable teditor_vtable = {
    { (void (*)(TObject *))teditor_destroy },
    teditor_handle_event_impl,
    teditor_draw_impl,
    teditor_set_state_impl,
    tview_map_color,
    NULL, /* changeBounds */
    (void (*)(TView *))teditor_destroy,
    NULL, /* getHelpCtx */
    NULL, /* valid */
    NULL, /* getEvent - use default */
    NULL, /* putEvent */
    NULL, /* getMessage */
    NULL  /* sizeLimits */
};

/* cpEditor: maps editor indices to window-level palette indices.
 * Matches C++ cpEditor = "\x06\x07" */
static const uchar cpEditor[] = { 0x06, 0x07 };

void teditor_init(TEditor *self, TRect bounds, void *hScrollBar, void *vScrollBar,
                  void *indicator, uint aBufSize)
{
    tview_init(&self->view, bounds);
    self->view.base.vtable = (const TObjectVTable *)&teditor_vtable;
    self->view.palette = cpEditor;
    self->view.paletteLen = sizeof(cpEditor);
    self->hScrollBar = hScrollBar;
    self->vScrollBar = vScrollBar;
    self->indicator = indicator;
    self->bufSize = aBufSize;
    self->canUndo = True;
    self->selecting = False;
    self->overwrite = False;
    self->autoIndent = True;
    self->lockCount = 0;
    self->updateFlags = 0;
    self->keyState = 0;
    self->lineEndingType = eolCrLf; /* default */
    self->encoding = 0; /* UTF-8 */

    self->view.growMode = gfGrowHiX | gfGrowHiY;
    self->view.options |= ofSelectable;
    self->view.eventMask = evMouseDown | evKeyDown | evCommand | evBroadcast;
    /* showCursor equivalent */
    self->view.state |= sfCursorVis;

    /* Allocate buffer */
    self->buffer = (char *)malloc(aBufSize);
    if (self->buffer != NULL) {
        self->isValid = True;
        memset(self->buffer, 0, aBufSize);
    } else {
        self->isValid = False;
        self->bufSize = 0;
    }
    teditor_set_buf_len(self, 0);
}

void teditor_destroy(TEditor *self)
{
    if (self->buffer != NULL) {
        free(self->buffer);
        self->buffer = NULL;
    }
}

static uint teditor_buf_ptr(TEditor *self, uint P)
{
    return P < self->curPtr ? P : P + self->gapLen;
}

static char teditor_buf_char(TEditor *self, uint P)
{
    return self->buffer[teditor_buf_ptr(self, P)];
}

static uint teditor_get_text(TEditor *self, uint p, char *dest, uint destSize)
{
    if (p < self->bufLen) {
        uint count = destSize;
        if (count > self->bufLen - p)
            count = self->bufLen - p;
        for (uint i = 0; i < count; ++i)
            dest[i] = teditor_buf_char(self, p + i);
        return count;
    }
    return 0;
}

static int count_lines(const char *buf, uint count)
{
    int lines = 0;
    for (uint i = 0; i < count; ++i)
        if (buf[i] == '\r') {
            ++lines;
            if (i + 1 < count && buf[i + 1] == '\n')
                ++i;
        } else if (buf[i] == '\n')
            ++lines;
    return lines;
}

/* Detect line ending type from buffer content */
static TEditorLineEndingType teditor_detect_line_ending(TEditor *self)
{
    for (uint p = 0; p < self->bufLen; ++p) {
        char c = teditor_buf_char(self, p);
        if (c == '\r') {
            if (p + 1 < self->bufLen && teditor_buf_char(self, p + 1) == '\n')
                return eolCrLf;
            return eolCr;
        } else if (c == '\n')
            return eolLf;
    }
    return eolCrLf; /* default */
}

void teditor_set_buf_len(TEditor *self, uint newLen)
{
    self->bufLen = newLen;
    self->gapLen = self->bufSize - newLen;
    self->selStart = 0;
    self->selEnd = 0;
    self->curPtr = 0;
    self->delta.x = 0;
    self->delta.y = 0;
    self->curPos = self->delta;
    self->limit.x = maxLineLength;
    self->limit.y = count_lines(&self->buffer[self->gapLen], self->bufLen) + 1;
    self->drawLine = 0;
    self->drawPtr = 0;
    self->delCount = 0;
    self->insCount = 0;
    self->modified = False;
    self->lineEndingType = teditor_detect_line_ending(self);
    teditor_update(self, ufView);
}

/* Line navigation */
uint teditor_line_end(TEditor *self, uint P)
{
    for (uint i = P; i < self->bufLen; ++i) {
        char c = teditor_buf_char(self, i);
        if (c == '\r' || c == '\n')
            return i;
    }
    return self->bufLen;
}

uint teditor_line_start(TEditor *self, uint P)
{
    uint i = P;
    while (i > 0) {
        --i;
        char c = teditor_buf_char(self, i);
        if (c == '\r') {
            if (i + 1 != self->curPtr && i + 1 != self->bufLen &&
                teditor_buf_char(self, i + 1) == '\n')
                return i + 2;
            return i + 1;
        } else if (c == '\n')
            return i + 1;
    }
    return 0;
}

uint teditor_next_char(TEditor *self, uint P)
{
    if (P + 1 < self->bufLen) {
        if (teditor_buf_char(self, P) == '\r' && teditor_buf_char(self, P + 1) == '\n')
            return P + 2;
        if (self->encoding) { /* single-byte */
            return P + 1;
        } else {
            char buf[4];
            uint count = teditor_get_text(self, P, buf, 4);
            TStringView sv = tv_svn(buf, count);
            size_t adv = ttext_next(sv);
            return P + (uint)adv;
        }
    }
    return self->bufLen;
}

uint teditor_prev_char(TEditor *self, uint P)
{
    if (P > 1) {
        if (teditor_buf_char(self, P - 2) == '\r' && teditor_buf_char(self, P - 1) == '\n')
            return P - 2;
        if (self->encoding) { /* single-byte */
            return P - 1;
        } else {
            char buf[4];
            uint count = P < 4 ? P : 4;
            teditor_get_text(self, P - count, buf, count);
            TStringView sv = tv_svn(buf, count);
            size_t prevLen = ttext_prev(sv, count);
            return P - (uint)prevLen;
        }
    }
    return 0;
}

/* nextCharAndPos - advance cursor position and column */
static Boolean teditor_next_char_and_pos(TEditor *self, uint *p, int *pos)
{
    if (*p < self->bufLen) {
        if (self->encoding) { /* single-byte */
            ++(*p);
            ++(*pos);
        } else {
            char buf[4];
            uint count = teditor_get_text(self, *p, buf, 4);
            if (buf[0] == '\t') {
                ++(*p);
                *pos = (*pos | 7) + 1;
            } else {
                TStringView sv = tv_svn(buf, count);
                size_t idx = 0, w = 0;
                ttext_next_index_width(sv, &idx, &w);
                *p += (uint)idx;
                *pos += (int)w;
            }
        }
        return True;
    }
    return False;
}

uint teditor_char_pos(TEditor *self, uint p, uint target)
{
    int pos = 0;
    while (p < target)
        if (!teditor_next_char_and_pos(self, &p, &pos))
            break;
    return (uint)pos;
}

uint teditor_char_ptr(TEditor *self, uint p, int target)
{
    int pos = 0;
    uint prevP = p;
    while (p < self->bufLen && pos < target) {
        char c = teditor_buf_char(self, p);
        if (c == '\r' || c == '\n')
            break;
        prevP = p;
        if (!teditor_next_char_and_pos(self, &p, &pos))
            break;
    }
    if (pos > target)
        p = prevP;
    return p;
}

static uint teditor_next_line(TEditor *self, uint p)
{
    return teditor_next_char(self, teditor_line_end(self, p));
}

static uint teditor_prev_line(TEditor *self, uint p)
{
    return teditor_line_start(self, teditor_prev_char(self, p));
}

static uint teditor_line_move(TEditor *self, uint p, int count)
{
    uint i = p;
    p = teditor_line_start(self, p);
    int pos = (int)teditor_char_pos(self, p, i);
    while (count != 0) {
        i = p;
        if (count < 0) {
            p = teditor_prev_line(self, p);
            count++;
        } else {
            p = teditor_next_line(self, p);
            count--;
        }
    }
    if (p != i)
        p = teditor_char_ptr(self, p, pos);
    return p;
}

/* Get line ending string */
static TStringView teditor_get_line_ending(TEditor *self)
{
    switch (self->lineEndingType) {
        case eolLf: return tv_svn("\n", 1);
        case eolCr: return tv_svn("\r", 1);
        default: return tv_svn("\r\n", 2);
    }
}

static uint teditor_length_with_converted_line_endings(TEditor *self, const char *p, uint length)
{
    TStringView lineEnding = teditor_get_line_ending(self);
    uint lineEndingLen = (uint)lineEnding.len;
    uint newLength = 0;
    for (uint i = 0; i < length; ++i) {
        if (p[i] == '\n' || p[i] == '\r') {
            newLength += lineEndingLen;
            if (p[i] == '\r' && i + 1 < length && p[i + 1] == '\n')
                ++i; /* Skip LF after CR */
        } else {
            ++newLength;
        }
    }
    return newLength;
}

static void teditor_copy_and_convert_line_endings(TEditor *self, char *dest, const char *src, uint srcLen)
{
    TStringView lineEnding = teditor_get_line_ending(self);
    const char *srcEnd = &src[srcLen];

    while (src < srcEnd) {
        char c = *src;
        if (c == '\n' || c == '\r') {
            *dest++ = lineEnding.str[0];
            if (lineEnding.len > 1)
                *dest++ = lineEnding.str[1];
            if (c == '\r' && src < srcEnd - 1 && *(src + 1) == '\n')
                ++src; /* Skip LF after CR */
        } else {
            *dest++ = c;
        }
        ++src;
    }
}

static void teditor_set_select(TEditor *self, uint newStart, uint newEnd, Boolean curStart)
{
    uint p;
    if (curStart)
        p = newStart;
    else
        p = newEnd;

    uchar flags = ufUpdate;
    if (newStart != self->selStart || newEnd != self->selEnd)
        if (newStart != newEnd || self->selStart != self->selEnd)
            flags = ufView;

    if (p != self->curPtr) {
        if (p > self->curPtr) {
            uint l = p - self->curPtr;
            memmove(&self->buffer[self->curPtr],
                    &self->buffer[self->curPtr + self->gapLen], l);
            self->curPos.y += count_lines(&self->buffer[self->curPtr], l);
            self->curPtr = p;
        } else {
            uint l = self->curPtr - p;
            self->curPtr = p;
            self->curPos.y -= count_lines(&self->buffer[self->curPtr], l);
            memmove(&self->buffer[self->curPtr + self->gapLen],
                    &self->buffer[self->curPtr], l);
        }
        self->delCount = 0;
        self->insCount = 0;
    }

    self->drawLine = self->curPos.y;
    self->drawPtr = teditor_line_start(self, p);
    self->curPos.x = (int)teditor_char_pos(self, self->drawPtr, p);
    self->selStart = newStart;
    self->selEnd = newEnd;
    teditor_update(self, flags);
}

void teditor_set_cur_ptr(TEditor *self, uint p, uchar selectMode)
{
    uint anchor;
    if ((selectMode & smExtend) == 0)
        anchor = p;
    else if (self->curPtr == self->selStart)
        anchor = self->selEnd;
    else
        anchor = self->selStart;

    if (p < anchor) {
        teditor_set_select(self, p, anchor, True);
    } else {
        teditor_set_select(self, anchor, p, False);
    }
}

static Boolean teditor_insert_buffer(TEditor *self, const char *p, uint offset,
                                     uint length, Boolean allowUndo, Boolean selectText)
{
    self->selecting = False;
    uint selLen = self->selEnd - self->selStart;
    if (selLen == 0 && length == 0)
        return True;

    uint delLen = 0;
    if (allowUndo) {
        if (self->curPtr == self->selStart)
            delLen = selLen;
        else if (selLen > self->insCount)
            delLen = selLen - self->insCount;
    }

    uint insLen = teditor_length_with_converted_line_endings(self, p + offset, length);

    /* Check if we have enough buffer space */
    unsigned long newSize = (unsigned long)(self->bufLen + self->delCount - selLen + delLen) + insLen;
    if (newSize > self->bufSize) {
        /* Cannot resize - fail */
        self->selEnd = self->selStart;
        return False;
    }

    uint selLines = count_lines(&self->buffer[teditor_buf_ptr(self, self->selStart)], selLen);
    if (self->curPtr == self->selEnd) {
        if (allowUndo && delLen > 0) {
            memmove(&self->buffer[self->curPtr + self->gapLen - self->delCount - delLen],
                    &self->buffer[self->selStart],
                    delLen);
        }
        if (allowUndo)
            self->insCount -= selLen - delLen;
        self->curPtr = self->selStart;
        self->curPos.y -= (int)selLines;
    }
    if (self->delta.y > self->curPos.y) {
        self->delta.y -= (int)selLines;
        if (self->delta.y < self->curPos.y)
            self->delta.y = self->curPos.y;
    }

    if (length > 0)
        teditor_copy_and_convert_line_endings(self, &self->buffer[self->curPtr], p + offset, length);

    uint lines = count_lines(&self->buffer[self->curPtr], insLen);
    self->curPtr += insLen;
    self->bufLen += insLen - selLen;
    self->gapLen -= insLen - selLen;
    self->curPos.y += (int)lines;
    self->drawLine = self->curPos.y;
    self->drawPtr = teditor_line_start(self, self->curPtr);
    self->curPos.x = (int)teditor_char_pos(self, self->drawPtr, self->curPtr);
    if (!selectText)
        self->selStart = self->curPtr;
    self->selEnd = self->curPtr;
    if (allowUndo) {
        self->delCount += delLen;
        self->insCount += insLen;
    }
    self->limit.y += (int)lines - (int)selLines;
    {
        int maxDy = self->limit.y - self->view.size.y;
        if (maxDy < 0) maxDy = 0;
        if (self->delta.y > maxDy) self->delta.y = maxDy;
        if (self->delta.y < 0) self->delta.y = 0;
    }
    self->modified = True;
    if (selLines == 0 && lines == 0)
        teditor_update(self, ufLine);
    else
        teditor_update(self, ufView);
    return True;
}

Boolean teditor_insert_text(TEditor *self, const char *text, uint length, Boolean selectText)
{
    return teditor_insert_buffer(self, text, 0, length, self->canUndo, selectText);
}

void teditor_new_line(TEditor *self)
{
    uint p = teditor_line_start(self, self->curPtr);
    uint i = p;
    while (i < self->curPtr &&
           (self->buffer[i] == ' ' || self->buffer[i] == '\x9'))
        i++;
    /* Line break will be converted to the right type automatically */
    teditor_insert_text(self, "\n", 1, False);
    if (self->autoIndent)
        teditor_insert_text(self, &self->buffer[p], i - p, False);
}

static void teditor_update(TEditor *self, uchar flags)
{
    self->updateFlags |= flags;
    if (self->lockCount == 0)
        teditor_do_update(self);
}

static void teditor_draw_lines(TEditor *self, int y, int count, uint linePtr);

static void teditor_do_update(TEditor *self)
{
    if (self->updateFlags != 0) {
        self->view.cursor.x = self->curPos.x - self->delta.x;
        self->view.cursor.y = self->curPos.y - self->delta.y;
        if ((self->updateFlags & ufView) != 0) {
            /* Full redraw */
            if (self->view.owner != NULL) {
                TGroup *grp = (TGroup *)self->view.owner;
                if (grp->buffer != NULL) {
                    teditor_draw(self);
                }
            }
        } else if ((self->updateFlags & ufLine) != 0) {
            /* Redraw just the current line */
            if (self->view.owner != NULL) {
                TGroup *grp = (TGroup *)self->view.owner;
                if (grp->buffer != NULL) {
                    teditor_draw_lines(self, self->curPos.y - self->delta.y,
                                       1, teditor_line_start(self, self->curPtr));
                }
            }
        }
        self->updateFlags = 0;
    }
}

static void teditor_lock(TEditor *self)
{
    self->lockCount++;
}

static void teditor_unlock(TEditor *self)
{
    if (self->lockCount > 0) {
        self->lockCount--;
        if (self->lockCount == 0)
            teditor_do_update(self);
    }
}

void teditor_scroll_to(TEditor *self, int x, int y)
{
    int maxX = self->limit.x - self->view.size.x;
    int maxY = self->limit.y - self->view.size.y;
    if (maxX < 0) maxX = 0;
    if (maxY < 0) maxY = 0;
    if (x < 0) x = 0;
    if (x > maxX) x = maxX;
    if (y < 0) y = 0;
    if (y > maxY) y = maxY;
    if (x != self->delta.x || y != self->delta.y) {
        self->delta.x = x;
        self->delta.y = y;
        teditor_update(self, ufView);
    }
}

/* Toggle encoding */
static void teditor_toggle_encoding(TEditor *self)
{
    if (self->encoding == 0)
        self->encoding = 1; /* single-byte */
    else
        self->encoding = 0; /* utf-8 */
    self->updateFlags |= ufView;
    teditor_set_select(self, self->selStart, self->selEnd,
                       (Boolean)(self->curPtr < self->selEnd));
}

void teditor_undo(TEditor *self)
{
    if (self->delCount != 0 || self->insCount != 0) {
        self->selStart = self->curPtr - self->insCount;
        self->selEnd = self->curPtr;
        uint length = self->delCount;
        self->delCount = 0;
        self->insCount = 0;
        teditor_insert_buffer(self, self->buffer,
                              self->curPtr + self->gapLen - length,
                              length, False, True);
    }
}

/* Convert event to command */
static ushort scan_key_map(const ushort *map, ushort keyCode)
{
    ushort n = *map++;
    uchar codeLow = keyCode & 0xFF;
    uchar codeHi = keyCode >> 8;

    for (ushort i = 0; i < n; i++) {
        uchar mapLow = map[0] & 0xFF;
        uchar mapHi = map[0] >> 8;
        ushort command = map[1];
        map += 2;

        if ((mapLow == codeLow) && ((mapHi == 0) || (mapHi == codeHi)))
            return command;
    }
    return 0;
}

static const ushort firstKeys[] = {
    41,
    kbCtrlA, cmSelectAll,
    kbCtrlC, cmPageDown,
    kbCtrlD, cmCharRight,
    kbCtrlE, cmLineUp,
    kbCtrlF, cmWordRight,
    kbCtrlG, cmDelChar,
    kbCtrlH, cmBackSpace,
    kbCtrlK, 0xFF02,
    kbCtrlL, cmSearchAgain,
    kbCtrlM, cmNewLine,
    kbCtrlO, cmIndentMode,
    kbCtrlP, cmEncoding,
    kbCtrlQ, 0xFF01,
    kbCtrlR, cmPageUp,
    kbCtrlS, cmCharLeft,
    kbCtrlT, cmDelWord,
    kbCtrlU, cmUndo,
    kbCtrlV, cmInsMode,
    kbCtrlX, cmLineDown,
    kbCtrlY, cmDelLine,
    kbLeft, cmCharLeft,
    kbRight, cmCharRight,
    kbAltBack, cmDelWordLeft,
    kbCtrlBack, cmDelWordLeft,
    kbCtrlDel, cmDelWord,
    kbCtrlLeft, cmWordLeft,
    kbCtrlRight, cmWordRight,
    kbHome, cmLineStart,
    kbEnd, cmLineEnd,
    kbUp, cmLineUp,
    kbDown, cmLineDown,
    kbPgUp, cmPageUp,
    kbPgDn, cmPageDown,
    kbCtrlHome, cmTextStart,
    kbCtrlEnd, cmTextEnd,
    kbIns, cmInsMode,
    kbDel, cmDelChar,
    kbShiftIns, cmPaste,
    kbShiftDel, cmCut,
    kbCtrlIns, cmCopy,
    kbCtrlDel, cmClear
};

static const ushort *keyMap[] = { firstKeys, NULL, NULL };

static void teditor_convert_event(TEditor *self, TEvent *event)
{
    if (event->what == evKeyDown) {
        if ((event->keyDown.controlKeyState & kbShift) != 0 &&
            event->keyDown.charScan.scanCode >= 0x47 &&
            event->keyDown.charScan.scanCode <= 0x51)
            event->keyDown.charScan.charCode = 0;

        ushort key = event->keyDown.keyCode;
        if (self->keyState != 0) {
            if ((key & 0xFF) >= 0x01 && (key & 0xFF) <= 0x1A)
                key += 0x40;
            if ((key & 0xFF) >= 0x61 && (key & 0xFF) <= 0x7A)
                key -= 0x20;
        }
        if (keyMap[self->keyState] != NULL)
            key = scan_key_map(keyMap[self->keyState], key);
        else
            key = 0;
        self->keyState = 0;
        if (key != 0) {
            if ((key & 0xFF00) == 0xFF00) {
                self->keyState = (key & 0xFF);
                event->what = evNothing;
                event->message.infoPtr = self;
            } else {
                event->what = evCommand;
                event->message.command = key;
            }
        }
    }
}

static void teditor_delete_range(TEditor *self, uint startPtr, uint endPtr, Boolean delSelect)
{
    if (self->selStart != self->selEnd && delSelect) {
        teditor_insert_text(self, NULL, 0, False);
    } else {
        teditor_set_select(self, self->curPtr, endPtr, True);
        teditor_insert_text(self, NULL, 0, False);
        teditor_set_select(self, startPtr, self->curPtr, False);
        teditor_insert_text(self, NULL, 0, False);
    }
}

static Boolean teditor_cursor_visible(TEditor *self)
{
    return (Boolean)(self->curPos.y >= self->delta.y &&
                     self->curPos.y < self->delta.y + self->view.size.y);
}

static void teditor_track_cursor(TEditor *self, Boolean center)
{
    if (center)
        teditor_scroll_to(self, self->curPos.x - self->view.size.x + 1,
                          self->curPos.y - self->view.size.y / 2);
    else {
        int minDx = self->delta.x < self->curPos.x ? self->delta.x : self->curPos.x;
        int minDy = self->delta.y < self->curPos.y ? self->delta.y : self->curPos.y;
        int maxDx = self->curPos.x - self->view.size.x + 1;
        int maxDy = self->curPos.y - self->view.size.y + 1;
        if (maxDx < minDx) { /* no-op */ }
        teditor_scroll_to(self,
                          maxDx > minDx ? maxDx : minDx,
                          maxDy > minDy ? maxDy : minDy);
    }
}

static uint teditor_next_word(TEditor *self, uint p)
{
    /* Simplified: just advance past non-whitespace then whitespace */
    if (p < self->bufLen) {
        char a = teditor_buf_char(self, p);
        char b;
        do {
            b = a;
            p = teditor_next_char(self, p);
            if (p >= self->bufLen) break;
            a = teditor_buf_char(self, p);
        } while (a == b || (!((a == ' ' || a == '\t' || a == '\n' || a == '\r') &&
                              (b != ' ' && b != '\t' && b != '\n' && b != '\r'))));
    }
    return p;
}

static uint teditor_prev_word(TEditor *self, uint p)
{
    if (p > 0) {
        p = teditor_prev_char(self, p);
        if (p > 0) {
            char a = teditor_buf_char(self, p);
            char b;
            do {
                b = a;
                p = teditor_prev_char(self, p);
                a = teditor_buf_char(self, p);
            } while (p > 0 && !(a != b && (a == ' ' || a == '\t' || a == '\n' || a == '\r')));
            if (a != b && (a == ' ' || a == '\t' || a == '\n' || a == '\r'))
                p = teditor_next_char(self, p);
        }
    }
    return p;
}

void teditor_handle_event(TEditor *self, TEvent *event)
{
    tview_handle_event(&self->view, event);

    Boolean centerCursor = (Boolean)(!teditor_cursor_visible(self));
    uchar selectMode = 0;

    if (self->selecting ||
        (event->what & evKeyDown && (event->keyDown.controlKeyState & kbShift) != 0))
        selectMode = smExtend;

    teditor_convert_event(self, event);

    switch (event->what) {
    case evKeyDown:
        if ((self->encoding == 0 && event->keyDown.textLength > 0) ||
            event->keyDown.charScan.charCode == 9 ||
            (event->keyDown.charScan.charCode >= 32 && event->keyDown.charScan.charCode < 255)) {
            teditor_lock(self);
            if (self->encoding == 0 && event->keyDown.textLength > 0)
                teditor_insert_text(self, event->keyDown.text, event->keyDown.textLength, False);
            else
                teditor_insert_text(self, (const char *)&event->keyDown.charScan.charCode, 1, False);
            teditor_track_cursor(self, centerCursor);
            teditor_unlock(self);
        } else
            return;
        break;

    case evCommand:
        switch (event->message.command) {
        case cmEncoding:
            teditor_toggle_encoding(self);
            break;
        default:
            teditor_lock(self);
            switch (event->message.command) {
            case cmUndo:
                teditor_undo(self);
                break;
            case cmCharLeft:
                teditor_set_cur_ptr(self, teditor_prev_char(self, self->curPtr), selectMode);
                break;
            case cmCharRight:
                teditor_set_cur_ptr(self, teditor_next_char(self, self->curPtr), selectMode);
                break;
            case cmWordLeft:
                teditor_set_cur_ptr(self, teditor_prev_word(self, self->curPtr), selectMode);
                break;
            case cmWordRight:
                teditor_set_cur_ptr(self, teditor_next_word(self, self->curPtr), selectMode);
                break;
            case cmLineStart:
                teditor_set_cur_ptr(self, teditor_line_start(self, self->curPtr), selectMode);
                break;
            case cmLineEnd:
                teditor_set_cur_ptr(self, teditor_line_end(self, self->curPtr), selectMode);
                break;
            case cmLineUp:
                teditor_set_cur_ptr(self, teditor_line_move(self, self->curPtr, -1), selectMode);
                break;
            case cmLineDown:
                teditor_set_cur_ptr(self, teditor_line_move(self, self->curPtr, 1), selectMode);
                break;
            case cmPageUp:
                teditor_set_cur_ptr(self, teditor_line_move(self, self->curPtr, -(self->view.size.y - 1)), selectMode);
                break;
            case cmPageDown:
                teditor_set_cur_ptr(self, teditor_line_move(self, self->curPtr, self->view.size.y - 1), selectMode);
                break;
            case cmTextStart:
                teditor_set_cur_ptr(self, 0, selectMode);
                break;
            case cmTextEnd:
                teditor_set_cur_ptr(self, self->bufLen, selectMode);
                break;
            case cmNewLine:
                teditor_new_line(self);
                break;
            case cmBackSpace:
                teditor_delete_range(self, teditor_prev_char(self, self->curPtr), self->curPtr, True);
                break;
            case cmDelChar:
                teditor_delete_range(self, self->curPtr, teditor_next_char(self, self->curPtr), True);
                break;
            default:
                teditor_unlock(self);
                return;
            }
            teditor_track_cursor(self, centerCursor);
            teditor_unlock(self);
            break;
        }
        break;

    default:
        return;
    }
    event->what = evNothing;
    event->message.infoPtr = self;
}

static void teditor_handle_event_impl(TView *self, TEvent *event)
{
    teditor_handle_event((TEditor *)self, event);
}

/* Format a line for drawing */
static void teditor_format_line(TEditor *self, TScreenCell *b, size_t bSize,
                                uint linePtr, int hScroll, int width,
                                TColorAttr normalColor, TColorAttr selColor)
{
    if (hScroll < 0) hScroll = 0;
    if (width < 0) width = 0;

    uint P = linePtr;
    int pos = 0;
    int x = 0;

    while (P < self->bufLen) {
        uint nextP = P;
        int nextPos = pos;
        teditor_next_char_and_pos(self, &nextP, &nextPos);

        if (x > width || (x == width && pos < nextPos))
            break;

        char buf[4];
        uint charLen = nextP - P;
        teditor_get_text(self, P, buf, charLen > 4 ? 4 : charLen);

        if (buf[0] == '\r' || buf[0] == '\n')
            break;

        /* Only draw text beyond hScroll */
        if (nextPos > hScroll || (nextPos == pos && pos >= hScroll)) {
            TColorAttr color;
            if (self->selStart <= P && P < self->selEnd)
                color = selColor;
            else
                color = normalColor;

            int charWidth = nextPos - (pos > hScroll ? pos : hScroll);
            if (charWidth > 0 && (buf[0] == '\t' || pos < hScroll)) {
                /* Draw spaces for tabs or partially scrolled chars */
                for (int k = 0; k < charWidth && (size_t)(x + k) < bSize; ++k) {
                    screencell_set_cell(&b[x + k], ' ', color);
                }
            } else {
                /* Draw character(s) - loop to handle combining chars */
                TStringView sv = tv_svn(buf, charLen);
                if ((size_t)x < bSize || (charWidth == 0 && x > 0)) {
                    size_t ci = (size_t)x;
                    size_t si = 0;
                    while (si < charLen)
                        ttext_draw_one_attr(b, bSize, &ci, sv, &si, color);
                }
            }
            x += charWidth;
        }

        P = nextP;
        pos = nextPos;
    }

    /* Fill remaining with spaces */
    if (x < width) {
        TColorAttr colorAfter;
        if (self->selStart <= P && P < self->selEnd)
            colorAfter = selColor;
        else
            colorAfter = normalColor;
        for (int k = x; k < width && (size_t)k < bSize; ++k) {
            screencell_set_cell(&b[k], ' ', colorAfter);
        }
    }
}

/* Helper to get editor colors from the owning group */
static void teditor_get_colors(TEditor *self, TColorAttr *normalColor, TColorAttr *selColor)
{
    TGroup *grp = (TGroup *)self->view.owner;
    const TViewVTable *grpVt = (const TViewVTable *)grp->view.base.vtable;
    if (grpVt && grpVt->mapColor) {
        *normalColor = grpVt->mapColor((TView *)grp, 6);
        *selColor = grpVt->mapColor((TView *)grp, 7);
    } else {
        *normalColor = tv_colorattr(6);
        *selColor = tv_colorattr(7);
    }
}

/* Draw 'count' lines starting at screen row 'y' from buffer position 'linePtr' */
static void teditor_draw_lines(TEditor *self, int y, int count, uint linePtr)
{
    if (self->view.owner == NULL)
        return;

    TGroup *grp = (TGroup *)self->view.owner;
    if (grp->buffer == NULL)
        return;

    TColorAttr normalColor, selColor;
    teditor_get_colors(self, &normalColor, &selColor);

    int ox = self->view.origin.x;
    int oy = self->view.origin.y;

    while (count-- > 0) {
        int bufY = oy + y;
        if (bufY >= 0 && bufY < grp->view.size.y) {
            TScreenCell *row = &grp->buffer[bufY * grp->view.size.x + ox];
            size_t rowLen = (size_t)(grp->view.size.x - ox);
            if (rowLen > (size_t)self->view.size.x)
                rowLen = (size_t)self->view.size.x;
            teditor_format_line(self, row, rowLen, linePtr,
                                self->delta.x, self->view.size.x,
                                normalColor, selColor);
        }
        linePtr = teditor_next_line(self, linePtr);
        y++;
    }
}

void teditor_draw(TEditor *self)
{
    if (self->view.owner == NULL)
        return;

    TGroup *grp = (TGroup *)self->view.owner;
    if (grp->buffer == NULL)
        return;

    /* Adjust drawPtr/drawLine if needed */
    if (self->drawLine != self->delta.y) {
        self->drawPtr = teditor_line_move(self, self->drawPtr,
                                          self->delta.y - self->drawLine);
        self->drawLine = self->delta.y;
    }

    teditor_draw_lines(self, 0, self->view.size.y, self->drawPtr);
}

static void teditor_draw_impl(TView *self)
{
    teditor_draw((TEditor *)self);
}

static void teditor_set_state_impl(TView *self, ushort aState, Boolean enable)
{
    TEditor *ed = (TEditor *)self;
    tview_set_state(&ed->view, aState, enable);
    if (aState == sfExposed && enable)
        teditor_unlock(ed);
}
