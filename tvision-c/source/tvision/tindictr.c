/*------------------------------------------------------------*/
/* filename -       tindictr.c                                */
/*                                                            */
/* function(s)                                                */
/*            TIndicator member functions                     */
/*------------------------------------------------------------*/

#include <tvision/views.h>
#include <tvision/scrncell.h>
#include <tvision/ttext.h>
#include <string.h>
#include <stdio.h>

/* TIndicator structure */
typedef struct TIndicator {
    TView view;
    TPoint location;
    Boolean modified;
} TIndicator;

/* Frame characters */
static const char tindicator_dragFrame = '\xCD';
static const char tindicator_normalFrame = '\xC4';

/* Vtable forward declarations */
static void tindicator_draw_impl(TView *self);
static void tindicator_set_state_impl(TView *self, ushort aState, Boolean enable);

static const TViewVTable tindicator_vtable = {
    { NULL }, /* destroy */
    NULL,     /* handleEvent */
    tindicator_draw_impl,
    tindicator_set_state_impl,
    tview_map_color,
    NULL, /* changeBounds */
    NULL, /* shutDown */
    NULL, /* getHelpCtx */
    NULL, /* valid */
    NULL, /* getEvent */
    NULL, /* putEvent */
    NULL, /* getMessage */
    NULL  /* sizeLimits */
};

/* cpIndicator: maps indicator indices to window-level palette indices.
 * Matches C++ cpIndicator = "\x02\x03" */
static const uchar cpIndicator[] = { 0x02, 0x03 };

void tindicator_init(TIndicator *self, TRect bounds)
{
    tview_init(&self->view, bounds);
    self->view.base.vtable = (const TObjectVTable *)&tindicator_vtable;
    self->view.palette = cpIndicator;
    self->view.paletteLen = sizeof(cpIndicator);
    self->view.growMode = gfGrowLoY | gfGrowHiY;
    self->location.x = 0;
    self->location.y = 0;
    self->modified = False;
}

void tindicator_destroy(TIndicator *self)
{
    (void)self;
}

void tindicator_draw(TIndicator *self)
{
    if (self->view.owner == NULL)
        return;

    TGroup *grp = (TGroup *)self->view.owner;
    if (grp->buffer == NULL)
        return;

    /* Get color */
    TColorAttr color;
    char frame;
    if ((self->view.state & sfDragging) == 0) {
        const TViewVTable *vt = (const TViewVTable *)self->view.base.vtable;
        color = vt->mapColor ? vt->mapColor(&self->view, 1) : tv_colorattr(2);
        frame = tindicator_dragFrame;
    } else {
        const TViewVTable *vt = (const TViewVTable *)self->view.base.vtable;
        color = vt->mapColor ? vt->mapColor(&self->view, 2) : tv_colorattr(3);
        frame = tindicator_normalFrame;
    }

    /* Build indicator line */
    int ox = self->view.origin.x;
    int oy = self->view.origin.y;
    int width = self->view.size.x;

    if (oy >= 0 && oy < grp->view.size.y) {
        TScreenCell *row = &grp->buffer[oy * grp->view.size.x + ox];
        size_t rowLen = (size_t)width;
        if (rowLen > (size_t)(grp->view.size.x - ox))
            rowLen = (size_t)(grp->view.size.x - ox);

        /* Fill with frame char */
        for (size_t i = 0; i < rowLen; i++)
            screencell_set_cell(&row[i], frame, color);

        /* Modified indicator */
        if (self->modified && rowLen > 0)
            screencell_set_cell(&row[0], 15, color); /* diamond character */

        /* Position string: " line:col " */
        char s[16];
        int n = snprintf(s, sizeof(s), " %d:%d ", self->location.y + 1, self->location.x + 1);
        if (n < 0) n = 0;

        /* Find colon position for alignment */
        const char *colon = strchr(s, ':');
        int colonPos = colon ? (int)(colon - s) : 0;
        int startX = 8 - colonPos;
        if (startX < 0) startX = 0;

        for (int i = 0; i < n && (size_t)(startX + i) < rowLen; i++)
            screencell_set_cell(&row[startX + i], s[i], color);
    }
}

static void tindicator_draw_impl(TView *self)
{
    tindicator_draw((TIndicator *)self);
}

void tindicator_set_state(TIndicator *self, ushort aState, Boolean enable)
{
    tview_set_state(&self->view, aState, enable);
    if (aState == sfDragging)
        tview_draw_view(&self->view);
}

static void tindicator_set_state_impl(TView *self, ushort aState, Boolean enable)
{
    tindicator_set_state((TIndicator *)self, aState, enable);
}

void tindicator_set_value(TIndicator *self, TPoint aLocation, Boolean aModified)
{
    if (self->location.x != aLocation.x ||
        self->location.y != aLocation.y ||
        self->modified != aModified) {
        self->location = aLocation;
        self->modified = aModified;
        tview_draw_view(&self->view);
    }
}
