/*------------------------------------------------------------*/
/* filename -       tinputli.c                                */
/*                                                            */
/* function(s)                                                */
/*                  TInputLine member functions                */
/*------------------------------------------------------------*/

#include <tvision/tv.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <limits.h>

#define CONTROL_Y 25
#define EOS '\0'

/* Arrow indicator characters are defined in tvtext1.c */

extern Boolean tv_show_markers;

static int prevWord(const char *s, int pos)
{
    int i;
    for (i = pos - 1; i >= 1; --i) {
        if (s[i] != ' ' && s[i - 1] == ' ')
            return i;
    }
    return 0;
}

static int nextWord(const char *s, int len, int pos)
{
    int i;
    for (i = pos; i < len - 1; ++i) {
        if (s[i] == ' ' && s[i + 1] != ' ')
            return i + 1;
    }
    return len;
}

/* cpInputLine: maps input line indices to dialog-level palette indices.
 * Matches C++ cpInputLine = "\x13\x13\x14\x15" */
static const uchar cpInputLine[] = { 0x13, 0x13, 0x14, 0x15 };

/* Defined in views.c */
extern void tinputline_set_vtable(TInputLine *self);

void tinputline_init(TInputLine *self, TRect bounds, int limit)
{
    tview_init(&self->view, bounds);
    tinputline_set_vtable(self);
    self->view.palette = cpInputLine;
    self->view.paletteLen = sizeof(cpInputLine);

    self->maxLen = (limit > 0) ? limit - 1 : 255;
    if (self->maxLen > INT_MAX - 1)
        self->maxLen = INT_MAX - 1;
    self->maxWidth = INT_MAX;
    self->maxChars = INT_MAX;
    self->curPos = 0;
    self->firstPos = 0;
    self->selStart = 0;
    self->selEnd = 0;
    self->anchor = 0;
    self->oldCurPos = 0;
    self->oldFirstPos = 0;
    self->oldSelStart = 0;
    self->oldSelEnd = 0;
    self->validator = NULL;

    self->data = (char *)malloc((size_t)(self->maxLen + 1));
    self->oldData = (char *)malloc((size_t)(self->maxLen + 1));

    if (self->data) self->data[0] = EOS;
    if (self->oldData) self->oldData[0] = EOS;

    self->view.state |= sfCursorVis;
    self->view.options |= ofSelectable | ofFirstClick;
}

void tinputline_destroy(TInputLine *self)
{
    if (self->data) { free(self->data); self->data = NULL; }
    if (self->oldData) { free(self->oldData); self->oldData = NULL; }
}

static Boolean tinputline_can_scroll(TInputLine *self, int delta)
{
    if (delta < 0)
        return (Boolean)(self->firstPos > 0);
    else if (delta > 0)
        return (Boolean)(tv_strwidth(tv_sv(self->data)) - self->firstPos + 2 > self->view.size.x);
    return False;
}

static int tinputline_displayed_pos(TInputLine *self, int pos)
{
    return tv_strwidth(tv_svn(self->data, (size_t)pos));
}

static void tinputline_delete_select(TInputLine *self)
{
    if (self->selStart < self->selEnd) {
        int len = (int)strlen(self->data);
        memmove(self->data + self->selStart,
                self->data + self->selEnd,
                (size_t)(len - self->selEnd));
        self->data[len - self->selEnd + self->selStart] = EOS;
        self->curPos = self->selStart;
    }
}

static void tinputline_delete_current(TInputLine *self)
{
    int len = (int)strlen(self->data);
    if (self->curPos < len) {
        self->selStart = self->curPos;
        self->selEnd = self->curPos + 1; /* simplified: 1 byte per char */
        tinputline_delete_select(self);
    }
}

static void __attribute__((unused)) tinputline_adjust_select_block(TInputLine *self)
{
    if (self->curPos < self->anchor) {
        self->selStart = self->curPos;
        self->selEnd = self->anchor;
    } else {
        self->selStart = self->anchor;
        self->selEnd = self->curPos;
    }
}

void tinputline_draw(TInputLine *self)
{
    int l, r;
    TDrawBuffer b;

    tdrawbuffer_init(&b);

    TColorAttr color = tview_map_color(&self->view,
                                       (uchar)((self->view.state & sfFocused) ? 2 : 1));

    tdrawbuffer_move_char(&b, 0, ' ', color, (ushort)self->view.size.x);
    if (self->view.size.x > 1) {
        tdrawbuffer_move_str(&b, 1, tv_sv(self->data), color,
                             (ushort)(self->view.size.x - 1),
                             (ushort)self->firstPos);
    }

    if (tinputline_can_scroll(self, 1))
        tdrawbuffer_move_char(&b, (ushort)(self->view.size.x - 1),
                              tview_rightArrow, tview_map_color(&self->view, 4), 1);
    if (tinputline_can_scroll(self, -1))
        tdrawbuffer_move_char(&b, 0, tview_leftArrow,
                              tview_map_color(&self->view, 4), 1);

    if ((self->view.state & sfSelected) != 0) {
        l = tinputline_displayed_pos(self, self->selStart) - self->firstPos;
        r = tinputline_displayed_pos(self, self->selEnd) - self->firstPos;
        if (l < 0) l = 0;
        if (r > self->view.size.x - 2) r = self->view.size.x - 2;
        if (l < r)
            tdrawbuffer_move_char(&b, (ushort)(l + 1), 0,
                                  tview_map_color(&self->view, 3),
                                  (ushort)(r - l));
    }

    tview_write_line(&self->view, 0, 0, self->view.size.x, self->view.size.y,
                     b.data);
    tview_set_cursor(&self->view,
                     tinputline_displayed_pos(self, self->curPos) - self->firstPos + 1,
                     0);

    tdrawbuffer_destroy(&b);
}

void tinputline_handle_event(TInputLine *self, TEvent *event)
{
    tview_handle_event(&self->view, event);

    int len, i;
    if ((self->view.state & sfSelected) != 0) {
        switch (event->what) {
        case evMouseDown:
            if (event->mouse.eventFlags & meDoubleClick)
                tinputline_select_all(self, True);
            tview_clear_event(&self->view, event);
            break;

        case evKeyDown:
            event->keyDown.keyCode = tv_ctrl_to_arrow(event->keyDown.keyCode);

            switch (event->keyDown.keyCode) {
            case kbLeft:
                if (self->curPos > 0) self->curPos--;
                break;
            case kbRight:
                if (self->curPos < (int)strlen(self->data)) self->curPos++;
                break;
            case kbCtrlLeft:
                self->curPos = prevWord(self->data, self->curPos);
                break;
            case kbCtrlRight:
                self->curPos = nextWord(self->data, (int)strlen(self->data), self->curPos);
                break;
            case kbHome:
                self->curPos = 0;
                break;
            case kbEnd:
                self->curPos = (int)strlen(self->data);
                break;
            case kbBack:
                if (self->selStart == self->selEnd) {
                    if (self->curPos > 0) {
                        self->selStart = self->curPos - 1;
                        self->selEnd = self->curPos;
                    }
                }
                tinputline_delete_select(self);
                break;
            case kbDel:
                if (self->selStart == self->selEnd)
                    tinputline_delete_current(self);
                else
                    tinputline_delete_select(self);
                break;
            case kbIns:
                tview_set_state(&self->view, sfCursorIns,
                                (Boolean)(!(self->view.state & sfCursorIns)));
                break;
            default:
                {
                    /* Handle typed characters */
                    TStringView text = keydown_get_text(&event->keyDown);
                    if (text.len > 0) {
                        tinputline_delete_select(self);
                        if ((self->view.state & sfCursorIns) != 0)
                            tinputline_delete_current(self);
                        len = (int)strlen(self->data);
                        if (len + (int)text.len <= self->maxLen) {
                            if (self->firstPos > self->curPos)
                                self->firstPos = self->curPos;
                            memmove(self->data + self->curPos + text.len,
                                    self->data + self->curPos,
                                    (size_t)(len - self->curPos + 1));
                            memcpy(self->data + self->curPos, text.str, text.len);
                            self->curPos += (int)text.len;
                        }
                    } else if (event->keyDown.charScan.charCode == CONTROL_Y) {
                        self->data[0] = EOS;
                        self->curPos = 0;
                    } else {
                        goto no_clear;
                    }
                }
                break;
            }

            self->selStart = self->selEnd = 0;
            {
                int curWidth = tinputline_displayed_pos(self, self->curPos);
                if (self->firstPos > curWidth)
                    self->firstPos = curWidth;
                i = curWidth - self->view.size.x + 2;
                if (self->firstPos < i)
                    self->firstPos = i;
            }
            tview_draw_view(&self->view);
            tview_clear_event(&self->view, event);
            break;
no_clear:
            break;
        }
    }
}

void tinputline_select_all(TInputLine *self, Boolean enable)
{
    self->selStart = 0;
    if (enable)
        self->curPos = self->selEnd = (int)strlen(self->data);
    else
        self->curPos = self->selEnd = 0;
    self->firstPos = 0;
    if (self->curPos > 0) {
        int fp = tinputline_displayed_pos(self, self->curPos) - self->view.size.x + 2;
        if (fp > 0)
            self->firstPos = fp;
    }
    tview_draw_view(&self->view);
}

void tinputline_set_state(TInputLine *self, ushort aState, Boolean enable)
{
    tview_set_state(&self->view, aState, enable);
    if (aState == sfSelected || (aState == sfActive && (self->view.state & sfSelected)))
        tinputline_select_all(self, enable);
}

void tinputline_set_data(TInputLine *self, void *rec)
{
    size_t dsz = (size_t)(self->maxLen);
    memcpy(self->data, rec, dsz);
    self->data[dsz] = EOS;
    tinputline_select_all(self, True);
}

void tinputline_get_data(TInputLine *self, void *rec)
{
    memcpy(rec, self->data, tinputline_data_size(self));
}

ushort tinputline_data_size(TInputLine *self)
{
    return (ushort)(self->maxLen + 1);
}

Boolean tinputline_valid(TInputLine *self, ushort cmd)
{
    (void)self; (void)cmd;
    return True;
}
