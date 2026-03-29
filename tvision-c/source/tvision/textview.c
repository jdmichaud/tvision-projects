/*------------------------------------------------------------*/
/* filename -       textview.c                                */
/*                                                            */
/* function(s)                                                */
/*            TTerminal member functions                      */
/*------------------------------------------------------------*/

#include <tvision/textview.h>
#include <tvision/dialogs.h>
#include <tvision/drawbuf.h>
#include <tvision/ttext.h>
#include <stdlib.h>
#include <string.h>

/* Vtable forward declarations */
static void tterminal_draw_impl(TView *self);

static TViewVTable tterminal_vtable;
static Boolean tterminal_vtable_inited = False;

void tterminal_init(TTerminal *self, TRect bounds, void *hScrollBar,
                    void *vScrollBar, uint aBufSize)
{
    tview_init(&self->view, bounds);

    /* Install vtable */
    if (!tterminal_vtable_inited) {
        memcpy(&tterminal_vtable, self->view.base.vtable, sizeof(TViewVTable));
        tterminal_vtable.draw = tterminal_draw_impl;
        tterminal_vtable_inited = True;
    }
    self->view.base.vtable = (const TObjectVTable *)&tterminal_vtable;

    self->view.growMode = gfGrowHiX | gfGrowHiY;
    self->hScrollBar = hScrollBar;
    self->vScrollBar = vScrollBar;
    if (aBufSize > 32000)
        aBufSize = 32000;
    self->bufSize = aBufSize;
    self->queBack = 0;
    self->queFront = 0;
    self->limit.x = 0;
    self->limit.y = 1;
    self->delta.x = 0;
    self->delta.y = 0;
    self->buffer = (char *)malloc(aBufSize);
    if (self->buffer != NULL)
        memset(self->buffer, 0, aBufSize);
    tview_set_cursor(&self->view, 0, 0);
    tview_show_cursor(&self->view);
}

void tterminal_destroy(TTerminal *self)
{
    if (self->buffer != NULL) {
        free(self->buffer);
        self->buffer = NULL;
    }
}

/* bufInc/bufDec for circular buffer */
static void buf_inc(TTerminal *self, ushort *pos)
{
    *pos = (*pos + 1) % self->bufSize;
}

static void buf_dec(TTerminal *self, ushort *pos)
{
    if (*pos == 0)
        *pos = self->bufSize - 1;
    else
        (*pos)--;
}

/* findLfBackwards */
static Boolean find_lf_backwards(const char *buffer, ushort *pos, ushort count)
{
    ++(*pos);
    do {
        if (buffer[--(*pos)] == '\n')
            return True;
    } while (--count > 0);
    return False;
}

ushort tterminal_prev_lines(TTerminal *self, ushort pos, ushort lines)
{
    if (lines > 0 && pos != self->queBack) {
        do {
            if (pos == self->queBack)
                return self->queBack;
            buf_dec(self, &pos);
            ushort count = (ushort)((pos >= self->queBack ? pos - self->queBack : pos) + 1);
            if (find_lf_backwards(self->buffer, &pos, count))
                --lines;
        } while (lines > 0);
        buf_inc(self, &pos);
    }
    return pos;
}

static ushort tterminal_next_line(TTerminal *self, ushort pos)
{
    while (pos != self->queFront && self->buffer[pos] != '\n')
        buf_inc(self, &pos);
    if (pos != self->queFront)
        buf_inc(self, &pos);
    return pos;
}

static Boolean tterminal_can_insert(TTerminal *self, ushort amount)
{
    long T;
    if (self->queFront < self->queBack)
        T = (long)self->queFront + amount;
    else
        T = (long)self->queFront - (long)self->bufSize + amount;
    return (Boolean)(self->queBack > T);
}

/* TTerminal::draw - render the circular buffer contents */
void tterminal_draw(TTerminal *self)
{
    TDrawBuffer b;
    char s[256];
    size_t sLen;
    int x, y;
    ushort begLine, endLine, linePos;
    ushort bottomLine;

    /* Map palette index 1 for text color — use window's scroller text palette */
    TColorAttr color = tview_map_color(&self->view, 6);

    tview_set_cursor(&self->view, -1, -1);

    tdrawbuffer_init(&b);

    bottomLine = (ushort)(self->view.size.y + self->delta.y);
    if (self->limit.y > (int)bottomLine) {
        endLine = tterminal_prev_lines(self, self->queFront,
                                        (ushort)(self->limit.y - bottomLine));
        buf_dec(self, &endLine);
    } else {
        endLine = self->queFront;
    }

    if (self->limit.y > self->view.size.y)
        y = self->view.size.y - 1;
    else {
        tdrawbuffer_move_char(&b, 0, ' ', color, (ushort)self->view.size.x);
        tview_write_line(&self->view, 0, (short)self->limit.y,
                         (short)self->view.size.x,
                         (short)(self->view.size.y - self->limit.y), b.data);
        y = self->limit.y - 1;
    }

    for (; y >= 0; y--) {
        x = 0;
        begLine = tterminal_prev_lines(self, endLine, 1);
        linePos = begLine;

        while (linePos != endLine) {
            if (endLine >= linePos) {
                size_t cpyLen = endLine - linePos;
                if (cpyLen > sizeof(s))
                    cpyLen = sizeof(s);
                memcpy(s, &self->buffer[linePos], cpyLen);
                sLen = cpyLen;
            } else {
                size_t fstLen = self->bufSize - linePos;
                if (fstLen > sizeof(s))
                    fstLen = sizeof(s);
                size_t sndLen = endLine;
                if (sndLen > sizeof(s) - fstLen)
                    sndLen = sizeof(s) - fstLen;
                memcpy(s, &self->buffer[linePos], fstLen);
                memcpy(&s[fstLen], self->buffer, sndLen);
                sLen = fstLen + sndLen;
            }

            if (linePos >= self->bufSize - sLen)
                linePos = (ushort)(sLen - (self->bufSize - linePos));
            else
                linePos += (ushort)sLen;

            x += tdrawbuffer_move_str(&b, (ushort)x, tv_svn(s, sLen), color, 0, 0);
        }

        int fill = self->view.size.x - x;
        if (fill > 0)
            tdrawbuffer_move_char(&b, (ushort)x, ' ', color, (ushort)fill);
        tview_write_buf(&self->view, 0, (short)y, (short)self->view.size.x, 1, b.data);

        /* Draw cursor when this is the last line */
        if (endLine == self->queFront)
            tview_set_cursor(&self->view, x, y);

        endLine = begLine;
        buf_dec(self, &endLine);
    }

    tdrawbuffer_destroy(&b);
}

/* TTerminal::do_sputn - insert text into the circular buffer */
int tterminal_do_sputn(TTerminal *self, const char *str, int count)
{
    ushort screenLines = (ushort)self->limit.y;
    ushort i;

    if (count > (int)self->bufSize - 1) {
        str += count - (self->bufSize - 1);
        count = self->bufSize - 1;
    }

    for (i = 0; i < (ushort)count; i++)
        if (str[i] == '\n')
            screenLines++;

    while (!tterminal_can_insert(self, (ushort)count)) {
        self->queBack = tterminal_next_line(self, self->queBack);
        if (screenLines > 1)
            screenLines--;
    }

    if (self->queFront + count >= (int)self->bufSize) {
        i = (ushort)(self->bufSize - self->queFront);
        memcpy(&self->buffer[self->queFront], str, i);
        memcpy(self->buffer, &str[i], (size_t)(count - i));
        self->queFront = (ushort)(count - i);
    } else {
        memcpy(&self->buffer[self->queFront], str, (size_t)count);
        self->queFront += (ushort)count;
    }

    self->limit.y = screenLines;

    /* Update scrollbar if present */
    if (self->vScrollBar) {
        TScrollBar *sb = (TScrollBar *)self->vScrollBar;
        tscrollbar_set_params(sb, screenLines > self->view.size.y ?
                              screenLines - self->view.size.y : 0,
                              0,
                              screenLines > self->view.size.y ?
                              screenLines - self->view.size.y : 0,
                              self->view.size.y - 1, 1);
    }

    /* Scroll to bottom */
    self->delta.y = screenLines > self->view.size.y ?
                    screenLines - self->view.size.y : 0;

    tview_draw_view(&self->view);
    return count;
}

/* Write a string to the terminal */
void tterminal_write_str(TTerminal *self, const char *str)
{
    if (str != NULL)
        tterminal_do_sputn(self, str, (int)strlen(str));
}

static void tterminal_draw_impl(TView *self)
{
    tterminal_draw((TTerminal *)self);
}
