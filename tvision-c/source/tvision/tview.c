/*------------------------------------------------------------*/
/* filename -       tview.c                                   */
/*                                                            */
/* function(s)                                                */
/*                  Full TView member functions                */
/*------------------------------------------------------------*/

#include <tvision/tv.h>
#include <tvision/internal/debuglog.h>
#include <stdlib.h>
#include <string.h>
#include <limits.h>

/* These globals are defined in tvtext1.c:
 *   tv_shadow_size, tv_shadow_attr, tv_show_markers, tv_command_set_changed
 */
extern TPoint tv_shadow_size;
extern TColorAttr tv_shadow_attr;
extern Boolean tv_show_markers;
extern Boolean tv_command_set_changed;

/* Current command set */
static TCommandSet tv_cur_command_set;
static Boolean tv_commands_initialized = False;

/* TheTopView - used by TopView/execView */
TView *tv_the_top_view = NULL;

static void ensure_commands_initialized(void)
{
    if (!tv_commands_initialized) {
        int i;
        tcmdset_init(&tv_cur_command_set);
        for (i = 0; i < 256; i++)
            tcmdset_enable_cmd(&tv_cur_command_set, i);
        tcmdset_disable_cmd(&tv_cur_command_set, cmZoom);
        tcmdset_disable_cmd(&tv_cur_command_set, cmClose);
        tcmdset_disable_cmd(&tv_cur_command_set, cmResize);
        tcmdset_disable_cmd(&tv_cur_command_set, cmNext);
        tcmdset_disable_cmd(&tv_cur_command_set, cmPrev);
        tv_commands_initialized = True;
    }
}

/* Utility: clamp */
static int range_val(int val, int minV, int maxV)
{
    if (minV > maxV) minV = maxV;
    if (val < minV) return minV;
    if (val > maxV) return maxV;
    return val;
}

static int balanced_range(int val, int minV, int maxV, int *balance)
{
    if (minV > maxV) maxV = minV;
    if (val < minV) {
        *balance += val - minV;
        return minV;
    } else if (val > maxV) {
        *balance += val - maxV;
        return maxV;
    } else {
        int offset = range_val(val + *balance, minV, maxV) - val;
        *balance -= offset;
        return val + offset;
    }
}

static void fit_to_limits(int a, int *b, int minV, int maxV, int *balance)
{
    *b = a + balanced_range(*b - a, minV, maxV, balance);
}

static void grow_helper(TView *p, int s, int d, int *i)
{
    if (p->growMode & gfGrowRel) {
        if (s != d)
            *i = (*i * s + ((s - d) >> 1)) / (s - d);
    } else {
        *i += d;
    }
}

/* TView implementation */

void tview_calc_bounds(TView *self, TRect *bounds, TPoint delta)
{
    *bounds = tview_get_bounds(self);
    TGroup *grp = (TGroup *)self->owner;

    short s = grp->view.size.x;
    short d = delta.x;

    if ((self->growMode & gfGrowLoX) != 0)
        grow_helper(self, s, d, &bounds->a.x);
    if ((self->growMode & gfGrowHiX) != 0)
        grow_helper(self, s, d, &bounds->b.x);

    s = grp->view.size.y;
    d = delta.y;

    if ((self->growMode & gfGrowLoY) != 0)
        grow_helper(self, s, d, &bounds->a.y);
    if ((self->growMode & gfGrowHiY) != 0)
        grow_helper(self, s, d, &bounds->b.y);

    TPoint minLim, maxLim;
    tview_size_limits(self, &minLim, &maxLim);
    fit_to_limits(bounds->a.x, &bounds->b.x, minLim.x, maxLim.x,
                  &self->resizeBalance.x);
    fit_to_limits(bounds->a.y, &bounds->b.y, minLim.y, maxLim.y,
                  &self->resizeBalance.y);
}

void tview_change_bounds(TView *self, TRect bounds)
{
    tview_set_bounds(self, bounds);
    tview_draw_view(self);
}

void tview_clear_event(TView *self, TEvent *event)
{
    event->what = evNothing;
    event->message.infoPtr = self;
}

Boolean tview_contains_mouse(TView *self, TEvent *event)
{
    return (Boolean)((self->state & sfVisible) != 0 &&
                     tview_mouse_in_view(self, event->mouse.where));
}

void tview_draw_cursor(TView *self)
{
    if ((self->state & sfFocused) != 0)
        tview_reset_cursor(self);
}

void tview_draw_hide(TView *self, TView *lastView)
{
    tview_draw_cursor(self);
    tview_draw_under_view(self, (Boolean)(self->state & sfShadow), lastView);
}

void tview_draw_show(TView *self, TView *lastView)
{
    tview_draw_view(self);
    if ((self->state & sfShadow) != 0)
        tview_draw_under_view(self, True, lastView);
}

void tview_draw_under_rect(TView *self, TRect *r, TView *lastView)
{
    if (self->owner == NULL) return;
    TGroup *grp = (TGroup *)self->owner;
    /* Intersect owner's clip with r */
    if (r->a.x < grp->clip.a.x) grp->clip.a.x = grp->clip.a.x;
    else grp->clip.a.x = r->a.x;
    if (r->a.y < grp->clip.a.y) grp->clip.a.y = grp->clip.a.y;
    else grp->clip.a.y = r->a.y;
    if (r->b.x > grp->clip.b.x) grp->clip.b.x = grp->clip.b.x;
    else grp->clip.b.x = r->b.x;
    if (r->b.y > grp->clip.b.y) grp->clip.b.y = grp->clip.b.y;
    else grp->clip.b.y = r->b.y;

    tgroup_draw_subviews(grp, tview_next_view(self), lastView);
    grp->clip = tview_get_extent(&grp->view);
}

void tview_draw_under_view(TView *self, Boolean doShadow, TView *lastView)
{
    TRect r = tview_get_bounds(self);
    if (doShadow != False) {
        r.b.x += tv_shadow_size.x;
        r.b.y += tv_shadow_size.y;
    }
    tview_draw_under_rect(self, &r, lastView);
}

void tview_draw_view(TView *self)
{
    if (tview_exposed(self)) {
        const TViewVTable *vt = (const TViewVTable *)self->base.vtable;
        if (vt && vt->draw)
            vt->draw(self);
        tview_draw_cursor(self);
    }
}

/* tview_draw_default is the default draw() vtable entry, defined in views.c */

void tview_end_modal(TView *self, ushort command)
{
    TView *topV = tview_top_view(self);
    if (topV != NULL && topV != self) {
        /* Call endModal on the top view (which should be a TGroup) */
        TGroup *grp = (TGroup *)topV;
        tgroup_end_modal(grp, command);
    }
}

/* tview_exposed is defined in tvexposd.c */

Boolean tview_focus(TView *self)
{
    Boolean result = True;

    if ((self->state & (sfSelected | sfModal)) == 0) {
        if (self->owner != NULL) {
            TGroup *grp = (TGroup *)self->owner;
            result = tview_focus(&grp->view);
            if (result) {
                if (grp->current == NULL ||
                    (!(grp->current->options & ofValidate) ||
                     ((const TViewVTable *)grp->current->base.vtable)->valid(grp->current, cmReleasedFocus)))
                {
                    tview_select(self);
                } else {
                    return False;
                }
            }
        }
    }
    return result;
}

TRect tview_get_bounds(const TView *self)
{
    TRect r;
    r.a = self->origin;
    r.b.x = self->origin.x + self->size.x;
    r.b.y = self->origin.y + self->size.y;
    return r;
}

TRect tview_get_extent(const TView *self)
{
    return tv_rect(0, 0, self->size.x, self->size.y);
}

void tview_set_bounds(TView *self, TRect bounds)
{
    self->origin = bounds.a;
    self->size.x = bounds.b.x - bounds.a.x;
    self->size.y = bounds.b.y - bounds.a.y;
}

void tview_grow_to(TView *self, short x, short y)
{
    TRect r = tv_rect(self->origin.x, self->origin.y,
                       self->origin.x + x, self->origin.y + y);
    tview_locate(self, &r);
}

void tview_hide(TView *self)
{
    if ((self->state & sfVisible) != 0) {
        const TViewVTable *vt = (const TViewVTable *)self->base.vtable;
        if (vt && vt->setState)
            vt->setState(self, sfVisible, False);
    }
}

void tview_show(TView *self)
{
    if ((self->state & sfVisible) == 0) {
        const TViewVTable *vt = (const TViewVTable *)self->base.vtable;
        if (vt && vt->setState)
            vt->setState(self, sfVisible, True);
    }
}

void tview_hide_cursor(TView *self)
{
    const TViewVTable *vt = (const TViewVTable *)self->base.vtable;
    if (vt && vt->setState)
        vt->setState(self, sfCursorVis, False);
}

void tview_show_cursor(TView *self)
{
    const TViewVTable *vt = (const TViewVTable *)self->base.vtable;
    if (vt && vt->setState)
        vt->setState(self, sfCursorVis, True);
}

void tview_block_cursor(TView *self)
{
    const TViewVTable *vt = (const TViewVTable *)self->base.vtable;
    if (vt && vt->setState)
        vt->setState(self, sfCursorIns, True);
}

void tview_normal_cursor(TView *self)
{
    const TViewVTable *vt = (const TViewVTable *)self->base.vtable;
    if (vt && vt->setState)
        vt->setState(self, sfCursorIns, False);
}

void tview_locate(TView *self, TRect *bounds)
{
    TPoint minP, maxP;
    tview_size_limits(self, &minP, &maxP);
    bounds->b.x = bounds->a.x + range_val(bounds->b.x - bounds->a.x, minP.x, maxP.x);
    bounds->b.y = bounds->a.y + range_val(bounds->b.y - bounds->a.y, minP.y, maxP.y);

    TRect r = tview_get_bounds(self);
    if (bounds->a.x != r.a.x || bounds->a.y != r.a.y ||
        bounds->b.x != r.b.x || bounds->b.y != r.b.y)
    {
        const TViewVTable *vt = (const TViewVTable *)self->base.vtable;
        if (vt && vt->changeBounds)
            vt->changeBounds(self, *bounds);

        if (self->owner != NULL && (self->state & sfVisible) != 0) {
            if ((self->state & sfShadow) != 0) {
                /* Union of old and new bounds + shadow */
                if (bounds->a.x < r.a.x) r.a.x = bounds->a.x;
                if (bounds->a.y < r.a.y) r.a.y = bounds->a.y;
                if (bounds->b.x > r.b.x) r.b.x = bounds->b.x;
                if (bounds->b.y > r.b.y) r.b.y = bounds->b.y;
                r.b.x += tv_shadow_size.x;
                r.b.y += tv_shadow_size.y;
            }
            tview_draw_under_rect(self, &r, NULL);
        }
    }
}

TPoint tview_make_global(TView *self, TPoint source)
{
    TPoint temp;
    temp.x = source.x + self->origin.x;
    temp.y = source.y + self->origin.y;
    TView *cur = self;
    while (cur->owner != NULL) {
        cur = cur->owner;
        temp.x += cur->origin.x;
        temp.y += cur->origin.y;
    }
    return temp;
}

TPoint tview_make_local(TView *self, TPoint source)
{
    TPoint temp;
    temp.x = source.x - self->origin.x;
    temp.y = source.y - self->origin.y;
    TView *cur = self;
    while (cur->owner != NULL) {
        cur = cur->owner;
        temp.x -= cur->origin.x;
        temp.y -= cur->origin.y;
    }
    return temp;
}

void tview_make_first(TView *self)
{
    if (self->owner != NULL) {
        TGroup *grp = (TGroup *)self->owner;
        TView *first = tgroup_first(grp);
        tview_put_in_front_of(self, first);
    }
}

Boolean tview_mouse_in_view(TView *self, TPoint mouse)
{
    TPoint local = tview_make_local(self, mouse);
    TRect ext = tview_get_extent(self);
    return (Boolean)(local.x >= ext.a.x && local.x < ext.b.x &&
                     local.y >= ext.a.y && local.y < ext.b.y);
}

void tview_move_to(TView *self, short x, short y)
{
    TRect r = tv_rect(x, y, x + self->size.x, y + self->size.y);
    tview_locate(self, &r);
}

TView *tview_next_view(TView *self)
{
    if (self->owner == NULL) return NULL;
    TGroup *grp = (TGroup *)self->owner;
    if (self == grp->last)
        return NULL;
    return self->next;
}

TView *tview_prev(TView *self)
{
    TView *res = self;
    while (res->next != self)
        res = res->next;
    return res;
}

TView *tview_prev_view(TView *self)
{
    if (self->owner == NULL) return NULL;
    TGroup *grp = (TGroup *)self->owner;
    if (self == tgroup_first(grp))
        return NULL;
    return tview_prev(self);
}

void tview_put_in_front_of(TView *self, TView *target)
{
    if (self->owner == NULL || target == self || target == tview_next_view(self))
        return;
    if (target != NULL && target->owner != self->owner)
        return;

    TGroup *grp = (TGroup *)self->owner;
    if ((self->state & sfVisible) == 0) {
        tgroup_remove_view(grp, self);
        tgroup_insert_view(grp, self, target);
    } else {
        TView *lv = tview_next_view(self);
        TView *p = target;
        while (p != NULL && p != self)
            p = tview_next_view(p);
        if (p == NULL)
            lv = target;

        self->state &= ~sfVisible;
        if (lv == target)
            tview_draw_hide(self, lv);
        tgroup_remove_view(grp, self);
        tgroup_insert_view(grp, self, target);
        self->state |= sfVisible;
        if (lv != target)
            tview_draw_show(self, lv);
        if ((self->options & ofSelectable) != 0)
            tgroup_reset_current(grp);
    }
}

/* tview_reset_cursor is defined in tvcursor.c */

void tview_select(TView *self)
{
    if ((self->options & ofSelectable) != 0 && self->owner != NULL) {
        TGroup *grp = (TGroup *)self->owner;
        if ((self->options & ofTopSelect) != 0)
            tview_make_first(self);
        else
            tgroup_set_current(grp, self, normalSelect);
    }
}

void tview_set_cursor(TView *self, int x, int y)
{
    self->cursor.x = x;
    self->cursor.y = y;
    tview_draw_cursor(self);
}

void tview_size_limits(TView *self, TPoint *minP, TPoint *maxP)
{
    minP->x = 0;
    minP->y = 0;
    if (!(self->growMode & gfFixed) && self->owner != NULL) {
        TGroup *grp = (TGroup *)self->owner;
        *maxP = grp->view.size;
    } else {
        maxP->x = INT_MAX;
        maxP->y = INT_MAX;
    }
}

TView *tview_top_view(TView *self)
{
    if (tv_the_top_view != NULL)
        return tv_the_top_view;
    TView *p = self;
    while (p != NULL && !(p->state & sfModal))
        p = p->owner;
    return p;
}

/* tview_write_buf, tview_write_line, tview_write_char, tview_write_str,
 * tview_write_view are all defined in tvwrite.c */

/* setState - full implementation */
void tview_set_state(TView *self, ushort aState, Boolean enable)
{
    if (enable == True)
        self->state |= aState;
    else
        self->state &= ~aState;

    if (self->owner == NULL)
        return;

    switch (aState) {
    case sfVisible:
        if ((((TGroup *)self->owner)->view.state & sfExposed) != 0) {
            const TViewVTable *vt = (const TViewVTable *)self->base.vtable;
            if (vt && vt->setState)
                vt->setState(self, sfExposed, enable);
        }
        if (enable == True)
            tview_draw_show(self, NULL);
        else
            tview_draw_hide(self, NULL);
        if ((self->options & ofSelectable) != 0)
            tgroup_reset_current((TGroup *)self->owner);
        break;
    case sfCursorVis:
    case sfCursorIns:
        tview_draw_cursor(self);
        break;
    case sfShadow:
        tview_draw_under_view(self, True, NULL);
        break;
    case sfFocused:
        tview_reset_cursor(self);
        tgroup_message(self->owner,
                       evBroadcast,
                       (enable == True) ? cmReceivedFocus : cmReleasedFocus,
                       self);
        break;
    }
}

/* ---- Mouse/Key event helpers ---- */

Boolean tview_mouse_event(TView *self, TEvent *event, ushort mask)
{
    /* Read events until we get one matching mask or evMouseUp.
     * C++ TView::mouseEvent */
    const TViewVTable *vt = (const TViewVTable *)self->base.vtable;
    do {
        if (vt && vt->getEvent)
            vt->getEvent(self, event);
        TV_LOG("mouseEvent: got what=0x%04X (mask=0x%04X)\n", event->what, mask);
    } while (!(event->what & (mask | evMouseUp)));
    TV_LOG("mouseEvent: exit what=0x%04X returning %s\n",
           event->what, (event->what != evMouseUp) ? "True(more)" : "False(done)");
    return (Boolean)(event->what != evMouseUp);
}

void tview_key_event(TView *self, TEvent *event)
{
    const TViewVTable *vt = (const TViewVTable *)self->base.vtable;
    do {
        if (vt && vt->getEvent)
            vt->getEvent(self, event);
    } while (event->what != evKeyDown);
}

/* ---- moveGrow / dragView ---- */

static int min_i(int a, int b) { return a < b ? a : b; }
static int max_i(int a, int b) { return a > b ? a : b; }

void tview_move_grow(TView *self, TPoint p, TPoint s,
                     TRect *limits, TPoint minSize, TPoint maxSize,
                     uchar mode)
{
    TRect r;
    s.x = min_i(max_i(s.x, minSize.x), maxSize.x);
    s.y = min_i(max_i(s.y, minSize.y), maxSize.y);
    p.x = min_i(max_i(p.x, limits->a.x - s.x + 1), limits->b.x - 1);
    p.y = min_i(max_i(p.y, limits->a.y - s.y + 1), limits->b.y - 1);

    if ((mode & dmLimitLoX) != 0)
        p.x = max_i(p.x, limits->a.x);
    if ((mode & dmLimitLoY) != 0)
        p.y = max_i(p.y, limits->a.y);
    if ((mode & dmLimitHiX) != 0)
        p.x = min_i(p.x, limits->b.x - s.x);
    if ((mode & dmLimitHiY) != 0)
        p.y = min_i(p.y, limits->b.y - s.y);

    r = tv_rect(p.x, p.y, p.x + s.x, p.y + s.y);
    tview_locate(self, &r);
}

static void view_change(uchar mode, TPoint delta, TPoint *p, TPoint *s, ushort ctrlState)
{
    if ((mode & dmDragMove) != 0 && (ctrlState & kbShift) == 0) {
        p->x += delta.x;
        p->y += delta.y;
    } else if ((mode & dmDragGrow) != 0 && (ctrlState & kbShift) != 0) {
        s->x += delta.x;
        s->y += delta.y;
    }
}

void tview_drag_view(TView *self, TEvent *event, uchar mode,
                     TRect *limits, TPoint minSize, TPoint maxSize)
{
    TRect saveBounds;
    TPoint p, s;
    const TViewVTable *vt = (const TViewVTable *)self->base.vtable;

    if (vt && vt->setState)
        vt->setState(self, sfDragging, True);

    if (event->what == evMouseDown) {
        if ((mode & dmDragMove) != 0) {
            p.x = self->origin.x - event->mouse.where.x;
            p.y = self->origin.y - event->mouse.where.y;
            do {
                event->mouse.where.x += p.x;
                event->mouse.where.y += p.y;
                tview_move_grow(self,
                                event->mouse.where,
                                self->size,
                                limits, minSize, maxSize, mode);
            } while (tview_mouse_event(self, event, evMouseMove));
        } else if ((mode & dmDragGrow) != 0) {
            p.x = self->size.x - event->mouse.where.x;
            p.y = self->size.y - event->mouse.where.y;
            do {
                event->mouse.where.x += p.x;
                event->mouse.where.y += p.y;
                tview_move_grow(self,
                                self->origin,
                                event->mouse.where,
                                limits, minSize, maxSize, mode);
            } while (tview_mouse_event(self, event, evMouseMove));
        } else {
            /* dmDragGrowLeft */
            TRect bounds = tview_get_bounds(self);
            s = self->origin;
            s.y += self->size.y;
            p.x = s.x - event->mouse.where.x;
            p.y = s.y - event->mouse.where.y;
            do {
                event->mouse.where.x += p.x;
                event->mouse.where.y += p.y;
                bounds.a.x = min_i(max_i(event->mouse.where.x,
                                          bounds.b.x - maxSize.x),
                                   bounds.b.x - minSize.x);
                bounds.b.y = event->mouse.where.y;
                TPoint bSize;
                bSize.x = bounds.b.x - bounds.a.x;
                bSize.y = bounds.b.y - bounds.a.y;
                tview_move_grow(self, bounds.a, bSize,
                                limits, minSize, maxSize, mode);
            } while (tview_mouse_event(self, event, evMouseMove));
        }
    } else {
        /* Keyboard-driven drag */
        static const TPoint goLeft      = {-1,  0};
        static const TPoint goRight     = { 1,  0};
        static const TPoint goUp        = { 0, -1};
        static const TPoint goDown      = { 0,  1};
        static const TPoint goCtrlLeft  = {-8,  0};
        static const TPoint goCtrlRight = { 8,  0};
        static const TPoint goCtrlUp    = { 0, -4};
        static const TPoint goCtrlDown  = { 0,  4};

        saveBounds = tview_get_bounds(self);
        do {
            p = self->origin;
            s = self->size;
            tview_key_event(self, event);
            switch (event->keyDown.keyCode & 0xFF00) {
            case kbLeft:
                view_change(mode, goLeft, &p, &s, event->keyDown.controlKeyState);
                break;
            case kbRight:
                view_change(mode, goRight, &p, &s, event->keyDown.controlKeyState);
                break;
            case kbUp:
                view_change(mode, goUp, &p, &s, event->keyDown.controlKeyState);
                break;
            case kbDown:
                view_change(mode, goDown, &p, &s, event->keyDown.controlKeyState);
                break;
            case kbCtrlLeft:
                view_change(mode, goCtrlLeft, &p, &s, event->keyDown.controlKeyState);
                break;
            case kbCtrlRight:
                view_change(mode, goCtrlRight, &p, &s, event->keyDown.controlKeyState);
                break;
            case kbCtrlUp:
                view_change(mode, goCtrlUp, &p, &s, event->keyDown.controlKeyState);
                break;
            case kbCtrlDown:
                view_change(mode, goCtrlDown, &p, &s, event->keyDown.controlKeyState);
                break;
            case kbHome:
                p.x = limits->a.x;
                break;
            case kbEnd:
                p.x = limits->b.x - s.x;
                break;
            case kbPgUp:
                p.y = limits->a.y;
                break;
            case kbPgDn:
                p.y = limits->b.y - s.y;
                break;
            }
            tview_move_grow(self, p, s, limits, minSize, maxSize, mode);
        } while (event->keyDown.keyCode != kbEsc &&
                 event->keyDown.keyCode != kbEnter);
        if (event->keyDown.keyCode == kbEsc)
            tview_locate(self, &saveBounds);
    }

    if (vt && vt->setState)
        vt->setState(self, sfDragging, False);
}

/* Command set access */
Boolean tview_command_enabled(ushort command)
{
    ensure_commands_initialized();
    return (Boolean)(command > 255 || tcmdset_has(&tv_cur_command_set, command));
}

void tview_enable_command(ushort command)
{
    ensure_commands_initialized();
    tv_command_set_changed = (Boolean)(tv_command_set_changed ||
                                       !tcmdset_has(&tv_cur_command_set, command));
    tcmdset_enable_cmd(&tv_cur_command_set, command);
}

void tview_disable_command(ushort command)
{
    ensure_commands_initialized();
    tv_command_set_changed = (Boolean)(tv_command_set_changed ||
                                       tcmdset_has(&tv_cur_command_set, command));
    tcmdset_disable_cmd(&tv_cur_command_set, command);
}
