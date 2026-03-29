/*---------------------------------------------------------*/
/*                                                         */
/*   Puzzle.h : Header file for puzzle.c (C99)             */
/*                                                         */
/*---------------------------------------------------------*/

#ifndef PUZZLE_H
#define PUZZLE_H

#include <tvision/tv.h>

typedef struct TPuzzleView {
    TView base;
    char  board[6][6];
    int   moves;
    char  solved;
} TPuzzleView;

TPuzzleView *tpuzzleview_init(TPuzzleView *self, TRect *r);
void          tpuzzleview_draw(TPuzzleView *self);
void          tpuzzleview_handle_event(TPuzzleView *self, TEvent *event);
void          tpuzzleview_move_key(TPuzzleView *self, int key);
void          tpuzzleview_move_tile(TPuzzleView *self, TPoint point);
void          tpuzzleview_scramble(TPuzzleView *self);
void          tpuzzleview_win_check(TPuzzleView *self);

typedef struct TPuzzleWindow {
    TWindow base;
} TPuzzleWindow;

TPuzzleWindow *tpuzzlewindow_init(TPuzzleWindow *self);

#endif /* PUZZLE_H */
