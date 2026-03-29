/*------------------------------------------------------------------------*/
/* filename - drivers.c                                                   */
/*                                                                        */
/* function(s)                                                            */
/*        TDrawBuffer member functions (moveChar, moveBuf, moveStr, etc.) */
/*------------------------------------------------------------------------*/

#include <tvision/tv.h>
#include <stdlib.h>
#include <string.h>

/*------------------------------------------------------------------------*/
/*  tdrawbuffer_init / tdrawbuffer_destroy                                */
/*------------------------------------------------------------------------*/

void tdrawbuffer_init(TDrawBuffer *self)
{
    ushort w = tscreen_screen_width > 0 ? tscreen_screen_width : 80;
    ushort h = tscreen_screen_height > 0 ? tscreen_screen_height : 25;
    ushort cap = (w > h ? w : h);
    if (cap < 80) cap = 80;
    cap += 8;
    self->capacity = cap;
    self->data = (TScreenCell *)malloc(cap * sizeof(TScreenCell));
    if (self->data)
        memset(self->data, 0, cap * sizeof(TScreenCell));
}

void tdrawbuffer_destroy(TDrawBuffer *self)
{
    if (self->data) {
        free(self->data);
        self->data = NULL;
    }
}

/*------------------------------------------------------------------------*/
/*  tdrawbuffer_move_char                                                 */
/*------------------------------------------------------------------------*/

void tdrawbuffer_move_char(TDrawBuffer *self, ushort indent, char c,
                           TColorAttr attr, ushort count)
{
    if (count == 0 || indent >= self->capacity)
        return;
    if (indent + count >= self->capacity)
        count = self->capacity - indent;

    TScreenCell *dest = &self->data[indent];

    if (attr.value != 0) {
        if (c != 0) {
            TScreenCell cell;
            screencell_set_cell(&cell, (uchar)c, attr);
            while (count--)
                *dest++ = cell;
        } else {
            while (count--)
                screencell_set_attr(dest++, attr);
        }
    } else {
        while (count--)
            screencell_set_char(dest++, (uchar)c);
    }
}

/*------------------------------------------------------------------------*/
/*  tdrawbuffer_move_buf                                                  */
/*------------------------------------------------------------------------*/

void tdrawbuffer_move_buf(TDrawBuffer *self, ushort indent, const void *source,
                          TColorAttr attr, ushort count)
{
    TStringView str = tv_svn((const char *)source, count);
    tdrawbuffer_move_str(self, indent, str, attr, (ushort)0xFFFF, 0);
}

/*------------------------------------------------------------------------*/
/*  tdrawbuffer_move_str                                                  */
/*------------------------------------------------------------------------*/

ushort tdrawbuffer_move_str(TDrawBuffer *self, ushort indent, TStringView str,
                            TColorAttr attr, ushort maxStrWidth, ushort strIndent)
{
    if (indent >= self->capacity || str.len == 0)
        return 0;
    /* maxStrWidth=0 means unlimited (use remaining capacity) */
    if (maxStrWidth == 0 || indent + maxStrWidth < indent || indent + maxStrWidth >= self->capacity)
        maxStrWidth = self->capacity - indent;

    /* Simple single-byte implementation */
    size_t i = indent;
    size_t j = 0;
    size_t w = 0;
    size_t limit = indent + maxStrWidth;

    /* Skip strIndent columns */
    while (j < str.len && w < strIndent) {
        j++;
        w++;
    }

    /* Copy characters */
    while (j < str.len && i < limit) {
        TScreenCell cell;
        memset(&cell, 0, sizeof(cell));
        screencell_set_char(&cell, str.str[j]);
        if (attr.value != 0)
            screencell_set_attr(&cell, attr);
        self->data[i] = cell;
        i++;
        j++;
    }

    return (ushort)(i - indent);
}

/*------------------------------------------------------------------------*/
/*  tdrawbuffer_move_cstr                                                 */
/*------------------------------------------------------------------------*/

ushort tdrawbuffer_move_cstr(TDrawBuffer *self, ushort indent, TStringView str,
                             TAttrPair attrs, ushort maxStrWidth, ushort strIndent)
{
    if (indent >= self->capacity || str.len == 0)
        return 0;
    /* maxStrWidth=0 means unlimited (use remaining capacity) */
    if (maxStrWidth == 0 || indent + maxStrWidth < indent || indent + maxStrWidth >= self->capacity)
        maxStrWidth = self->capacity - indent;

    size_t i = indent;
    size_t j = 0;
    size_t w = 0;
    int toggle = 1;
    TColorAttr curAttr = attrs.lo;
    size_t limit = indent + maxStrWidth;

    while (j < str.len) {
        if (str.str[j] == '~') {
            curAttr = toggle ? attrs.hi : attrs.lo;
            toggle = 1 - toggle;
            j++;
        } else {
            if (w >= strIndent) {
                if (i >= limit)
                    break;
                TScreenCell cell;
                memset(&cell, 0, sizeof(cell));
                screencell_set_char(&cell, str.str[j]);
                screencell_set_attr(&cell, curAttr);
                self->data[i] = cell;
                i++;
            }
            j++;
            w++;
        }
    }

    return (ushort)(i - indent);
}
