/*------------------------------------------------------------*/
/* filename - tsurface.c                                     */
/*                                                           */
/* function(s)                                               */
/*                  TDrawSurface / TSurfaceView               */
/*------------------------------------------------------------*/

#include <tvision/tv.h>
#include <stdlib.h>
#include <string.h>

/* ---- TDrawSurface ---- */

typedef struct TDrawSurface {
    TScreenCell *data;
    size_t dataLength;
    TPoint size;
} TDrawSurface;

/* Forward declaration */
void tv_draw_surface_resize(TDrawSurface *s, TPoint aSize);

void tv_draw_surface_init(TDrawSurface *s)
{
    memset(s, 0, sizeof(*s));
}

void tv_draw_surface_init_sized(TDrawSurface *s, TPoint aSize)
{
    memset(s, 0, sizeof(*s));
    tv_draw_surface_resize(s, aSize);
}

void tv_draw_surface_destroy(TDrawSurface *s)
{
    free(s->data);
    s->data = NULL;
    s->dataLength = 0;
}

void tv_draw_surface_resize(TDrawSurface *s, TPoint aSize)
{
    if (aSize.x > 0 && aSize.y > 0)
    {
        size_t newLength = (size_t)aSize.x * aSize.y;
        size_t sz = newLength * sizeof(TScreenCell);

        if (newLength <= s->dataLength)
        {
            void *newData = realloc(s->data, sz);
            if (newData)
            {
                s->data = (TScreenCell *)newData;
                memset(s->data, 0, sz);
            }
        }
        else
        {
            free(s->data);
            s->data = (TScreenCell *)malloc(sz);
            if (s->data)
                memset(s->data, 0, sz);
        }

        if (s->data == NULL && newLength != 0)
            abort();

        s->dataLength = newLength;
    }
    else
    {
        free(s->data);
        s->data = NULL;
        s->dataLength = 0;
    }
    s->size = aSize;
}

void tv_draw_surface_clear(TDrawSurface *s)
{
    if (s->data)
        memset(s->data, 0, s->dataLength * sizeof(TScreenCell));
}

const TScreenCell *tv_draw_surface_at(const TDrawSurface *s, int row, int col)
{
    return &s->data[row * s->size.x + col];
}
