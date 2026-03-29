/*------------------------------------------------------------*/
/* filename -       tbutton.c                                 */
/*                                                            */
/* function(s)                                                */
/*          TButton member functions                           */
/*------------------------------------------------------------*/

#include <tvision/tv.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

/* Internal commands for default button management */
enum {
    cmGrabDefault    = 63,
    cmReleaseDefault = 64
};

/* Button display characters */
static const char *btn_shadows = "\xDC\xDB\xDF";
static const char *btn_markers = "[]";
static const uchar btn_specialChars[] = { 175, 174, 26, 27, ' ', ' ' };

extern Boolean tv_show_markers;

/* cpButton: maps button indices to dialog-level palette indices.
 * Matches C++ cpButton = "\x0A\x0B\x0C\x0D\x0E\x0E\x0E\x0F" */
static const uchar cpButton[] = { 0x0A, 0x0B, 0x0C, 0x0D, 0x0E, 0x0E, 0x0E, 0x0F };

/* Defined in views.c */
extern void tbutton_set_vtable(TButton *self);

void tbutton_init(TButton *self, TRect bounds, const char *aTitle,
                  ushort aCommand, ushort aFlags)
{
    tview_init(&self->view, bounds);
    tbutton_set_vtable(self);
    self->view.palette = cpButton;
    self->view.paletteLen = sizeof(cpButton);
    self->title = tv_new_str(aTitle);
    self->command = aCommand;
    self->flags = aFlags;
    self->amDefault = (Boolean)((aFlags & bfDefault) != 0);
    self->animationTimer = NULL;

    self->view.options |= ofSelectable | ofFirstClick | ofPreProcess | ofPostProcess;
    self->view.eventMask |= evBroadcast;
    if (!tview_command_enabled(aCommand))
        self->view.state |= sfDisabled;
}

void tbutton_destroy(TButton *self)
{
    if (self->title != NULL) {
        free((void *)self->title);
        self->title = NULL;
    }
}

void tbutton_draw(TButton *self)
{
    tbutton_draw_state(self, False);
}

static void tbutton_draw_title(TButton *self, TDrawBuffer *b,
                                int s, int i, TAttrPair cButton,
                                Boolean down)
{
    int l;
    if ((self->flags & bfLeftJust) != 0) {
        l = 1;
    } else {
        l = (s - tv_cstrlen(tv_sv(self->title)) - 1) / 2;
        if (l < 1) l = 1;
    }
    tdrawbuffer_move_cstr(b, (ushort)(i + l), tv_sv(self->title), cButton, 0xFFFF, 0);

    if (tv_show_markers == True && !down) {
        int scOff;
        if ((self->view.state & sfSelected) != 0)
            scOff = 0;
        else if (self->amDefault)
            scOff = 2;
        else
            scOff = 4;
        screencell_set_char(&b->data[0], (char)btn_specialChars[scOff]);
        screencell_set_char(&b->data[s], (char)btn_specialChars[scOff + 1]);
    }
}

void tbutton_draw_state(TButton *self, Boolean down)
{
    TAttrPair cButton, cShadow;
    TDrawBuffer b;

    tdrawbuffer_init(&b);

    if ((self->view.state & sfDisabled) != 0) {
        cButton.lo = tview_map_color(&self->view, 4);
        cButton.hi = tview_map_color(&self->view, 4);
    } else {
        cButton.lo = tview_map_color(&self->view, 1);
        cButton.hi = tview_map_color(&self->view, 5);
        if ((self->view.state & sfActive) != 0) {
            if ((self->view.state & sfSelected) != 0) {
                cButton.lo = tview_map_color(&self->view, 3);
                cButton.hi = tview_map_color(&self->view, 7);
            } else if (self->amDefault) {
                cButton.lo = tview_map_color(&self->view, 2);
                cButton.hi = tview_map_color(&self->view, 6);
            }
        }
    }
    cShadow.lo = tview_map_color(&self->view, 8);
    cShadow.hi = cShadow.lo;

    int s = self->view.size.x - 1;
    int T = self->view.size.y / 2 - 1;
    char ch = ' ';
    int y;

    for (y = 0; y <= self->view.size.y - 2; y++) {
        int i;
        tdrawbuffer_move_char(&b, 0, ' ', cButton.lo, (ushort)self->view.size.x);
        screencell_set_attr(&b.data[0], cShadow.lo);
        if (down) {
            screencell_set_attr(&b.data[1], cShadow.lo);
            ch = ' ';
            i = 2;
        } else {
            screencell_set_attr(&b.data[s], cShadow.lo);
            if (tv_show_markers == True) {
                ch = ' ';
            } else {
                if (y == 0)
                    screencell_set_char(&b.data[s], btn_shadows[0]);
                else
                    screencell_set_char(&b.data[s], btn_shadows[1]);
                ch = btn_shadows[2];
            }
            i = 1;
        }

        if (y == T && self->title != NULL)
            tbutton_draw_title(self, &b, s, i, cButton, down);

        if (tv_show_markers && !down) {
            screencell_set_char(&b.data[1], btn_markers[0]);
            screencell_set_char(&b.data[s - 1], btn_markers[1]);
        }
        tview_write_line(&self->view, 0, (short)y, self->view.size.x, 1, b.data);
    }
    tdrawbuffer_move_char(&b, 0, ' ', cShadow.lo, 2);
    tdrawbuffer_move_char(&b, 2, ch, cShadow.lo, (ushort)(s - 1));
    tview_write_line(&self->view, 0, (short)(self->view.size.y - 1),
                     self->view.size.x, 1, b.data);

    tdrawbuffer_destroy(&b);
}

void tbutton_handle_event(TButton *self, TEvent *event)
{
    tview_handle_event(&self->view, event);

    char c = tv_hot_key(tv_sv(self->title));

    switch (event->what) {
    case evMouseDown:
        if ((self->view.state & sfDisabled) == 0) {
            /* Track mouse while button held — matching C++ TButton::handleEvent.
             * Show pressed state when mouse is inside button rect,
             * unpressed when outside. Only fire press() on release inside. */
            TRect clickRect = tview_get_extent(&self->view);
            clickRect.b.x++;
            {
                Boolean down = False;
                TPoint mouse;
                do {
                    mouse = tview_make_local(&self->view, event->mouse.where);
                    if (down != (Boolean)(mouse.x >= clickRect.a.x && mouse.x < clickRect.b.x &&
                                          mouse.y >= clickRect.a.y && mouse.y < clickRect.b.y))
                    {
                        down = (Boolean)(!down);
                        tbutton_draw_state(self, down);
                    }
                } while (tview_mouse_event(&self->view, event, evMouseMove));
                if (down) {
                    tbutton_press(self);
                    tbutton_draw_state(self, False);
                }
            }
        }
        tview_clear_event(&self->view, event);
        break;

    case evKeyDown:
        if (event->keyDown.keyCode != 0 &&
            (event->keyDown.keyCode == tv_get_alt_code(c) ||
             ((self->view.owner != NULL &&
               ((TGroup *)self->view.owner)->phase == phPostProcess &&
               c != 0 &&
               c == (char)toupper((unsigned char)event->keyDown.charScan.charCode)) ||
              ((self->view.state & sfFocused) != 0 &&
               event->keyDown.charScan.charCode == ' '))))
        {
            tbutton_draw_state(self, True);
            tbutton_press(self);
            tbutton_draw_state(self, False);
            tview_clear_event(&self->view, event);
        }
        break;

    case evBroadcast:
        switch (event->message.command) {
        case cmDefault:
            if (self->amDefault && !(self->view.state & sfDisabled)) {
                tbutton_press(self);
                tview_clear_event(&self->view, event);
            }
            break;
        case cmGrabDefault:
        case cmReleaseDefault:
            if ((self->flags & bfDefault) != 0) {
                self->amDefault = (Boolean)(event->message.command == cmReleaseDefault);
                tview_draw_view(&self->view);
            }
            break;
        case cmCommandSetChanged:
            tview_set_state(&self->view, sfDisabled,
                            (Boolean)(!tview_command_enabled(self->command)));
            tview_draw_view(&self->view);
            break;
        }
        break;
    }
}

void tbutton_make_default(TButton *self, Boolean enable)
{
    if ((self->flags & bfDefault) == 0) {
        tgroup_message(self->view.owner,
                       evBroadcast,
                       enable ? cmGrabDefault : cmReleaseDefault,
                       self);
        self->amDefault = enable;
        tview_draw_view(&self->view);
    }
}

void tbutton_set_state(TButton *self, ushort aState, Boolean enable)
{
    tview_set_state(&self->view, aState, enable);
    if (aState & (sfSelected | sfActive))
        tview_draw_view(&self->view);
    if ((aState & sfFocused) != 0)
        tbutton_make_default(self, enable);
}

void tbutton_press(TButton *self)
{
    tgroup_message(self->view.owner, evBroadcast, cmRecordHistory, NULL);
    if ((self->flags & bfBroadcast) != 0) {
        tgroup_message(self->view.owner, evBroadcast, self->command, self);
    } else {
        TEvent e;
        memset(&e, 0, sizeof(e));
        e.what = evCommand;
        e.message.command = self->command;
        e.message.infoPtr = self;
        if (self->view.owner != NULL) {
            TGroup *grp = (TGroup *)self->view.owner;
            tgroup_put_event(grp, &e);
        }
    }
}
