/*------------------------------------------------------------*/
/* filename -       palette.c                                 */
/*                                                            */
/* function(s)                                                */
/*                  TPalette member functions                  */
/*------------------------------------------------------------*/

#include <tvision/tv.h>
#include <stdlib.h>
#include <string.h>

/* TPalette constructor from char data */
void tpalette_init(TPalette *self, const char *d, ushort len)
{
    self->data = (TColorAttr *)malloc(((size_t)len + 1) * sizeof(TColorAttr));
    if (self->data != NULL)
    {
        self->data[0].value = len;
        for (ushort i = 0; i < len; i++)
            self->data[i + 1] = tv_colorattr((uchar)d[i]);
    }
}

/* TPalette copy constructor */
void tpalette_init_copy(TPalette *self, const TPalette *other)
{
    ushort len = (ushort)other->data[0].value;
    self->data = (TColorAttr *)malloc(((size_t)len + 1) * sizeof(TColorAttr));
    if (self->data != NULL)
    {
        memcpy(self->data, other->data, ((size_t)len + 1) * sizeof(TColorAttr));
    }
}

/* TPalette destructor */
void tpalette_destroy(TPalette *self)
{
    free(self->data);
    self->data = NULL;
}

/* TPalette assignment */
void tpalette_assign(TPalette *self, const TPalette *other)
{
    if (self->data != other->data)
    {
        ushort selfLen = (ushort)self->data[0].value;
        ushort otherLen = (ushort)other->data[0].value;
        if (selfLen != otherLen)
        {
            free(self->data);
            self->data = (TColorAttr *)malloc(((size_t)otherLen + 1) * sizeof(TColorAttr));
            if (self->data == NULL)
                return;
            self->data[0].value = otherLen;
        }
        memcpy(self->data + 1, other->data + 1, (size_t)self->data[0].value * sizeof(TColorAttr));
    }
}
