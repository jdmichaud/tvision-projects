/*---------------------------------------------------------*/
/*   Backgrnd.c : TChBackground implementation (C99)       */
/*---------------------------------------------------------*/

#include <string.h>
#include <stdlib.h>

#include "backgrnd.h"

/*
 * TChBackground vtable overrides
 */
static Boolean tchbackground_valid_impl(TView *self, ushort command)
{
    TChBackground *bg = (TChBackground *)self;
    if (tdialog_valid(&bg->base, command)) {
        if (bg->background && command == cmOK) {
            /* Read the pattern character from the input line */
            if (bg->input && bg->input->data && bg->input->data[0] != '\0') {
                TBackground *back = (TBackground *)bg->background;
                back->pattern = bg->input->data[0];
                tview_draw_view((TView *)back);
            }
            return False; /* Keep dialog open */
        }
        return True;
    }
    return False;
}

static TGroupVTable tchbackground_vtable;

static void tchbackground_set_vtable(TChBackground *self)
{
    if (tchbackground_vtable.base.base.destroy == NULL) {
        memcpy(&tchbackground_vtable, self->base.window.group.view.base.vtable,
               sizeof(TGroupVTable));
        tchbackground_vtable.base.valid = tchbackground_valid_impl;
    }
    self->base.window.group.view.base.vtable =
        (const TObjectVTable *)&tchbackground_vtable;
}

TChBackground *tchbackground_init(TChBackground *self, void *bg)
{
    TRect wr, r;

    if (!self) return NULL;

    wr = tv_rect(0, 0, 29, 9);
    tdialog_init(&self->base, wr, "Background");
    tchbackground_set_vtable(self);
    self->background = bg;

    /* Center the dialog on the desktop */
    if (tprogram_desktop) {
        TPoint dsz = tprogram_desktop->group.view.size;
        tv_rect_move(&wr, (dsz.x - wr.b.x) / 2, (dsz.y - wr.b.y) / 2);
        tview_change_bounds(&self->base.window.group.view, wr);
    }

    r = tv_rect(4, 5, 7, 6);
    self->input = (TInputLine *)calloc(1, sizeof(TInputLine));
    tinputline_init(self->input, r, 1);
    tgroup_insert(&self->base.window.group, (TView *)self->input);

    r = tv_rect(2, 2, 27, 3);
    {
        TStaticText *st = (TStaticText *)calloc(1, sizeof(TStaticText));
        tstatictext_init(st, r, "Enter background pattern:");
        tgroup_insert(&self->base.window.group, (TView *)st);
    }

    r = tv_rect(16, 4, 26, 6);
    {
        TButton *b = (TButton *)calloc(1, sizeof(TButton));
        tbutton_init(b, r, "~A~pply", cmOK, bfDefault);
        tgroup_insert(&self->base.window.group, (TView *)b);
    }

    r = tv_rect(16, 6, 26, 8);
    {
        TButton *b = (TButton *)calloc(1, sizeof(TButton));
        tbutton_init(b, r, "~C~lose", cmCancel, bfNormal);
        tgroup_insert(&self->base.window.group, (TView *)b);
    }

    tview_focus((TView *)self->input);

    return self;
}
