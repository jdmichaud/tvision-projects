/*-------------------------------------------------------*/
/*   Fields.h: Header for fields.c (C99)                 */
/*-------------------------------------------------------*/

#ifndef FIELDS_H
#define FIELDS_H

#include <tvision/tv.h>

/* TKeyInputLine: same as TInputLine, except invalid if empty */
typedef struct TKeyInputLine {
    TInputLine base;
} TKeyInputLine;

TKeyInputLine *tkeyinputline_init(TKeyInputLine *self, const TRect *bounds, int aMaxLen);
int             tkeyinputline_valid(TKeyInputLine *self, unsigned short command);

/* TNumInputLine: accepts only valid numeric input between min and max */
typedef struct TNumInputLine {
    TInputLine base;
    int32_t    min;
    int32_t    max;
} TNumInputLine;

TNumInputLine *tnuminputline_init(TNumInputLine *self, const TRect *bounds,
                                  int aMaxLen, int32_t aMin, int32_t aMax);
unsigned short  tnuminputline_data_size(TNumInputLine *self);
void            tnuminputline_get_data(TNumInputLine *self, void *rec);
void            tnuminputline_set_data(TNumInputLine *self, void *rec);
int             tnuminputline_valid(TNumInputLine *self, unsigned short command);

#endif /* FIELDS_H */
