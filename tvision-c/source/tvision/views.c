/*------------------------------------------------------------*/
/* filename -       views.c                                   */
/*                                                            */
/* function(s)                                                */
/*   VTable definitions for TObject, TView, TGroup, TWindow   */
/*   This file defines the vtables that glue the C99 structs  */
/*   together with virtual dispatch. Implementations of the   */
/*   actual functions are in tview.c, tgroup.c, twindow2.c.   */
/*------------------------------------------------------------*/

#include <tvision/tv.h>
#include <stdlib.h>
#include <string.h>

/* ---- TObject ---- */

static const TObjectVTable tobject_vtable = {
    tobject_destroy
};

void tobject_init(TObject *self)
{
    self->vtable = &tobject_vtable;
}

void tobject_destroy(TObject *obj)
{
    (void)obj;
}

/* ---- TView vtable helpers ---- */

static void tview_draw_noop(TView *self)
{
    (void)self;
}

static void tview_get_event_default(TView *self, TEvent *event)
{
    if (self->owner != NULL) {
        TGroup *grp = (TGroup *)self->owner;
        const TGroupVTable *gvt = (const TGroupVTable *)grp->view.base.vtable;
        if (gvt->base.getEvent)
            gvt->base.getEvent((TView *)grp, event);
    }
}

static void tview_put_event_default(TView *self, TEvent *event)
{
    /* Chain through the owner's vtable putEvent, walking up to TProgram.
     * This matches C++ TView::putEvent which calls owner->putEvent(event),
     * and TGroup::putEvent which stores in pending. TProgram::putEvent
     * stores in tprogram_pending which is read by tprogram_get_event. */
    if (self->owner != NULL) {
        const TViewVTable *ovt = (const TViewVTable *)self->owner->base.vtable;
        if (ovt && ovt->putEvent)
            ovt->putEvent(self->owner, event);
        else
            tgroup_put_event((TGroup *)self->owner, event);
    }
}

static void *tview_get_message_default(TView *self, ushort what, ushort command, void *infoPtr)
{
    (void)self; (void)what; (void)command; (void)infoPtr;
    return NULL;
}

static ushort tview_get_help_ctx_default(TView *self)
{
    return self->helpCtx;
}

static Boolean tview_valid_default(TView *self, ushort command)
{
    (void)self; (void)command;
    return True;
}

static void tview_change_bounds_default(TView *self, TRect bounds)
{
    tview_set_bounds(self, bounds);
    tview_draw_view(self);
}

static void tview_size_limits_default(TView *self, TPoint *minP, TPoint *maxP)
{
    tview_size_limits(self, minP, maxP);
}

static const TViewVTable tview_vtable = {
    { (void (*)(TObject *))tview_destroy },
    tview_handle_event,
    tview_draw_noop,
    tview_set_state,
    tview_map_color,
    tview_change_bounds_default,
    tview_shut_down,
    tview_get_help_ctx_default,
    tview_valid_default,
    tview_get_event_default,
    tview_put_event_default,
    tview_get_message_default,
    tview_size_limits_default
};

/* ---- TFrame vtable ---- */

static void tframe_draw_impl(TView *self) { tframe_draw((TFrame *)self); }
static void tframe_handle_event_impl2(TView *self, TEvent *e) { tframe_handle_event((TFrame *)self, e); }
static void tframe_set_state_impl(TView *self, ushort s, Boolean e) { tframe_set_state((TFrame *)self, s, e); }

static const TViewVTable tframe_vtable = {
    { NULL },
    tframe_handle_event_impl2,
    tframe_draw_impl,
    tframe_set_state_impl,
    tview_map_color,
    tview_change_bounds_default,
    tview_shut_down,
    tview_get_help_ctx_default,
    tview_valid_default,
    tview_get_event_default,
    tview_put_event_default,
    tview_get_message_default,
    tview_size_limits_default
};

void tframe_set_vtable(TFrame *self)
{
    self->view.base.vtable = (const TObjectVTable *)&tframe_vtable;
}

/* ---- TStaticText vtable ---- */

static void tstatictext_draw_impl(TView *self) { tstatictext_draw((TStaticText *)self); }
static void tstatictext_destroy_impl(TObject *self) { tstatictext_destroy((TStaticText *)self); }

static const TViewVTable tstatictext_vtable = {
    { tstatictext_destroy_impl },
    tview_handle_event,
    tstatictext_draw_impl,
    tview_set_state,
    tview_map_color,
    tview_change_bounds_default,
    tview_shut_down,
    tview_get_help_ctx_default,
    tview_valid_default,
    tview_get_event_default,
    tview_put_event_default,
    tview_get_message_default,
    tview_size_limits_default
};

void tstatictext_set_vtable(TStaticText *self)
{
    self->view.base.vtable = (const TObjectVTable *)&tstatictext_vtable;
}

/* ---- TButton vtable ---- */

static void tbutton_draw_impl(TView *self) { tbutton_draw((TButton *)self); }
static void tbutton_handle_event_impl(TView *self, TEvent *e) { tbutton_handle_event((TButton *)self, e); }
static void tbutton_set_state_impl(TView *self, ushort s, Boolean e) { tbutton_set_state((TButton *)self, s, e); }
static void tbutton_destroy_impl(TObject *self) { tbutton_destroy((TButton *)self); }

static const TViewVTable tbutton_vtable = {
    { tbutton_destroy_impl },
    tbutton_handle_event_impl,
    tbutton_draw_impl,
    tbutton_set_state_impl,
    tview_map_color,
    tview_change_bounds_default,
    tview_shut_down,
    tview_get_help_ctx_default,
    tview_valid_default,
    tview_get_event_default,
    tview_put_event_default,
    tview_get_message_default,
    tview_size_limits_default
};

void tbutton_set_vtable(TButton *self)
{
    self->view.base.vtable = (const TObjectVTable *)&tbutton_vtable;
}

/* ---- TLabel vtable ---- */

static void tlabel_draw_impl(TView *self) { tlabel_draw((TLabel *)self); }
static void tlabel_handle_event_impl(TView *self, TEvent *e) { tlabel_handle_event((TLabel *)self, e); }
static void tlabel_destroy_impl(TObject *self) { tlabel_destroy((TLabel *)self); }

static const TViewVTable tlabel_vtable = {
    { tlabel_destroy_impl },
    tlabel_handle_event_impl,
    tlabel_draw_impl,
    tview_set_state,
    tview_map_color,
    tview_change_bounds_default,
    tview_shut_down,
    tview_get_help_ctx_default,
    tview_valid_default,
    tview_get_event_default,
    tview_put_event_default,
    tview_get_message_default,
    tview_size_limits_default
};

void tlabel_set_vtable(TLabel *self)
{
    self->staticText.view.base.vtable = (const TObjectVTable *)&tlabel_vtable;
}

/* ---- TCluster vtable ---- */

static void tcluster_draw_noop(TView *self) { (void)self; }
static void tcluster_handle_event_impl2(TView *self, TEvent *e) { tcluster_handle_event((TCluster *)self, e); }
static void tcluster_set_state_impl2(TView *self, ushort s, Boolean e) { tcluster_set_state((TCluster *)self, s, e); }
static void tcluster_destroy_impl(TObject *self) { tcluster_destroy((TCluster *)self); }

static const TViewVTable tcluster_vtable = {
    { tcluster_destroy_impl },
    tcluster_handle_event_impl2,
    tcluster_draw_noop,
    tcluster_set_state_impl2,
    tview_map_color,
    tview_change_bounds_default,
    tview_shut_down,
    tview_get_help_ctx_default,
    tview_valid_default,
    tview_get_event_default,
    tview_put_event_default,
    tview_get_message_default,
    tview_size_limits_default
};

void tcluster_set_vtable(TCluster *self)
{
    self->view.base.vtable = (const TObjectVTable *)&tcluster_vtable;
}

/* ---- TCheckBoxes vtable ---- */

static void tcheckboxes_draw_impl(TView *self) { tcheckboxes_draw((TCheckBoxes *)self); }
static void tcheckboxes_destroy_impl(TObject *self) { tcheckboxes_destroy((TCheckBoxes *)self); }

static const TViewVTable tcheckboxes_vtable = {
    { tcheckboxes_destroy_impl },
    tcluster_handle_event_impl2,
    tcheckboxes_draw_impl,
    tcluster_set_state_impl2,
    tview_map_color,
    tview_change_bounds_default,
    tview_shut_down,
    tview_get_help_ctx_default,
    tview_valid_default,
    tview_get_event_default,
    tview_put_event_default,
    tview_get_message_default,
    tview_size_limits_default
};

void tcheckboxes_set_vtable(TCheckBoxes *self)
{
    self->cluster.view.base.vtable = (const TObjectVTable *)&tcheckboxes_vtable;
}

/* ---- TRadioButtons vtable ---- */

static void tradiobuttons_draw_impl(TView *self) { tradiobuttons_draw((TRadioButtons *)self); }
static void tradiobuttons_destroy_impl(TObject *self) { tradiobuttons_destroy((TRadioButtons *)self); }

static const TViewVTable tradiobuttons_vtable = {
    { tradiobuttons_destroy_impl },
    tcluster_handle_event_impl2,
    tradiobuttons_draw_impl,
    tcluster_set_state_impl2,
    tview_map_color,
    tview_change_bounds_default,
    tview_shut_down,
    tview_get_help_ctx_default,
    tview_valid_default,
    tview_get_event_default,
    tview_put_event_default,
    tview_get_message_default,
    tview_size_limits_default
};

void tradiobuttons_set_vtable(TRadioButtons *self)
{
    self->cluster.view.base.vtable = (const TObjectVTable *)&tradiobuttons_vtable;
}

/* ---- TInputLine vtable ---- */

static void tinputline_draw_impl(TView *self) { tinputline_draw((TInputLine *)self); }
static void tinputline_handle_event_impl(TView *self, TEvent *e) { tinputline_handle_event((TInputLine *)self, e); }
static void tinputline_set_state_impl(TView *self, ushort s, Boolean e) { tinputline_set_state((TInputLine *)self, s, e); }
static void tinputline_destroy_impl(TObject *self) { tinputline_destroy((TInputLine *)self); }

static const TViewVTable tinputline_vtable = {
    { tinputline_destroy_impl },
    tinputline_handle_event_impl,
    tinputline_draw_impl,
    tinputline_set_state_impl,
    tview_map_color,
    tview_change_bounds_default,
    tview_shut_down,
    tview_get_help_ctx_default,
    tview_valid_default,
    tview_get_event_default,
    tview_put_event_default,
    tview_get_message_default,
    tview_size_limits_default
};

void tinputline_set_vtable(TInputLine *self)
{
    self->view.base.vtable = (const TObjectVTable *)&tinputline_vtable;
}

void tview_init(TView *self, TRect bounds)
{
    memset(self, 0, sizeof(*self));
    self->base.vtable = (const TObjectVTable *)&tview_vtable;
    self->origin = bounds.a;
    self->size.x = bounds.b.x - bounds.a.x;
    self->size.y = bounds.b.y - bounds.a.y;
    self->cursor.x = 0;
    self->cursor.y = 0;
    self->state = sfVisible;
    self->options = 0;
    self->growMode = 0;
    self->eventMask = evMouseDown | evKeyDown | evCommand;
    self->dragMode = 0;
    self->helpCtx = 0;
    self->next = NULL;
    self->owner = NULL;
}

void tview_destroy(TView *self)
{
    (void)self;
}

void tview_handle_event(TView *self, TEvent *event)
{
    if (event->what == evMouseDown) {
        if (!(self->state & (sfSelected | sfDisabled)) &&
            (self->options & ofSelectable)) {
            if (!tview_focus(self) || !(self->options & ofFirstClick)) {
                tview_clear_event(self, event);
            }
        }
    }
}

TColorAttr tview_map_color(TView *self, uchar index)
{
    /* Implement the C++ TView::mapColor palette chain:
     * 1. Look up 'index' in this view's own palette
     * 2. The result becomes the new index to pass to the owner
     * 3. Chain up to the owner's mapColor
     *
     * If the view has a palette (paletteLen > 0), the palette
     * maps view-local indices to the owner's palette indices.
     * If the palette is empty (paletteLen == 0), pass index through. */
    static const TColorAttr errorAttr = { 0xCFCF };
    uchar color;

    if (self->paletteLen > 0 && self->palette != NULL)
    {
        if (index > 0 && index <= self->paletteLen)
            color = self->palette[index - 1];
        else
            return errorAttr;
    }
    else
    {
        color = index;
    }

    if (color == 0)
        return errorAttr;

    if (self->owner != NULL)
    {
        const TViewVTable *ovt = (const TViewVTable *)self->owner->base.vtable;
        if (ovt && ovt->mapColor)
            return ovt->mapColor(self->owner, color);
    }
    return tv_colorattr(color);
}

void tview_shut_down(TView *self)
{
    tview_hide(self);
    if (self->owner != NULL)
        tgroup_remove((TGroup *)self->owner, self);
}

/* ---- TGroup vtable thunks ---- */

static void tgroup_draw_impl(TView *self)
{
    tgroup_draw((TGroup *)self);
}

static void tgroup_handle_event_impl(TView *self, TEvent *event)
{
    tgroup_handle_event((TGroup *)self, event);
}

static void tgroup_set_state_impl(TView *self, ushort aState, Boolean enable)
{
    tgroup_set_state((TGroup *)self, aState, enable);
}

static void tgroup_get_event_impl(TView *self, TEvent *event)
{
    tgroup_get_event((TGroup *)self, event);
}

static void tgroup_put_event_impl(TView *self, TEvent *event)
{
    /* Chain up through the owner hierarchy via virtual dispatch,
     * matching C++ TView::putEvent which is virtual and chains
     * owner->putEvent(event) all the way up to TProgram::putEvent.
     * TGroup does NOT override putEvent in C++ — it inherits TView's. */
    if (self->owner != NULL) {
        const TViewVTable *ovt = (const TViewVTable *)self->owner->base.vtable;
        if (ovt && ovt->putEvent)
            ovt->putEvent(self->owner, event);
        else
            tgroup_put_event((TGroup *)self->owner, event);
    } else {
        /* No owner — store locally as fallback */
        tgroup_put_event((TGroup *)self, event);
    }
}

static Boolean tgroup_valid_impl(TView *self, ushort command)
{
    return tgroup_valid((TGroup *)self, command);
}

static ushort tgroup_get_help_ctx_impl(TView *self)
{
    return tgroup_get_help_ctx((TGroup *)self);
}

static void tgroup_change_bounds_impl(TView *self, TRect bounds)
{
    tgroup_change_bounds((TGroup *)self, bounds);
}

static void tgroup_size_limits_default(TView *self, TPoint *minP, TPoint *maxP)
{
    tview_size_limits(self, minP, maxP);
}

static const TGroupVTable tgroup_vtable = {
    {
        { (void (*)(TObject *))tgroup_destroy },
        tgroup_handle_event_impl,
        tgroup_draw_impl,
        tgroup_set_state_impl,
        tview_map_color,
        tgroup_change_bounds_impl,
        (void (*)(TView *))tgroup_destroy,
        tgroup_get_help_ctx_impl,
        tgroup_valid_impl,
        tgroup_get_event_impl,
        tgroup_put_event_impl,
        tview_get_message_default,
        tgroup_size_limits_default
    },
    tgroup_get_buffer,
    tgroup_release_buffer
};

/* Override tgroup_init to set vtable - called from tgroup.c's tgroup_init,
   but we need to set the vtable here. We expose this as a post-init step. */
void tgroup_set_vtable(TGroup *self)
{
    self->view.base.vtable = (const TObjectVTable *)&tgroup_vtable;
}

/* ---- TWindow vtable ---- */

static void twindow_handle_event_impl(TView *self, TEvent *event)
{
    twindow_handle_event((TWindow *)self, event);
}

static void twindow_set_state_impl(TView *self, ushort aState, Boolean enable)
{
    twindow_set_state((TWindow *)self, aState, enable);
}

static void twindow_shut_down_impl(TView *self)
{
    twindow_shut_down((TWindow *)self);
}

static void twindow_size_limits_impl(TView *self, TPoint *minP, TPoint *maxP)
{
    twindow_size_limits((TWindow *)self, minP, maxP);
}

static const TGroupVTable twindow_vtable = {
    {
        { (void (*)(TObject *))twindow_destroy },
        twindow_handle_event_impl,
        tgroup_draw_impl,
        twindow_set_state_impl,
        tview_map_color,
        tgroup_change_bounds_impl,
        twindow_shut_down_impl,
        tgroup_get_help_ctx_impl,
        tgroup_valid_impl,
        tgroup_get_event_impl,
        tgroup_put_event_impl,
        tview_get_message_default,
        twindow_size_limits_impl
    },
    tgroup_get_buffer,
    tgroup_release_buffer
};

void twindow_set_vtable(TWindow *self)
{
    self->group.view.base.vtable = (const TObjectVTable *)&twindow_vtable;
}

/* ---- TDialog vtable ---- */

static void tdialog_handle_event_impl(TView *self, TEvent *event)
{
    tdialog_handle_event((TDialog *)self, event);
}

static Boolean tdialog_valid_impl(TView *self, ushort command)
{
    return tdialog_valid((TDialog *)self, command);
}

static const TGroupVTable tdialog_vtable = {
    {
        { (void (*)(TObject *))tdialog_destroy },
        tdialog_handle_event_impl,
        tgroup_draw_impl,
        twindow_set_state_impl,
        tview_map_color,
        tgroup_change_bounds_impl,
        twindow_shut_down_impl,
        tgroup_get_help_ctx_impl,
        tdialog_valid_impl,
        tgroup_get_event_impl,
        tgroup_put_event_impl,
        tview_get_message_default,
        twindow_size_limits_impl
    },
    tgroup_get_buffer,
    tgroup_release_buffer
};

void tdialog_set_vtable(TDialog *self)
{
    self->window.group.view.base.vtable = (const TObjectVTable *)&tdialog_vtable;
}

/* ---- TProgram vtable ---- */

static void tprogram_get_event_impl(TView *self, TEvent *event)
{
    tprogram_get_event((TProgram *)self, event);
}

static void tprogram_put_event_impl(TView *self, TEvent *event)
{
    tprogram_put_event((TProgram *)self, event);
}

static void tprogram_handle_event_impl(TView *self, TEvent *event)
{
    tprogram_handle_event((TProgram *)self, event);
}

static const TGroupVTable tprogram_vtable = {
    {
        { (void (*)(TObject *))tgroup_destroy },
        tprogram_handle_event_impl,
        tgroup_draw_impl,
        tgroup_set_state_impl,
        tprogram_map_color,
        tgroup_change_bounds_impl,
        (void (*)(TView *))tgroup_destroy,
        tgroup_get_help_ctx_impl,
        tgroup_valid_impl,
        tprogram_get_event_impl,
        tprogram_put_event_impl,
        tview_get_message_default,
        tgroup_size_limits_default
    },
    tgroup_get_buffer,
    tgroup_release_buffer
};

void tprogram_set_vtable(TProgram *self)
{
    self->group.view.base.vtable = (const TObjectVTable *)&tprogram_vtable;
}

/* ---- tgroup_message - must be here since it's used everywhere ---- */

void *tgroup_message(TView *receiver, ushort what, ushort command, void *infoPtr)
{
    if (receiver == NULL)
        return NULL;

    TEvent event;
    memset(&event, 0, sizeof(event));
    event.what = what;
    event.message.command = command;
    event.message.infoPtr = infoPtr;

    const TViewVTable *vt = (const TViewVTable *)receiver->base.vtable;
    if (vt && vt->handleEvent)
        vt->handleEvent(receiver, &event);

    if (event.what == evNothing)
        return event.message.infoPtr;
    return NULL;
}

/* Expose tgroup_exec_view for use by menus module (with custom execute function) */
ushort tgroup_exec_view_fn(TGroup *self, TView *p,
                            ushort (*executeFn)(TView *))
{
    if (p == NULL)
        return cmCancel;

    ushort saveOptions = p->options;
    TView *saveCurrent = self->current;

    p->options &= ~ofSelectable;
    self->current = p;

    Boolean wasInserted = (p->owner != NULL) ? True : False;
    if (!wasInserted)
        tgroup_insert(self, p);

    /* Use virtual setState to properly set sfModal + sfExposed,
     * matching C++ execView: p->setState(sfModal, True) */
    {
        const TViewVTable *vt = (const TViewVTable *)p->base.vtable;
        if (vt && vt->setState)
            vt->setState(p, sfModal, True);
        else
            tview_set_state(p, sfModal, True);
    }

    ushort retval = cmCancel;
    if (executeFn != NULL)
        retval = executeFn(p);
    else {
        do {
            self->endState = 0;
            do {
                TEvent e;
                memset(&e, 0, sizeof(e));
                tgroup_get_event(self, &e);
                tgroup_handle_event(self, &e);
            } while (self->endState == 0);
        } while (0);
        retval = self->endState;
    }

    if (!wasInserted) {
        /* Use tgroup_remove which calls hide() to erase the view
         * from the screen before unlinking, matching C++ execView */
        tgroup_remove(self, p);
    }

    self->current = saveCurrent;
    /* Use virtual setState to properly clear sfModal + sfExposed,
     * matching C++ execView: p->setState(sfModal, False) */
    {
        const TViewVTable *vt = (const TViewVTable *)p->base.vtable;
        if (vt && vt->setState)
            vt->setState(p, sfModal, False);
        else
            tview_set_state(p, sfModal, False);
    }
    p->options = saveOptions;

    return retval;
}
