/*---------------------------------------------------------*/
/*   Backgrnd.h : Header file for backgrnd.c (C99)         */
/*---------------------------------------------------------*/

#ifndef BACKGRND_H
#define BACKGRND_H

#include <tvision/tv.h>

typedef struct TChBackground {
    TDialog    base;
    TBackground *background;
    TInputLine  *input;
} TChBackground;

TChBackground *tchbackground_init(TChBackground *self, void *bg);

#endif /* BACKGRND_H */
