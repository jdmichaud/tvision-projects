/*------------------------------------------------------------*/
/* filename - tvcursor.c                                     */
/*                                                           */
/* function(s)                                               */
/*                  TView resetCursor member function         */
/*------------------------------------------------------------*/

#include <tvision/tv.h>

typedef struct {
    TView *self;
    int x, y;
} TVCursor;

static int tvcursor_compute_caret_size(TVCursor *c);
static Boolean tvcursor_caret_covered(const TVCursor *c, TView *v);
static int tvcursor_decide_caret_size(const TVCursor *c);

void tview_reset_cursor(TView *self)
{
    TVCursor c;
    int caretSize;

    c.self = self;
    c.x = self->cursor.x;
    c.y = self->cursor.y;

    caretSize = tvcursor_compute_caret_size(&c);

    /* In C99 version, caret position and size are managed via
     * the display buffer / platform layer. For now, just compute
     * them; the actual hardware write happens during flush. */
    (void)caretSize;
}

static int tvcursor_compute_caret_size(TVCursor *c)
{
    TView *v;

    if (~c->self->state & (sfVisible | sfCursorVis | sfFocused))
        return 0;

    v = c->self;
    while (0 <= c->y && c->y < v->size.y && 0 <= c->x && c->x < v->size.x)
    {
        c->y += v->origin.y;
        c->x += v->origin.x;
        if (v->owner)
        {
            TView *ownerView = v->owner;
            if (ownerView->state & sfVisible)
            {
                if (tvcursor_caret_covered(c, v))
                    break;
                v = ownerView;
            }
            else
                break;
        }
        else
            return tvcursor_decide_caret_size(c);
    }
    return 0;
}

static Boolean tvcursor_caret_covered(const TVCursor *c, TView *v)
{
    TGroup *owner = (TGroup *)v->owner;
    TView *u = owner->last->next;

    for (; u != v; u = u->next)
    {
        if ((u->state & sfVisible)
            && (u->origin.y <= c->y && c->y < u->origin.y + u->size.y)
            && (u->origin.x <= c->x && c->x < u->origin.x + u->size.x))
            return True;
    }
    return False;
}

static int tvcursor_decide_caret_size(const TVCursor *c)
{
    if (c->self->state & sfCursorIns)
        return 100;
    return tscreen_cursor_lines & 0x0F;
}
