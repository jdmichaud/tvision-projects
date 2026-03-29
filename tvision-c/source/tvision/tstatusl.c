/*------------------------------------------------------------*/
/* filename -       tstatusl.c                                */
/*                                                            */
/* function(s)                                                */
/*                  TStatusLine member functions               */
/*------------------------------------------------------------*/

#include <tvision/tv.h>
#include <stdlib.h>
#include <string.h>

/* TStatusItem */

TStatusItem *tstatusitem_create(const char *aText, ushort aKey, ushort aCmd)
{
    TStatusItem *item = (TStatusItem *)malloc(sizeof(TStatusItem));
    if (item == NULL)
        return NULL;
    item->text = aText; /* Not owned - caller keeps the string alive */
    item->keyCode = aKey;
    item->command = aCmd;
    item->next = NULL;
    return item;
}

void tstatusitem_destroy(TStatusItem *item)
{
    /* Does not free text - it is not owned */
    free(item);
}

/* TStatusDef */

TStatusDef *tstatusdef_create(ushort aMin, ushort aMax, TStatusItem *aItems)
{
    TStatusDef *def = (TStatusDef *)malloc(sizeof(TStatusDef));
    if (def == NULL)
        return NULL;
    def->min = aMin;
    def->max = aMax;
    def->items = aItems;
    def->next = NULL;
    return def;
}

void tstatusdef_destroy(TStatusDef *def)
{
    /* Destroy all items in this def */
    TStatusItem *item = def->items;
    while (item != NULL)
    {
        TStatusItem *next = item->next;
        tstatusitem_destroy(item);
        item = next;
    }
    free(def);
}

/* Builder helpers */

TStatusDef *tstatusdef_add_item(TStatusDef *def, TStatusItem *item)
{
    if (def == NULL)
        return NULL;
    /* Append item to end of def's item list */
    if (def->items == NULL)
    {
        def->items = item;
    }
    else
    {
        TStatusItem *p = def->items;
        while (p->next != NULL)
            p = p->next;
        p->next = item;
    }
    return def;
}

TStatusDef *tstatusdef_chain(TStatusDef *d1, TStatusDef *d2)
{
    if (d1 == NULL)
        return d2;
    TStatusDef *p = d1;
    while (p->next != NULL)
        p = p->next;
    p->next = d2;
    return d1;
}

/* TStatusLine - find items matching current helpCtx */
static void tstatusline_find_items(TStatusLine *self)
{
    TStatusDef *p = self->defs;
    while (p != NULL && (self->view.helpCtx < p->min || self->view.helpCtx > p->max))
        p = p->next;
    self->items = (p == NULL) ? NULL : p->items;
}

/* TStatusLine - find which item the mouse is in */
static TStatusItem *tstatusline_item_mouse_is_in(TStatusLine *self, TPoint mouse)
{
    if (mouse.y != 0)
        return NULL;

    ushort i = 0;
    TStatusItem *t = self->items;
    while (t != NULL)
    {
        if (t->text != NULL)
        {
            ushort k = i + (ushort)tv_cstrlen(tv_sv(t->text)) + 2;
            if (mouse.x >= (int)i && mouse.x < (int)k)
                return t;
            i = k;
        }
        t = t->next;
    }
    return NULL;
}

/* TStatusLine vtable */
static void tstatusline_draw_impl(TView *self)
{
    tstatusline_draw((TStatusLine *)self);
}

static void tstatusline_handle_event_impl(TView *self, TEvent *event)
{
    tstatusline_handle_event((TStatusLine *)self, event);
}

static TViewVTable tstatusline_vtable;
static Boolean tstatusline_vtable_ready = False;

static void tstatusline_ensure_vtable(void)
{
    if (!tstatusline_vtable_ready)
    {
        TView tmp;
        tview_init(&tmp, tv_rect(0,0,1,1));
        memcpy(&tstatusline_vtable, tmp.base.vtable, sizeof(TViewVTable));
        tstatusline_vtable.base.destroy = (void (*)(TObject *))tstatusline_destroy;
        tstatusline_vtable.draw = tstatusline_draw_impl;
        tstatusline_vtable.handleEvent = tstatusline_handle_event_impl;
        tstatusline_vtable_ready = True;
    }
}

/* cpStatusLine: maps status line indices to application-level palette indices.
 * Matches C++ cpStatusLine = "\x02\x03\x04\x05\x06\x07" */
static const uchar cpStatusLine[] = { 0x02, 0x03, 0x04, 0x05, 0x06, 0x07 };

/* TStatusLine constructor */
void tstatusline_init(TStatusLine *self, TRect bounds, TStatusDef *aDefs)
{
    tview_init(&self->view, bounds);
    tstatusline_ensure_vtable();
    self->view.base.vtable = (const TObjectVTable *)&tstatusline_vtable;
    self->view.palette = cpStatusLine;
    self->view.paletteLen = sizeof(cpStatusLine);
    self->defs = aDefs;
    self->items = NULL;
    self->view.options |= ofPreProcess;
    self->view.eventMask |= evBroadcast;
    self->view.growMode = gfGrowLoY | gfGrowHiX | gfGrowHiY;
    tstatusline_find_items(self);
}

/* TStatusLine destructor */
void tstatusline_destroy(TStatusLine *self)
{
    TStatusDef *def = self->defs;
    while (def != NULL)
    {
        TStatusDef *next = def->next;
        tstatusdef_destroy(def);
        def = next;
    }
    self->defs = NULL;
    self->items = NULL;
}

/* TStatusLine::draw */
void tstatusline_draw(TStatusLine *self)
{
    TDrawBuffer b;
    TAttrPair color;
    TAttrPair cNormal, cSelect, cNormDisabled, cSelDisabled;
    TStatusItem *t;
    ushort i;

    tdrawbuffer_init(&b);

    /* C++ getColor(0x0301): lo=mapColor(1), hi=mapColor(3) */
    cNormal.lo = tview_map_color(&self->view, 1);
    cNormal.hi = tview_map_color(&self->view, 3);
    cSelect.lo = tview_map_color(&self->view, 4);
    cSelect.hi = tview_map_color(&self->view, 6);
    cNormDisabled.lo = tview_map_color(&self->view, 2);
    cNormDisabled.hi = tview_map_color(&self->view, 2);
    cSelDisabled.lo = tview_map_color(&self->view, 5);
    cSelDisabled.hi = tview_map_color(&self->view, 5);

    tdrawbuffer_move_char(&b, 0, ' ', cNormal.lo, (ushort)self->view.size.x);

    t = self->items;
    i = 0;

    while (t != NULL)
    {
        if (t->text != NULL)
        {
            ushort l = (ushort)tv_cstrlen(tv_sv(t->text));
            if (i + l < (ushort)self->view.size.x)
            {
                color = cNormal;
                (void)cSelect;
                (void)cNormDisabled;
                (void)cSelDisabled;

                tdrawbuffer_move_char(&b, i, ' ', color.lo, 1);
                tdrawbuffer_move_cstr(&b, (ushort)(i + 1), tv_sv(t->text),
                                      color, 0, 0);
                tdrawbuffer_move_char(&b, (ushort)(i + l + 1), ' ', color.lo, 1);
            }
            i += l + 2;
        }
        t = t->next;
    }

    /* Hint text */
    if (i < (ushort)self->view.size.x - 2)
    {
        const char *hintText = tstatusline_hint(self, self->view.helpCtx);
        if (hintText != NULL && hintText[0] != '\0')
        {
            tdrawbuffer_move_str(&b, i, tv_sv("\xB3 "), cNormal.lo, 0, 0);
            i += 2;
            tdrawbuffer_move_str(&b, i, tv_sv(hintText), cNormal.lo,
                                 (ushort)(self->view.size.x - i), 0);
        }
    }

    tview_write_line(&self->view, 0, 0, (short)self->view.size.x, 1, b.data);
    tdrawbuffer_destroy(&b);
}

/* TStatusLine::handleEvent */
void tstatusline_handle_event(TStatusLine *self, TEvent *event)
{
    tview_handle_event(&self->view, event);

    switch (event->what)
    {
    case evKeyDown:
        if (event->keyDown.keyCode != kbNoKey)
        {
            TStatusItem *t;
            for (t = self->items; t != NULL; t = t->next)
            {
                if (event->keyDown.keyCode == t->keyCode)
                {
                    event->what = evCommand;
                    event->message.command = t->command;
                    event->message.infoPtr = NULL;
                    return;
                }
            }
        }
        break;

    case evMouseDown:
        {
            TStatusItem *t = NULL;
            TPoint mouse = tview_make_local(&self->view, event->mouse.where);
            t = tstatusline_item_mouse_is_in(self, mouse);
            if (t != NULL)
            {
                event->what = evCommand;
                event->message.command = t->command;
                event->message.infoPtr = NULL;
                /* putEvent */
                if (self->view.owner != NULL)
                    tgroup_put_event((TGroup *)self->view.owner, event);
            }
            event->what = evNothing;
            event->message.infoPtr = self;
        }
        break;

    case evBroadcast:
        if (event->message.command == cmCommandSetChanged)
            tview_draw_view(&self->view);
        break;
    }
}

/* TStatusLine::update */
void tstatusline_update(TStatusLine *self)
{
    TView *p = tview_top_view(&self->view);
    ushort h = (p != NULL) ? p->helpCtx : hcNoContext;
    if (self->view.helpCtx != h)
    {
        self->view.helpCtx = h;
        tstatusline_find_items(self);
        tview_draw_view(&self->view);
    }
}

/* TStatusLine::hint */
const char *tstatusline_hint(TStatusLine *self, ushort ctx)
{
    (void)self;
    (void)ctx;
    return "";
}
