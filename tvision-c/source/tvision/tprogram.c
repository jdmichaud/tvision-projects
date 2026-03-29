/*------------------------------------------------------------*/
/* filename -       tprogram.c                                */
/*                                                            */
/* function(s)                                                */
/*                  TProgram member functions                  */
/*------------------------------------------------------------*/

#include <tvision/tv.h>
#include <tvision/internal/debuglog.h>
#include <tvision/internal/terminal.h>
#include <stdlib.h>
#include <string.h>
#include <limits.h>

/* Public variables (static members in C++) */
TProgram *tprogram_application = NULL;
TStatusLine *tprogram_status_line = NULL;
TMenuBar *tprogram_menu_bar = NULL;
TDeskTop *tprogram_desktop = NULL;
int tprogram_app_palette = apColor;
int tprogram_event_timeout_ms = 20;

/* Global pending event */
static TEvent tprogram_pending;

/* Extern globals */
extern TPoint tv_shadow_size;
extern Boolean tv_show_markers;
extern Boolean tv_command_set_changed;

/* Forward declarations for default init functions */
static TDeskTop *default_init_desktop(TRect r);
static TMenuBar *default_init_menu_bar(TRect r);
static TStatusLine *default_init_status_line(TRect r);

/* exitText for status line */
static const char *exitText = "~Alt-X~ Exit";

void tprogram_init(TProgram *self,
                   TProgCreateStatusLine cStatusLine,
                   TProgCreateMenuBar cMenuBar,
                   TProgCreateDeskTop cDeskTop)
{
    TRect r = tv_rect(0, 0, tscreen_screen_width, tscreen_screen_height);

    tgroup_init(&self->group, r);
    tprogram_set_vtable(self);

    self->createStatusLine = cStatusLine ? cStatusLine : default_init_status_line;
    self->createMenuBar = cMenuBar ? cMenuBar : default_init_menu_bar;
    self->createDeskTop = cDeskTop ? cDeskTop : default_init_desktop;

    tprogram_application = self;
    tprogram_init_screen(self);

    self->group.view.state = sfVisible | sfSelected | sfFocused | sfModal | sfExposed;
    self->group.view.options = 0;
    self->group.buffer = tscreen_screen_buffer;

    /* Create and insert desktop */
    if (self->createDeskTop != NULL) {
        TRect ext = tview_get_extent(&self->group.view);
        tprogram_desktop = self->createDeskTop(ext);
        if (tprogram_desktop != NULL)
            tgroup_insert(&self->group, (TView *)tprogram_desktop);
    }

    /* Create and insert status line */
    if (self->createStatusLine != NULL) {
        TRect ext = tview_get_extent(&self->group.view);
        tprogram_status_line = self->createStatusLine(ext);
        if (tprogram_status_line != NULL)
            tgroup_insert(&self->group, (TView *)tprogram_status_line);
    }

    /* Create and insert menu bar */
    if (self->createMenuBar != NULL) {
        TRect ext = tview_get_extent(&self->group.view);
        tprogram_menu_bar = self->createMenuBar(ext);
        if (tprogram_menu_bar != NULL)
            tgroup_insert(&self->group, (TView *)tprogram_menu_bar);
    }

    memset(&tprogram_pending, 0, sizeof(tprogram_pending));
}

void tprogram_destroy(TProgram *self)
{
    tprogram_application = NULL;
    /* Detach the screen buffer from the group BEFORE destroying subviews.
     * The group's buffer points to tscreen_screen_buffer, which is owned
     * by tscreen and will be freed in tscreen_destroy().  Without this,
     * tgroup_release_buffer() could double-free the screen buffer if
     * ofBuffered were ever set on the program group. */
    self->group.buffer = NULL;
    tgroup_destroy(&self->group);
}

void tprogram_shut_down(TProgram *self)
{
    tprogram_status_line = NULL;
    tprogram_menu_bar = NULL;
    tprogram_desktop = NULL;
    /* Detach screen buffer before destroying (see tprogram_destroy). */
    self->group.buffer = NULL;
    tgroup_destroy(&self->group);
}

void tprogram_run(TProgram *self)
{
    tgroup_execute(&self->group);
}

void tprogram_get_event(TProgram *self, TEvent *event)
{
    /* Flush the screen buffer to the terminal before waiting for events */
    tscreen_flush_screen();

    if (tprogram_pending.what != evNothing) {
        *event = tprogram_pending;
        tprogram_pending.what = evNothing;
    } else {
        teventqueue_wait_for_events(tprogram_event_timeout_ms);
        teventqueue_get_mouse_event(event);
        if (event->what == evNothing) {
            teventqueue_get_key_event(event);
            if (event->what == evNothing)
                tprogram_idle(self);
        }
    }

    /* Log mouse events for debugging */
    if ((event->what & (evMouseDown | evMouseUp | evMouseMove)) != 0) {
        TV_LOG("DISPATCH: what=0x%04X at (%d,%d) buttons=0x%02X\n",
               event->what, event->mouse.where.x, event->mouse.where.y,
               event->mouse.buttons);
    }

    /* Let status line handle key/mouse events first */
    if (tprogram_status_line != NULL) {
        if ((event->what & evKeyDown) != 0 ||
            ((event->what & evMouseDown) != 0 &&
             tview_contains_mouse((TView *)tprogram_status_line, event)))
        {
            tstatusline_handle_event(tprogram_status_line, event);
        }
    }

    /* Handle screen changed command */
    if (event->what == evCommand && event->message.command == cmScreenChanged) {
        tprogram_set_screen_mode(self, smUpdate);
        event->what = evNothing;
        event->message.infoPtr = self;
    }
}

void tprogram_put_event(TProgram *self, TEvent *event)
{
    (void)self;
    tprogram_pending = *event;
}

void tprogram_handle_event(TProgram *self, TEvent *event)
{
    if (event->what == evKeyDown) {
        char c = tv_get_alt_char(event->keyDown.keyCode);
        if (c >= '1' && c <= '9') {
            if (tprogram_desktop != NULL &&
                tgroup_valid(&tprogram_desktop->group, cmReleasedFocus))
            {
                if (tgroup_message((TView *)tprogram_desktop,
                                   evBroadcast,
                                   cmSelectWindowNum,
                                   (void *)(size_t)(c - '0')) != NULL)
                {
                    event->what = evNothing;
                    event->message.infoPtr = self;
                }
            } else {
                event->what = evNothing;
                event->message.infoPtr = self;
            }
        }
    }

    tgroup_handle_event(&self->group, event);

    if (event->what == evCommand && event->message.command == cmQuit) {
        tgroup_end_modal(&self->group, cmQuit);
        event->what = evNothing;
        event->message.infoPtr = self;
    }
}

void tprogram_idle(TProgram *self)
{
    if (tprogram_status_line != NULL)
        tstatusline_update(tprogram_status_line);

    if (tv_command_set_changed == True) {
        tgroup_message((TView *)self, evBroadcast, cmCommandSetChanged, NULL);
        tv_command_set_changed = False;
    }
}

void tprogram_init_screen(TProgram *self)
{
    (void)self;
    if ((tscreen_screen_mode & 0x00FF) != smMono) {
        if ((tscreen_screen_mode & smFont8x8) != 0)
            tv_shadow_size.x = 1;
        else
            tv_shadow_size.x = 2;
        tv_shadow_size.y = 1;
        tv_show_markers = False;
        if ((tscreen_screen_mode & 0x00FF) == smBW80)
            tprogram_app_palette = apBlackWhite;
        else
            tprogram_app_palette = apColor;
    } else {
        tv_shadow_size.x = 0;
        tv_shadow_size.y = 0;
        tv_show_markers = True;
        tprogram_app_palette = apMonochrome;
    }
}

void tprogram_set_screen_mode(TProgram *self, ushort mode)
{
    tmouse_hide();
    tscreen_set_video_mode(mode);
    tprogram_init_screen(self);
    self->group.buffer = tscreen_screen_buffer;
    /* Invalidate the damage tracking buffer so flush redraws everything */
    {
        extern TerminalBackend g_term;
        free(g_term.prevBuf);
        g_term.prevBuf = NULL;
    }
    TRect r = tv_rect(0, 0, tscreen_screen_width, tscreen_screen_height);
    tgroup_change_bounds(&self->group, r);
    tgroup_set_state(&self->group, sfExposed, False);
    tgroup_set_state(&self->group, sfExposed, True);
    tgroup_redraw(&self->group);
    tmouse_show();
}

TView *tprogram_valid_view(TProgram *self, TView *p)
{
    if (p == NULL)
        return NULL;
    if (tv_low_memory()) {
        if (p->base.vtable && p->base.vtable->destroy)
            p->base.vtable->destroy((TObject *)p);
        free(p);
        tprogram_out_of_memory(self);
        return NULL;
    }
    const TViewVTable *vt = (const TViewVTable *)p->base.vtable;
    if (vt && vt->valid && !vt->valid(p, cmValid)) {
        if (p->base.vtable && p->base.vtable->destroy)
            p->base.vtable->destroy((TObject *)p);
        free(p);
        return NULL;
    }
    return p;
}

void tprogram_out_of_memory(TProgram *self)
{
    (void)self;
}

/* Default initializer functions */

static TDeskTop *default_init_desktop(TRect r)
{
    return tprogram_init_desktop(r);
}

static TMenuBar *default_init_menu_bar(TRect r)
{
    return tprogram_init_menu_bar(r);
}

static TStatusLine *default_init_status_line(TRect r)
{
    return tprogram_init_status_line(r);
}

TDeskTop *tprogram_init_desktop(TRect r)
{
    r.a.y++;
    r.b.y--;
    TDeskTop *d = (TDeskTop *)malloc(sizeof(TDeskTop));
    if (d != NULL)
        tdesktop_init(d, r);
    return d;
}

TMenuBar *tprogram_init_menu_bar(TRect r)
{
    r.b.y = r.a.y + 1;
    TMenuBar *mb = (TMenuBar *)malloc(sizeof(TMenuBar));
    if (mb != NULL)
        tmenubar_init(mb, r, NULL);
    return mb;
}

TStatusLine *tprogram_init_status_line(TRect r)
{
    r.a.y = r.b.y - 1;
    TStatusItem *items = tstatusitem_create(exitText, kbAltX, cmQuit);
    TStatusItem *i2 = tstatusitem_create(NULL, kbF10, cmMenu);
    TStatusItem *i3 = tstatusitem_create(NULL, kbAltF3, cmClose);
    TStatusItem *i4 = tstatusitem_create(NULL, kbF5, cmZoom);
    TStatusItem *i5 = tstatusitem_create(NULL, kbCtrlF5, cmResize);

    /* Chain items */
    items->next = i2;
    i2->next = i3;
    i3->next = i4;
    i4->next = i5;

    TStatusDef *def = tstatusdef_create(0, 0xFFFF, items);

    TStatusLine *sl = (TStatusLine *)malloc(sizeof(TStatusLine));
    if (sl != NULL)
        tstatusline_init(sl, r, def);
    return sl;
}
