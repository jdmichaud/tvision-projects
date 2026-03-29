/*------------------------------------------------------------*/
/* filename - tvwrite.c                                      */
/*                                                           */
/* function(s)                                               */
/*                  TView write member functions              */
/*------------------------------------------------------------*/

#include <tvision/tv.h>
#include <string.h>
#include <stdlib.h>

extern TPoint tv_shadow_size;
extern TColorAttr tv_shadow_attr;

/* ---- TVWrite state ---- */

typedef struct {
    short X, Y, Count, wOffset;
    const TScreenCell *Buffer;
    TView *Target;
    int edx, esi;
} TVWrite;

/* Forward declarations */
static void tvw_L0(TVWrite *w, TView *dest, short x, short y, short count, const TScreenCell *b);
static void tvw_L10(TVWrite *w, TView *dest);
static void tvw_L20(TVWrite *w, TView *dest);
static void tvw_L30(TVWrite *w, TView *dest);
static void tvw_L40(TVWrite *w, TView *dest);
static void tvw_L50(TVWrite *w, TGroup *owner);

static TColorAttr apply_shadow(TColorAttr attr)
{
    /* Match C++ applyShadow for legacy (BIOS) attributes:
     * If the background is non-black, use shadowAttr (0x08 = dark gray on black).
     * If the background is black, reverse the shadow (black on dark gray).
     * This produces the standard Turbo Vision shadow effect. */
    uint8_t bios = (uint8_t)(attr.value & 0xFF);
    uint8_t bg = (bios >> 4) & 0x0F;
    TColorAttr result;
    if (bg != 0)
        result = tv_shadow_attr; /* dark gray on black */
    else {
        /* Reverse: swap fg/bg of shadow attr */
        uint8_t sa = (uint8_t)(tv_shadow_attr.value & 0xFF);
        result.value = ((sa & 0x0F) << 4) | ((sa >> 4) & 0x0F);
    }
    return result;
}

static void copy_cell_shadow(TScreenCell *dst, const TScreenCell *src, int count, int shadow)
{
    int i;
    if (!shadow)
    {
        memcpy(dst, src, (size_t)count * sizeof(TScreenCell));
    }
    else
    {
        for (i = 0; i < count; ++i)
        {
            dst[i] = src[i];
            dst[i].attr = apply_shadow(src[i].attr);
        }
    }
}

void tview_write_view(TView *self, short x, short y, short count, const TScreenCell *b)
{
    TVWrite w;
    memset(&w, 0, sizeof(w));
    tvw_L0(&w, self, x, y, count, b);
}

static void tvw_L0(TVWrite *w, TView *dest, short x, short y, short count, const TScreenCell *b)
{
    w->X = x;
    w->Y = y;
    w->Count = count;
    w->Buffer = b;
    w->wOffset = x;
    w->Count += x;
    w->edx = 0;

    if (0 <= w->Y && w->Y < dest->size.y)
    {
        if (w->X < 0)
            w->X = 0;
        if (w->Count > dest->size.x)
            w->Count = dest->size.x;
        if (w->X < w->Count)
            tvw_L10(w, dest);
    }
}

static void tvw_L10(TVWrite *w, TView *dest)
{
    TGroup *owner = (TGroup *)dest->owner;
    if ((dest->state & sfVisible) && owner)
    {
        w->Target = dest;
        w->Y += dest->origin.y;
        w->X += dest->origin.x;
        w->Count += dest->origin.x;
        w->wOffset += dest->origin.x;
        if (owner->clip.a.y <= w->Y && w->Y < owner->clip.b.y)
        {
            if (w->X < owner->clip.a.x)
                w->X = owner->clip.a.x;
            if (w->Count > owner->clip.b.x)
                w->Count = owner->clip.b.x;
            if (w->X < w->Count)
                tvw_L20(w, owner->last);
        }
    }
}

static void tvw_L20(TVWrite *w, TView *dest)
{
    TView *next = dest->next;
    if (next == w->Target)
    {
        tvw_L40(w, next);
    }
    else
    {
        if ((next->state & sfVisible) && next->origin.y <= w->Y)
        {
            do {
                w->esi = next->origin.y + next->size.y;
                if (w->Y < w->esi)
                {
                    w->esi = next->origin.x;
                    if (w->X < w->esi)
                    {
                        if (w->Count > w->esi)
                            tvw_L30(w, next);
                        else break;
                    }
                    w->esi += next->size.x;
                    if (w->X < w->esi)
                    {
                        if (w->Count > w->esi)
                            w->X = (short)w->esi;
                        else return;
                    }
                    if ((next->state & sfShadow) && next->origin.y + tv_shadow_size.y <= w->Y)
                        w->esi += tv_shadow_size.x;
                    else break;
                }
                else if ((next->state & sfShadow) && w->Y < w->esi + tv_shadow_size.y)
                {
                    w->esi = next->origin.x + tv_shadow_size.x;
                    if (w->X < w->esi)
                    {
                        if (w->Count > w->esi)
                            tvw_L30(w, next);
                        else break;
                    }
                    w->esi += next->size.x;
                }
                else break;

                if (w->X < w->esi)
                {
                    w->edx++;
                    if (w->Count > w->esi)
                    {
                        tvw_L30(w, next);
                        w->edx--;
                    }
                }
            } while (0);
        }
        tvw_L20(w, next);
    }
}

static void tvw_L30(TVWrite *w, TView *dest)
{
    TView *savedTarget = w->Target;
    int savedWOffset = w->wOffset;
    int savedSesi = w->esi;
    int savedEdx = w->edx;
    int savedCount = w->Count;
    int savedY = w->Y;

    w->Count = (short)w->esi;
    tvw_L20(w, dest);

    w->Y = (short)savedY;
    w->Count = (short)savedCount;
    w->edx = savedEdx;
    w->esi = savedSesi;
    w->wOffset = (short)savedWOffset;
    w->Target = savedTarget;
    w->X = (short)w->esi;
}

static void tvw_L40(TVWrite *w, TView *dest)
{
    TGroup *owner = (TGroup *)dest->owner;
    if (owner->buffer)
        tvw_L50(w, owner);
    if (owner->lockFlag == 0)
        tvw_L10(w, (TView *)owner);
}

static void tvw_L50(TVWrite *w, TGroup *owner)
{
    TScreenCell *dst = &owner->buffer[w->Y * owner->view.size.x + w->X];
    const TScreenCell *src = &w->Buffer[w->X - w->wOffset];

    copy_cell_shadow(dst, src, w->Count - w->X, w->edx);

    /* If writing to the screen buffer, notify the display */
    if (owner->buffer == tscreen_screen_buffer)
    {
        /* In the C99 version, the display buffer handles this through
         * the platform layer. The screen buffer is the display buffer. */
    }
}

/* ---- High-level write functions ---- */

void tview_write_buf(TView *self, short x, short y, short w, short h, const TScreenCell *b)
{
    while (h-- > 0)
    {
        tview_write_view(self, x, y++, w, b);
        b += w;
    }
}

void tview_write_line(TView *self, short x, short y, short w, short h, const TScreenCell *b)
{
    while (h-- > 0)
    {
        tview_write_view(self, x, y++, w, b);
    }
}

void tview_write_char(TView *self, short x, short y, char c, uchar color, short count)
{
    const TViewVTable *vt;
    TColorAttr attr;
    TScreenCell *buf;
    int i;

    if (count > self->size.x)
        count = self->size.x;
    if (count <= 0)
        return;

    vt = (const TViewVTable *)self->base.vtable;
    attr = vt->mapColor(self, color);

    buf = (TScreenCell *)malloc((size_t)count * sizeof(TScreenCell));
    if (!buf) return;

    for (i = 0; i < count; ++i)
        screencell_set_cell(&buf[i], c, attr);

    tview_write_view(self, x, y, count, buf);
    free(buf);
}

void tview_write_str(TView *self, short x, short y, const char *str, uchar color)
{
    TStringView text = tv_sv(str);
    int count = (int)ttext_width(text);
    const TViewVTable *vt;
    TColorAttr attr;
    TScreenCell *buf;

    if (count > self->size.x)
        count = self->size.x;
    if (count <= 0)
        return;

    vt = (const TViewVTable *)self->base.vtable;
    attr = vt->mapColor(self, color);

    buf = (TScreenCell *)malloc((size_t)count * sizeof(TScreenCell));
    if (!buf) return;

    memset(buf, 0, (size_t)count * sizeof(TScreenCell));
    ttext_draw_str_attr(buf, (size_t)count, 0, text, 0, attr);

    tview_write_view(self, x, y, (short)count, buf);
    free(buf);
}
