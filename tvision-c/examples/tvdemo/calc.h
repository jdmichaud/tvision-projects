/*-------------------------------------------------------*/
/*                                                       */
/*   Calc.h: Header file for calc.c (C99)                */
/*                                                       */
/*-------------------------------------------------------*/

#ifndef CALC_H
#define CALC_H

#include <tvision/tv.h>
#include <math.h>

#define DISPLAYLEN  25      /* Length (width) of calculator display */

typedef enum TCalcState {
    csFirst = 1,
    csValid,
    csError
} TCalcState;

enum { cmCalcButton = 200 };

typedef struct TCalcDisplay {
    TView       base;
    TCalcState  status;
    char       *number;
    char        sign;
    char        operate;    /* 'operator' is reserved in C */
    double      operand;
} TCalcDisplay;

TCalcDisplay *tcalcdisplay_init(TCalcDisplay *self, TRect *r);
void          tcalcdisplay_destroy(TCalcDisplay *self);
void          tcalcdisplay_handle_event(TCalcDisplay *self, TEvent *event);
void          tcalcdisplay_draw(TCalcDisplay *self);
void          tcalcdisplay_calc_key(TCalcDisplay *self, unsigned char key);
void          tcalcdisplay_check_first(TCalcDisplay *self);
void          tcalcdisplay_set_display(TCalcDisplay *self, double r);
void          tcalcdisplay_clear(TCalcDisplay *self);
void          tcalcdisplay_error(TCalcDisplay *self);

typedef struct TCalculator {
    TDialog base;
} TCalculator;

TCalculator *tcalculator_init(TCalculator *self);

#endif /* CALC_H */
