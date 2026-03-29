/*------------------------------------------------------------*/
/* filename -           tlabel.c                              */
/*                                                            */
/* function(s)                                                */
/*                      TLabel member functions                */
/*------------------------------------------------------------*/

#include <tvision/tv.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

extern Boolean tv_show_markers;
static const uchar label_specialChars[] = { 175, 174, 26, 27, ' ', ' ' };

/* cpLabel: maps label indices to dialog-level palette indices.
 * Matches C++ cpLabel = "\x07\x08\x09\x09" */
static const uchar cpLabel[] = { 0x07, 0x08, 0x09, 0x09 };

/* Defined in views.c */
extern void tlabel_set_vtable(TLabel *self);

void tlabel_init(TLabel *self, TRect bounds, const char *aText, TView *aLink)
{
    tstatictext_init(&self->staticText, bounds, aText);
    tlabel_set_vtable(self);
    self->staticText.view.palette = cpLabel;
    self->staticText.view.paletteLen = sizeof(cpLabel);
    self->link = aLink;
    self->light = False;
    self->staticText.view.options |= ofPreProcess | ofPostProcess;
    self->staticText.view.eventMask |= evBroadcast;
}

void tlabel_destroy(TLabel *self)
{
    tstatictext_destroy(&self->staticText);
}

void tlabel_shut_down(TLabel *self)
{
    self->link = NULL;
    tstatictext_destroy(&self->staticText);
}

void tlabel_draw(TLabel *self)
{
    TAttrPair color;
    TDrawBuffer b;
    uchar scOff;

    tdrawbuffer_init(&b);

    if (self->light) {
        color.lo = tview_map_color(&self->staticText.view, 2);
        color.hi = tview_map_color(&self->staticText.view, 4);
        scOff = 0;
    } else {
        color.lo = tview_map_color(&self->staticText.view, 1);
        color.hi = tview_map_color(&self->staticText.view, 3);
        scOff = 4;
    }

    tdrawbuffer_move_char(&b, 0, ' ', color.lo, (ushort)self->staticText.view.size.x);
    if (self->staticText.text != NULL) {
        tdrawbuffer_move_cstr(&b, 1, tv_sv(self->staticText.text), color,
                              0xFFFF, 0);
    }
    if (tv_show_markers) {
        screencell_set_char(&b.data[0], (char)label_specialChars[scOff]);
    }
    tview_write_line(&self->staticText.view, 0, 0,
                     self->staticText.view.size.x, 1, b.data);

    tdrawbuffer_destroy(&b);
}

static void tlabel_focus_link(TLabel *self, TEvent *event)
{
    if (self->link != NULL && (self->link->options & ofSelectable))
        tview_focus(self->link);
    tview_clear_event(&self->staticText.view, event);
}

void tlabel_handle_event(TLabel *self, TEvent *event)
{
    /* Call base TStaticText handleEvent (which is just TView) */
    tview_handle_event(&self->staticText.view, event);

    if (event->what == evMouseDown) {
        tlabel_focus_link(self, event);
    } else if (event->what == evKeyDown) {
        char c = tv_hot_key(tv_sv(self->staticText.text));
        if (event->keyDown.keyCode != 0 &&
            (tv_get_alt_code(c) == event->keyDown.keyCode ||
             (c != 0 &&
              self->staticText.view.owner != NULL &&
              ((TGroup *)self->staticText.view.owner)->phase == phPostProcess &&
              c == (char)toupper((unsigned char)event->keyDown.charScan.charCode))))
        {
            tlabel_focus_link(self, event);
        }
    } else if (event->what == evBroadcast && self->link != NULL &&
               (event->message.command == cmReceivedFocus ||
                event->message.command == cmReleasedFocus))
    {
        self->light = (Boolean)((self->link->state & sfFocused) != 0);
        tview_draw_view(&self->staticText.view);
    }
}
