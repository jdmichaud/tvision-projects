/*---------------------------------------------------------*/
/*   Puzzle.c: TPuzzleView, TPuzzleWindow (C99)            */
/*---------------------------------------------------------*/

#include <string.h>
#include <stdlib.h>
#include <stdio.h>
#include <time.h>

#include "puzzle.h"

static char boardStart[16] = {
    'A', 'B', 'C', 'D',
    'E', 'F', 'G', 'H',
    'I', 'J', 'K', 'L',
    'M', 'N', 'O', ' '
};

static char puzzleMap[15] = {
    0, 1, 0, 1,
    1, 0, 1, 0,
    0, 1, 0, 1,
    1, 0, 1
};

static const char *solution = "ABCDEFGHIJKLMNO ";

/*
 * TPuzzleView vtable overrides
 */
static void tpuzzleview_draw_impl(TView *self)
{
    tpuzzleview_draw((TPuzzleView *)self);
}

static void tpuzzleview_handle_event_impl(TView *self, TEvent *event)
{
    tpuzzleview_handle_event((TPuzzleView *)self, event);
}

static TViewVTable tpuzzleview_vtable;

static void tpuzzleview_set_vtable(TPuzzleView *self)
{
    if (tpuzzleview_vtable.base.destroy == NULL) {
        memcpy(&tpuzzleview_vtable, self->base.base.vtable, sizeof(TViewVTable));
        tpuzzleview_vtable.draw = tpuzzleview_draw_impl;
        tpuzzleview_vtable.handleEvent = tpuzzleview_handle_event_impl;
    }
    self->base.base.vtable = (const TObjectVTable *)&tpuzzleview_vtable;
}

TPuzzleView *tpuzzleview_init(TPuzzleView *self, TRect *r)
{
    int i, j;
    if (!self) return NULL;
    tview_init(&self->base, *r);
    tpuzzleview_set_vtable(self);
    self->base.options |= ofSelectable;

    srand((unsigned)time(0));

    memset(self->board, ' ', sizeof(self->board));
    for (i = 0; i <= 3; i++)
        for (j = 0; j <= 3; j++)
            self->board[i][j] = boardStart[i * 4 + j];

    tpuzzleview_scramble(self);
    return self;
}

void tpuzzleview_draw(TPuzzleView *self)
{
    char tmp[8];
    TColorAttr color[2], colorBack;
    TDrawBuffer buf;

    color[0] = color[1] = colorBack = tview_map_color(&self->base, 1);
    if (!self->solved)
        color[1] = tview_map_color(&self->base, 2);

    tdrawbuffer_init(&buf);
    for (short i = 0; i <= 3; i++) {
        tdrawbuffer_move_char(&buf, 0, ' ', colorBack, 18);
        if (i == 1)
            tdrawbuffer_move_str(&buf, 13, tv_sv("Move"), colorBack, 0, 0);
        if (i == 2) {
            snprintf(tmp, sizeof(tmp), "%d", self->moves);
            tdrawbuffer_move_str(&buf, 14, tv_sv(tmp), colorBack, 0, 0);
        }
        for (short j = 0; j <= 3; j++) {
            strcpy(tmp, "   ");
            tmp[1] = self->board[i][j];
            if (self->board[i][j] == ' ')
                tdrawbuffer_move_str(&buf, (ushort)(j * 3), tv_sv(tmp), color[0], 3, 0);
            else
                tdrawbuffer_move_str(&buf, (ushort)(j * 3), tv_sv(tmp),
                    color[(uchar)puzzleMap[(uchar)(self->board[i][j] - 'A')]], 3, 0);
        }
        tview_write_line(&self->base, 0, i, 18, 1, buf.data);
    }
    tdrawbuffer_destroy(&buf);
}

void tpuzzleview_handle_event(TPuzzleView *self, TEvent *event)
{
    tview_handle_event(&self->base, event);

    if (self->solved && (event->what & (evKeyboard | evMouse))) {
        tpuzzleview_scramble(self);
        event->what = evNothing;
    }

    if (event->what == evMouseDown) {
        tpuzzleview_move_tile(self, event->mouse.where);
        event->what = evNothing;
        tpuzzleview_win_check(self);
    } else if (event->what == evKeyDown) {
        tpuzzleview_move_key(self, event->keyDown.keyCode);
        event->what = evNothing;
        tpuzzleview_win_check(self);
    }
}

void tpuzzleview_move_key(TPuzzleView *self, int key)
{
    int i, x, y;
    for (i = 0; i <= 15; i++)
        if (self->board[i / 4][i % 4] == ' ')
            break;

    x = i % 4;
    y = i / 4;

    switch (key) {
    case kbDown:
        if (y > 0) {
            self->board[y][x] = self->board[y - 1][x];
            self->board[y - 1][x] = ' ';
            if (self->moves < 1000) self->moves++;
        }
        break;
    case kbUp:
        if (y < 3) {
            self->board[y][x] = self->board[y + 1][x];
            self->board[y + 1][x] = ' ';
            if (self->moves < 1000) self->moves++;
        }
        break;
    case kbRight:
        if (x > 0) {
            self->board[y][x] = self->board[y][x - 1];
            self->board[y][x - 1] = ' ';
            if (self->moves < 1000) self->moves++;
        }
        break;
    case kbLeft:
        if (x < 3) {
            self->board[y][x] = self->board[y][x + 1];
            self->board[y][x + 1] = ' ';
            if (self->moves < 1000) self->moves++;
        }
        break;
    }
    tview_draw_view(&self->base);
}

void tpuzzleview_move_tile(TPuzzleView *self, TPoint p)
{
    int i, x, y;
    p = tview_make_local(&self->base, p);

    for (i = 0; i <= 15; i++)
        if (self->board[i / 4][i % 4] == ' ')
            break;
    x = p.x / 3;
    y = p.y;

    switch (y * 4 + x - i) {
    case -4: tpuzzleview_move_key(self, kbDown);  break;
    case -1: tpuzzleview_move_key(self, kbRight); break;
    case  1: tpuzzleview_move_key(self, kbLeft);  break;
    case  4: tpuzzleview_move_key(self, kbUp);    break;
    }
    tview_draw_view(&self->base);
}

void tpuzzleview_scramble(TPuzzleView *self)
{
    self->moves = 0;
    self->solved = 0;
    do {
        switch ((rand() >> 4) % 4) {
        case 0: tpuzzleview_move_key(self, kbUp);    break;
        case 1: tpuzzleview_move_key(self, kbDown);  break;
        case 2: tpuzzleview_move_key(self, kbRight); break;
        case 3: tpuzzleview_move_key(self, kbLeft);  break;
        }
    } while (self->moves++ <= 500);

    self->moves = 0;
    tview_draw_view(&self->base);
}

void tpuzzleview_win_check(TPuzzleView *self)
{
    int i;
    for (i = 0; i <= 15; i++)
        if (self->board[i / 4][i % 4] != solution[i])
            break;

    if (i == 16)
        self->solved = 1;
    tview_draw_view(&self->base);
}

TPuzzleWindow *tpuzzlewindow_init(TPuzzleWindow *self)
{
    TRect wr, r;

    if (!self) return NULL;

    wr = tv_rect(1, 1, 21, 7);
    twindow_init(&self->base, wr, "Puzzle", wnNoNumber);

    self->base.flags &= ~(wfZoom | wfGrow);
    self->base.group.view.growMode = 0;

    r = tview_get_extent(&self->base.group.view);
    tv_rect_grow(&r, -1, -1);
    tgroup_insert(&self->base.group,
        (TView *)tpuzzleview_init(
            (TPuzzleView *)calloc(1, sizeof(TPuzzleView)), &r));

    return self;
}
