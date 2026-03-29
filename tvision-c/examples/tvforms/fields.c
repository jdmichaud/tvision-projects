/*-------------------------------------------------------*/
/*   Fields.c: TKeyInputLine, TNumInputLine (C99)        */
/*-------------------------------------------------------*/

#include <string.h>
#include <stdlib.h>
#include <stdio.h>

#include "fields.h"

/* TKeyInputLine */

TKeyInputLine *tkeyinputline_init(TKeyInputLine *self, const TRect *bounds, int aMaxLen)
{
    if (!self) return NULL;
    memset(self, 0, sizeof(*self));
    /* TODO: tinputline_init(&self->base, bounds, aMaxLen); */
    (void)bounds;
    (void)aMaxLen;
    return self;
}

int tkeyinputline_valid(TKeyInputLine *self, unsigned short command)
{
    int ok = 1;
    if (command != cmCancel && command != cmValid) {
        /* TODO: if (strlen(self->base.data) == 0) {
               tview_select(&self->base.base);
               messageBox("This field cannot be empty.", mfError | mfOKButton);
               ok = 0;
           }
        */
    }
    if (ok) {
        /* TODO: return tinputline_valid(&self->base, command); */
        return 1;
    }
    return 0;
    (void)self;
}

/* TNumInputLine */

TNumInputLine *tnuminputline_init(TNumInputLine *self, const TRect *bounds,
                                  int aMaxLen, int32_t aMin, int32_t aMax)
{
    if (!self) return NULL;
    memset(self, 0, sizeof(*self));
    /* TODO: tinputline_init(&self->base, bounds, aMaxLen); */
    self->min = aMin;
    self->max = aMax;
    (void)bounds;
    (void)aMaxLen;
    return self;
}

unsigned short tnuminputline_data_size(TNumInputLine *self)
{
    (void)self;
    return sizeof(int32_t);
}

void tnuminputline_get_data(TNumInputLine *self, void *rec)
{
    /* TODO: *(int32_t *)rec = atol(self->base.data); */
    (void)self;
    *(int32_t *)rec = 0;
}

void tnuminputline_set_data(TNumInputLine *self, void *rec)
{
    /* TODO:
       char buf[32];
       snprintf(buf, sizeof(buf), "%ld", (long)*(int32_t *)rec);
       strcpy(self->base.data, buf);
       tinputline_select_all(&self->base, 1);
    */
    (void)self;
    (void)rec;
}

int tnuminputline_valid(TNumInputLine *self, unsigned short command)
{
    int32_t value;
    int ok = 1;

    if (command != cmCancel && command != cmValid) {
        /* TODO:
           if (strlen(self->base.data) == 0)
               strcpy(self->base.data, "0");
           value = atol(self->base.data);
           if (value == 0 || value < self->min || value > self->max) {
               tview_select(&self->base.base);
               messageBox(mfError | mfOKButton, "Number must be from %ld to %ld.",
                   (long)self->min, (long)self->max);
               tinputline_select_all(&self->base, 1);
               ok = 0;
           }
        */
        (void)value;
    }
    if (ok) {
        /* TODO: return tinputline_valid(&self->base, command); */
        return 1;
    }
    return 0;
    (void)self;
}
