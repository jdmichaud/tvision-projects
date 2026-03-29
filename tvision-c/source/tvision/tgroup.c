/*------------------------------------------------------------*/
/* filename -       tgroup.c                                  */
/*                                                            */
/* function(s)                                                */
/*                  Full TGroup member functions               */
/*------------------------------------------------------------*/

#include <tvision/tv.h>
#include <stdlib.h>
#include <string.h>
#include <limits.h>

extern TView *tv_the_top_view;

/* ---- TGroup iteration ---- */
/* tgroup_at, tgroup_first_that, tgroup_for_each, tgroup_index_of
 * are defined in grp.c */

TView *tgroup_first(TGroup *self)
{
    if (self->last == NULL)
        return NULL;
    return self->last->next;
}

TView *tgroup_first_match(TGroup *self, ushort aState, ushort aOptions)
{
    if (self->last == NULL) return NULL;
    TView *temp = self->last;
    while (1) {
        if ((temp->state & aState) == aState &&
            (temp->options & aOptions) == aOptions)
            return temp;
        temp = temp->next;
        if (temp == self->last)
            return NULL;
    }
}

/* ---- Insert ---- */

void tgroup_insert_view(TGroup *self, TView *p, TView *target)
{
    p->owner = (TView *)self;
    if (target != NULL) {
        TView *prev = tview_prev(target);
        p->next = prev->next;
        prev->next = p;
    } else {
        if (self->last == NULL) {
            p->next = p;
        } else {
            p->next = self->last->next;
            self->last->next = p;
        }
        self->last = p;
    }
}

/* tgroup_remove_view is defined in tgrmv.c */

void tgroup_insert_before(TGroup *self, TView *p, TView *target)
{
    if (p == NULL || p->owner != NULL) return;
    if (target != NULL && target->owner != (TView *)self) return;

    if ((p->options & ofCenterX) != 0)
        p->origin.x = (self->view.size.x - p->size.x) / 2;
    if ((p->options & ofCenterY) != 0)
        p->origin.y = (self->view.size.y - p->size.y) / 2;

    ushort saveState = p->state;
    tview_hide(p);
    tgroup_insert_view(self, p, target);
    if ((saveState & sfVisible) != 0)
        tview_show(p);
    if ((saveState & sfActive) != 0) {
        const TViewVTable *vt = (const TViewVTable *)p->base.vtable;
        if (vt && vt->setState)
            vt->setState(p, sfActive, True);
    }
}

void tgroup_insert(TGroup *self, TView *view)
{
    tgroup_insert_before(self, view, tgroup_first(self));
}

void tgroup_remove(TGroup *self, TView *p)
{
    if (p == NULL) return;
    ushort saveState = p->state;
    tview_hide(p);
    tgroup_remove_view(self, p);
    p->owner = NULL;
    p->next = NULL;
    if ((saveState & sfVisible) != 0)
        tview_show(p);
}

/* ---- Selection ---- */

void tgroup_select_next(TGroup *self, Boolean forwards)
{
    if (self->current != NULL) {
        TView *p = tgroup_find_next(self, forwards);
        if (p) tview_select(p);
    }
}

TView *tgroup_find_next(TGroup *self, Boolean forwards)
{
    TView *result = NULL;
    if (self->current != NULL) {
        TView *p = self->current;
        do {
            if (forwards)
                p = p->next;
            else
                p = tview_prev(p);
        } while (!(((p->state & (sfVisible | sfDisabled)) == sfVisible &&
                    (p->options & ofSelectable)) || p == self->current));
        if (p != self->current)
            result = p;
    }
    return result;
}

Boolean tgroup_focus_next(TGroup *self, Boolean forwards)
{
    TView *p = tgroup_find_next(self, forwards);
    if (p)
        return tview_focus(p);
    return True;
}

void tgroup_select_view(TGroup *self, TView *p, Boolean enable)
{
    (void)self;
    if (p != NULL) {
        const TViewVTable *vt = (const TViewVTable *)p->base.vtable;
        if (vt && vt->setState)
            vt->setState(p, sfSelected, enable);
    }
}

void tgroup_focus_view(TGroup *self, TView *p, Boolean enable)
{
    if ((self->view.state & sfFocused) != 0 && p != NULL) {
        const TViewVTable *vt = (const TViewVTable *)p->base.vtable;
        if (vt && vt->setState)
            vt->setState(p, sfFocused, enable);
    }
}

void tgroup_set_current(TGroup *self, TView *p, int mode)
{
    if (self->current != p) {
        tgroup_lock(self);
        tgroup_focus_view(self, self->current, False);
        if (mode != enterSelect)
            if (self->current != NULL) {
                const TViewVTable *vt = (const TViewVTable *)self->current->base.vtable;
                if (vt && vt->setState)
                    vt->setState(self->current, sfSelected, False);
            }
        if (mode != leaveSelect)
            if (p != NULL) {
                const TViewVTable *pvt = (const TViewVTable *)p->base.vtable;
                if (pvt && pvt->setState)
                    pvt->setState(p, sfSelected, True);
            }
        if ((self->view.state & sfFocused) != 0 && p != NULL) {
            const TViewVTable *pvt = (const TViewVTable *)p->base.vtable;
            if (pvt && pvt->setState)
                pvt->setState(p, sfFocused, True);
        }
        self->current = p;
        tgroup_unlock(self);
    }
}

void tgroup_reset_current(TGroup *self)
{
    tgroup_set_current(self, tgroup_first_match(self, sfVisible, ofSelectable),
                       normalSelect);
}

void tgroup_reset_cursor(TGroup *self)
{
    if (self->current != NULL)
        tview_reset_cursor(self->current);
}

/* ---- Draw ---- */

void tgroup_draw_subviews(TGroup *self, TView *p, TView *bottom)
{
    (void)self;
    while (p != bottom && p != NULL) {
        tview_draw_view(p);
        p = tview_next_view(p);
    }
}

void tgroup_redraw(TGroup *self)
{
    tgroup_draw_subviews(self, tgroup_first(self), NULL);
}

void tgroup_draw(TGroup *self)
{
    if (self->buffer == NULL) {
        tgroup_get_buffer(self);
        if (self->buffer != NULL) {
            self->lockFlag++;
            tgroup_redraw(self);
            self->lockFlag--;
        }
    }
    if (self->buffer != NULL) {
        tview_write_buf(&self->view, 0, 0, self->view.size.x,
                        self->view.size.y, self->buffer);
    }
}

/* ---- Lock/Unlock ---- */

void tgroup_lock(TGroup *self)
{
    if (self->buffer != NULL || self->lockFlag != 0)
        self->lockFlag++;
}

void tgroup_unlock(TGroup *self)
{
    if (self->lockFlag != 0 && --self->lockFlag == 0)
        tview_draw_view(&self->view);
}

/* ---- Modal ---- */

void tgroup_end_modal(TGroup *self, ushort command)
{
    if ((self->view.state & sfModal) != 0)
        self->endState = command;
    else
        tview_end_modal(&self->view, command);
}

ushort tgroup_execute(TGroup *self)
{
    do {
        self->endState = 0;
        do {
            TEvent e;
            const TViewVTable *vt = (const TViewVTable *)self->view.base.vtable;
            memset(&e, 0, sizeof(e));
            /* Use virtual dispatch for getEvent and handleEvent */
            if (vt && vt->getEvent)
                vt->getEvent(&self->view, &e);
            else
                tgroup_get_event(self, &e);
            if (vt && vt->handleEvent)
                vt->handleEvent(&self->view, &e);
            else
                tgroup_handle_event(self, &e);
            if (e.what != evNothing) {
                /* eventError - propagate to owner */
            }
        } while (self->endState == 0);
    } while (!tgroup_valid(self, self->endState));
    return self->endState;
}

ushort tgroup_exec_view(TGroup *self, TView *p)
{
    if (p == NULL)
        return cmCancel;

    ushort saveOptions = p->options;
    TView *saveTopView = tv_the_top_view;
    TView *saveCurrent = self->current;

    tv_the_top_view = p;
    p->options &= ~ofSelectable;
    const TViewVTable *pvt = (const TViewVTable *)p->base.vtable;
    if (pvt && pvt->setState)
        pvt->setState(p, sfModal, True);
    tgroup_set_current(self, p, enterSelect);

    Boolean wasInserted = (p->owner != NULL) ? True : False;
    if (!wasInserted)
        tgroup_insert(self, p);

    /* Execute using generic loop */
    ushort retval = tgroup_execute((TGroup *)p);

    if (!wasInserted)
        tgroup_remove(self, p);

    tgroup_set_current(self, saveCurrent, leaveSelect);
    if (pvt && pvt->setState)
        pvt->setState(p, sfModal, False);
    p->options = saveOptions;
    tv_the_top_view = saveTopView;

    return retval;
}

/* ---- Change bounds ---- */

static void doCalcChange(TView *p, void *d)
{
    TRect r;
    tview_calc_bounds(p, &r, *(TPoint *)d);
    const TViewVTable *vt = (const TViewVTable *)p->base.vtable;
    if (vt && vt->changeBounds)
        vt->changeBounds(p, r);
}

void tgroup_change_bounds(TGroup *self, TRect bounds)
{
    TPoint d;
    d.x = (bounds.b.x - bounds.a.x) - self->view.size.x;
    d.y = (bounds.b.y - bounds.a.y) - self->view.size.y;

    if (d.x == 0 && d.y == 0) {
        tview_set_bounds(&self->view, bounds);
        tview_draw_view(&self->view);
    } else {
        tview_set_bounds(&self->view, bounds);
        self->clip = tview_get_extent(&self->view);
        tgroup_get_buffer(self);
        tgroup_lock(self);
        tgroup_for_each(self, doCalcChange, &d);
        tgroup_unlock(self);
    }
}

/* ---- Validation ---- */

static Boolean isInvalid(TView *p, void *command)
{
    const TViewVTable *vt = (const TViewVTable *)p->base.vtable;
    if (vt && vt->valid)
        return (Boolean)(!vt->valid(p, *(ushort *)command));
    return False;
}

Boolean tgroup_valid(TGroup *self, ushort command)
{
    if (command == cmReleasedFocus) {
        if (self->current != NULL && (self->current->options & ofValidate))
        {
            const TViewVTable *vt = (const TViewVTable *)self->current->base.vtable;
            if (vt && vt->valid)
                return vt->valid(self->current, command);
        }
        return True;
    }
    return (Boolean)(tgroup_first_that(self, isInvalid, &command) == NULL);
}

ushort tgroup_get_help_ctx(TGroup *self)
{
    ushort h = hcNoContext;
    if (self->current != NULL) {
        const TViewVTable *vt = (const TViewVTable *)self->current->base.vtable;
        if (vt && vt->getHelpCtx)
            h = vt->getHelpCtx(self->current);
    }
    if (h == hcNoContext)
        h = self->view.helpCtx;
    return h;
}

/* ---- State ---- */

static void doExpose(TView *p, void *enable)
{
    if ((p->state & sfVisible) != 0) {
        const TViewVTable *vt = (const TViewVTable *)p->base.vtable;
        if (vt && vt->setState)
            vt->setState(p, sfExposed, *(Boolean *)enable);
    }
}

typedef struct {
    ushort st;
    Boolean en;
} SetBlock;

static void doSetState(TView *p, void *b)
{
    SetBlock *sb = (SetBlock *)b;
    const TViewVTable *vt = (const TViewVTable *)p->base.vtable;
    if (vt && vt->setState)
        vt->setState(p, sb->st, sb->en);
}

void tgroup_set_state(TGroup *self, ushort aState, Boolean enable)
{
    SetBlock sb;
    sb.st = aState;
    sb.en = enable;

    tview_set_state(&self->view, aState, enable);

    if ((aState & (sfActive | sfDragging)) != 0) {
        tgroup_lock(self);
        tgroup_for_each(self, doSetState, &sb);
        tgroup_unlock(self);
    }

    if ((aState & sfFocused) != 0) {
        if (self->current != NULL) {
            const TViewVTable *vt = (const TViewVTable *)self->current->base.vtable;
            if (vt && vt->setState)
                vt->setState(self->current, sfFocused, enable);
        }
    }

    if ((aState & sfExposed) != 0) {
        tgroup_for_each(self, doExpose, &enable);
        if (enable == False)
            tgroup_release_buffer(self);
    }
}

/* ---- Handle event ---- */

typedef struct {
    TEvent *event;
    TGroup *grp;
} HandleStruct;

static void doHandleEvent(TView *p, void *s)
{
    HandleStruct *hs = (HandleStruct *)s;
    if (p == NULL) return;
    if ((p->state & sfDisabled) != 0 &&
        (hs->event->what & (positionalEvents | focusedEvents)) != 0)
        return;

    switch (hs->grp->phase) {
    case phFocused:
        break;
    case phPreProcess:
        if ((p->options & ofPreProcess) == 0) return;
        break;
    case phPostProcess:
        if ((p->options & ofPostProcess) == 0) return;
        break;
    }

    if ((hs->event->what & p->eventMask) != 0) {
        const TViewVTable *vt = (const TViewVTable *)p->base.vtable;
        if (vt && vt->handleEvent)
            vt->handleEvent(p, hs->event);
    }
}

static Boolean hasMouse(TView *p, void *s)
{
    return tview_contains_mouse(p, (TEvent *)s);
}

void tgroup_handle_event(TGroup *self, TEvent *event)
{
    tview_handle_event(&self->view, event);

    HandleStruct hs;
    hs.event = event;
    hs.grp = self;

    if ((event->what & focusedEvents) != 0) {
        self->phase = phPreProcess;
        tgroup_for_each(self, doHandleEvent, &hs);

        self->phase = phFocused;
        doHandleEvent(self->current, &hs);

        self->phase = phPostProcess;
        tgroup_for_each(self, doHandleEvent, &hs);
    } else if (event->what != evNothing) {
        self->phase = phFocused;
        if ((event->what & positionalEvents) != 0) {
            TView *target = tgroup_first_that(self, hasMouse, event);
            doHandleEvent(target, &hs);
        } else {
            tgroup_for_each(self, doHandleEvent, &hs);
        }
    }
}

/* ---- Get/Put event ---- */

void tgroup_get_event(TGroup *self, TEvent *event)
{
    if (self->hasPendingEvent) {
        *event = self->pendingEvent;
        self->hasPendingEvent = False;
        memset(&self->pendingEvent, 0, sizeof(self->pendingEvent));
    } else {
        if (self->view.owner != NULL) {
            TGroup *ownerGrp = (TGroup *)self->view.owner;
            const TGroupVTable *ovt = (const TGroupVTable *)ownerGrp->view.base.vtable;
            if (ovt && ovt->base.getEvent)
                ovt->base.getEvent((TView *)ownerGrp, event);
        } else {
            event->what = evNothing;
        }
    }
}

void tgroup_put_event(TGroup *self, TEvent *event)
{
    self->pendingEvent = *event;
    self->hasPendingEvent = True;
}

/* ---- Buffer management ---- */

void tgroup_get_buffer(TGroup *self)
{
    if ((self->view.state & sfExposed) != 0 &&
        (self->view.options & ofBuffered) != 0)
    {
        size_t needed = (size_t)self->view.size.x * self->view.size.y * sizeof(TScreenCell);
        if (needed > 0) {
            /* Reallocate if buffer is NULL or if size changed.
             * Matches C++ TVMemMgr::reallocateDiscardable which
             * reallocates when the requested size differs. */
            TScreenCell *newBuf = (TScreenCell *)realloc(self->buffer, needed);
            if (newBuf != NULL) {
                memset(newBuf, 0, needed);
                self->buffer = newBuf;
            }
        }
    }
}

void tgroup_release_buffer(TGroup *self)
{
    if ((self->view.options & ofBuffered) != 0 && self->buffer != NULL) {
        free(self->buffer);
        self->buffer = NULL;
    }
}

/* ---- Init/Destroy ---- */

void tgroup_init(TGroup *self, TRect bounds)
{
    tview_init(&self->view, bounds);
    tgroup_set_vtable(self);
    self->current = NULL;
    self->last = NULL;
    self->buffer = NULL;
    self->lockFlag = 0;
    self->phase = phFocused;
    self->endState = 0;
    self->hasPendingEvent = False;
    memset(&self->pendingEvent, 0, sizeof(self->pendingEvent));
    self->view.options |= ofSelectable | ofBuffered;
    self->clip = tview_get_extent(&self->view);
    self->view.eventMask = 0xFFFF;
}

void tgroup_destroy(TGroup *self)
{
    /* Remove and destroy all subviews one at a time.
     * We always take the first view (last->next) and remove it from
     * the circular list before destroying and freeing it. */
    while (self->last != NULL) {
        TView *p = self->last->next;  /* first view in circular list */
        tgroup_remove(self, p);
        if (p->base.vtable && p->base.vtable->destroy)
            p->base.vtable->destroy((TObject *)p);
        free(p);
    }
    tgroup_release_buffer(self);
    self->current = NULL;
}
