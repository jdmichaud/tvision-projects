/*------------------------------------------------------------*/
/* filename -       tstatict.c                                */
/*                                                            */
/* function(s)                                                */
/*                  TStaticText member functions               */
/*------------------------------------------------------------*/

#include <tvision/tv.h>
#include <stdlib.h>
#include <string.h>

#define EOS '\0'

/* cpStaticText: maps static text indices to dialog-level palette indices.
 * Matches C++ cpStaticText = "\x06" */
static const uchar cpStaticText[] = { 0x06 };

/* Defined in views.c */
extern void tstatictext_set_vtable(TStaticText *self);

void tstatictext_init(TStaticText *self, TRect bounds, const char *aText)
{
    tview_init(&self->view, bounds);
    tstatictext_set_vtable(self);
    self->view.palette = cpStaticText;
    self->view.paletteLen = sizeof(cpStaticText);
    self->text = tv_new_str(aText);
    self->view.growMode |= gfFixed;
}

void tstatictext_destroy(TStaticText *self)
{
    if (self->text != NULL) {
        free((void *)self->text);
        self->text = NULL;
    }
}

void tstatictext_draw(TStaticText *self)
{
    TColorAttr color;
    Boolean center;
    int i, j, l, p, y;
    TDrawBuffer b;
    char buf[256];
    const char *s;
    int slen;

    tdrawbuffer_init(&b);

    color = tview_map_color(&self->view, 1);
    tstatictext_get_text(self, buf);
    s = buf;
    slen = (int)strlen(s);

    /* If text is not truncated, use original text pointer */
    if (self->text != NULL && slen > 0 &&
        strncmp(s, self->text, (size_t)slen) == 0)
    {
        s = self->text;
        slen = (int)strlen(s);
    }

    l = slen;
    p = 0;
    y = 0;
    center = False;

    while (y < self->view.size.y) {
        tdrawbuffer_move_char(&b, 0, ' ', color, (ushort)self->view.size.x);
        if (p < l) {
            if (s[p] == 3) {
                center = True;
                ++p;
            }
            i = p;
            /* Find end of line - word wrap */
            int last = p;
            {
                int w = 0;
                int k = p;
                while (k < l && w < self->view.size.x) {
                    k++;
                    w++;
                }
                last = k;
            }

            do {
                j = p;
                while (p < l && s[p] == ' ')
                    ++p;
                while (p < l && s[p] != ' ' && s[p] != '\n')
                    ++p;
            } while (p < l && p < last && s[p] != '\n');

            if (p > last) {
                if (j > i)
                    p = j;
                else
                    p = last;
            }

            int width = tv_strwidth(tv_svn(s + i, (size_t)(p - i)));
            if (center == True)
                j = (self->view.size.x - width) / 2;
            else
                j = 0;
            tdrawbuffer_move_str(&b, (ushort)j, tv_svn(s + i, (size_t)(p - i)),
                                 color, (ushort)width, 0);

            while (p < l && s[p] == ' ')
                p++;
            if (p < l && s[p] == '\n') {
                center = False;
                p++;
            }
        }
        tview_write_line(&self->view, 0, (short)y, self->view.size.x, 1, b.data);
        y++;
    }

    tdrawbuffer_destroy(&b);
}

void tstatictext_get_text(TStaticText *self, char *s)
{
    if (self->text == NULL) {
        *s = EOS;
    } else {
        strncpy(s, self->text, 255);
        s[255] = EOS;
    }
}
