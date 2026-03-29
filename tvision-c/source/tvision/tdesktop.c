/*------------------------------------------------------------*/
/* filename -       tdesktop.c                                */
/*                                                            */
/* function(s)                                                */
/*                  TDeskTop member functions                  */
/*------------------------------------------------------------*/

#include <tvision/tv.h>
#include <stdlib.h>
#include <string.h>

static const char defaultBkgrnd = '\xB0';

/* TBackground vtable - we copy the default TView vtable and just
 * override draw. The static vtable is initialized once at first use. */
static void tbackground_draw_impl(TView *self)
{
    tbackground_draw((TBackground *)self);
}

static TViewVTable tbackground_vtable;
static Boolean tbackground_vtable_ready = False;

static void tbackground_ensure_vtable(void)
{
    if (!tbackground_vtable_ready)
    {
        /* Copy the default vtable from a temporary TView */
        TView tmp;
        tview_init(&tmp, tv_rect(0,0,1,1));
        memcpy(&tbackground_vtable, tmp.base.vtable, sizeof(TViewVTable));
        tbackground_vtable.base.destroy = (void (*)(TObject *))tbackground_destroy;
        tbackground_vtable.draw = tbackground_draw_impl;
        tbackground_vtable_ready = True;
    }
}

/* TBackground */

void tbackground_init(TBackground *self, TRect bounds, char aPattern)
{
    tview_init(&self->view, bounds);
    tbackground_ensure_vtable();
    self->view.base.vtable = (const TObjectVTable *)&tbackground_vtable;
    self->view.growMode = gfGrowHiX | gfGrowHiY;
    self->pattern = aPattern;
}

void tbackground_destroy(TBackground *self)
{
    (void)self;
}

void tbackground_draw(TBackground *self)
{
    TDrawBuffer b;
    tdrawbuffer_init(&b);
    tdrawbuffer_move_char(&b, 0, self->pattern,
                          tview_map_color(&self->view, 1),
                          self->view.size.x);
    tview_write_line(&self->view, 0, 0, self->view.size.x, self->view.size.y,
                     b.data);
    tdrawbuffer_destroy(&b);
}

/* TDeskTop */

static Boolean tileable(TView *p)
{
    return (Boolean)((p->options & ofTileable) != 0 && (p->state & sfVisible) != 0);
}

void tdesktop_init(TDeskTop *self, TRect bounds)
{
    tgroup_init(&self->group, bounds);
    self->group.view.growMode = gfGrowHiX | gfGrowHiY;
    self->tileColumnsFirst = False;
    self->createBackground = tdesktop_init_background;

    if (self->createBackground != NULL) {
        TRect ext = tview_get_extent(&self->group.view);
        self->background = self->createBackground(ext);
        if (self->background != NULL)
            tgroup_insert(&self->group, (TView *)self->background);
    } else {
        self->background = NULL;
    }
}

void tdesktop_destroy(TDeskTop *self)
{
    tgroup_destroy(&self->group);
}

void tdesktop_shut_down(TDeskTop *self)
{
    self->background = NULL;
    tgroup_destroy(&self->group);
}

TBackground *tdesktop_init_background(TRect r)
{
    TBackground *bg = (TBackground *)malloc(sizeof(TBackground));
    if (bg != NULL)
        tbackground_init(bg, r, defaultBkgrnd);
    return bg;
}

/* Cascade */

static short cascadeNum;
static TView *lastCascadeView;

static void doCount(TView *p, void *arg)
{
    (void)arg;
    if (tileable(p)) {
        cascadeNum++;
        lastCascadeView = p;
    }
}

static void doCascade(TView *p, void *r)
{
    if (tileable(p) && cascadeNum >= 0) {
        TRect nr = *(TRect *)r;
        nr.a.x += cascadeNum;
        nr.a.y += cascadeNum;
        tview_locate(p, &nr);
        cascadeNum--;
    }
}

void tdesktop_cascade(TDeskTop *self, TRect r)
{
    TPoint minP, maxP;
    cascadeNum = 0;
    tgroup_for_each(&self->group, doCount, NULL);
    if (cascadeNum > 0) {
        tview_size_limits(lastCascadeView, &minP, &maxP);
        if (minP.x > r.b.x - r.a.x - cascadeNum ||
            minP.y > r.b.y - r.a.y - cascadeNum)
        {
            tdesktop_tile_error(self);
        } else {
            cascadeNum--;
            tgroup_lock(&self->group);
            tgroup_for_each(&self->group, doCascade, (void *)&r);
            tgroup_unlock(&self->group);
        }
    }
}

/* Tile */

static short iSqr(short i)
{
    short res1 = 2;
    short res2 = i / res1;
    while (abs((int)(res1 - res2)) > 1) {
        res1 = (res1 + res2) / 2;
        res2 = i / res1;
    }
    return res1 < res2 ? res1 : res2;
}

static void mostEqualDivisors(short n, short *x, short *y, Boolean favorY)
{
    short i = iSqr(n);
    if (n % i != 0) {
        if (n % (i + 1) == 0)
            i++;
    }
    if (i < (n / i))
        i = n / i;

    if (favorY) {
        *x = n / i;
        *y = i;
    } else {
        *y = n / i;
        *x = i;
    }
}

static short numCols, numRows, numTileable, leftOver, tileNum;

static void doCountTileable(TView *p, void *arg)
{
    (void)arg;
    if (tileable(p))
        numTileable++;
}

static int dividerLoc(int lo, int hi, int num, int pos)
{
    return (int)((long)(hi - lo) * pos / (long)num + lo);
}

static TRect calcTileRect(short pos, const TRect *r)
{
    short x, y;
    TRect nRect;

    short d = (numCols - leftOver) * numRows;
    if (pos < d) {
        x = pos / numRows;
        y = pos % numRows;
    } else {
        x = (pos - d) / (numRows + 1) + (numCols - leftOver);
        y = (pos - d) % (numRows + 1);
    }
    nRect.a.x = dividerLoc(r->a.x, r->b.x, numCols, x);
    nRect.b.x = dividerLoc(r->a.x, r->b.x, numCols, x + 1);
    if (pos >= d) {
        nRect.a.y = dividerLoc(r->a.y, r->b.y, numRows + 1, y);
        nRect.b.y = dividerLoc(r->a.y, r->b.y, numRows + 1, y + 1);
    } else {
        nRect.a.y = dividerLoc(r->a.y, r->b.y, numRows, y);
        nRect.b.y = dividerLoc(r->a.y, r->b.y, numRows, y + 1);
    }
    return nRect;
}

static void doTile(TView *p, void *lr)
{
    if (tileable(p)) {
        TRect r = calcTileRect(tileNum, (const TRect *)lr);
        tview_locate(p, &r);
        tileNum--;
    }
}

void tdesktop_tile(TDeskTop *self, TRect r)
{
    numTileable = 0;
    tgroup_for_each(&self->group, doCountTileable, NULL);
    if (numTileable > 0) {
        mostEqualDivisors(numTileable, &numCols, &numRows,
                          (Boolean)(!self->tileColumnsFirst));
        if (((r.b.x - r.a.x) / numCols == 0) ||
            ((r.b.y - r.a.y) / numRows == 0))
        {
            tdesktop_tile_error(self);
        } else {
            leftOver = numTileable % numCols;
            tileNum = numTileable - 1;
            tgroup_lock(&self->group);
            tgroup_for_each(&self->group, doTile, (void *)&r);
            tgroup_unlock(&self->group);
        }
    }
}

void tdesktop_tile_error(TDeskTop *self)
{
    (void)self;
}

/* Handle event */

void tdesktop_handle_event(TDeskTop *self, TEvent *event)
{
    tgroup_handle_event(&self->group, event);
    if (event->what == evCommand) {
        switch (event->message.command) {
        case cmNext:
            if (tgroup_valid(&self->group, cmReleasedFocus))
                tgroup_select_next(&self->group, False);
            break;
        case cmPrev:
            if (tgroup_valid(&self->group, cmReleasedFocus)) {
                if (self->group.current != NULL && self->background != NULL)
                    tview_put_in_front_of(self->group.current,
                                          (TView *)self->background);
            }
            break;
        default:
            return;
        }
        event->what = evNothing;
        event->message.infoPtr = self;
    }
}
