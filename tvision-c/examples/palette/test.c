/*-------------------------------------------------------*/
/*   test.c: Main test module for palette example (C99)  */
/*-------------------------------------------------------*/

#include <stdlib.h>
#include <string.h>

#include <tvision/tv.h>
#include "cmds.h"
#include "test.h"
#include "palette.h"

void ttestapp_init(TTestApp *self)
{
    memset(self, 0, sizeof(*self));
}

TMenuBar *ttestapp_init_menu_bar(TRect bounds)
{
    bounds.b.y = bounds.a.y + 1;

    TMenu *menu = tmenu_create(
        tmenuitem_chain(
            tmenuitem_create("~A~bout...", cmAbout_pal, kbAltA, 0, NULL),
            tmenuitem_chain(
                tmenuitem_create("~P~alette", cmPaletteView_pal, kbAltP, 0, NULL),
                tmenuitem_create("E~x~it", cmQuit, kbAltX, 0, NULL)
            )
        )
    );

    TMenuBar *mb = (TMenuBar *)calloc(1, sizeof(TMenuBar));
    tmenubar_init(mb, bounds, menu);
    return mb;
}

static void ttestapp_about_dlg(void)
{
    TDialog *aboutDlgBox = (TDialog *)calloc(1, sizeof(TDialog));
    if (!aboutDlgBox) return;
    tdialog_init(aboutDlgBox, tv_rect(0, 0, 47, 13), "About");

    TStaticText *st = (TStaticText *)calloc(1, sizeof(TStaticText));
    tstatictext_init(st, tv_rect(2, 1, 45, 9),
        "\n\003PALETTE EXAMPLE\n \n"
        "\003A Turbo Vision Demo\n \n"
        "\003written by\n \n"
        "\003Borland C++ Tech Support\n");
    tgroup_insert(&aboutDlgBox->window.group, (TView *)st);

    TButton *ok = (TButton *)calloc(1, sizeof(TButton));
    tbutton_init(ok, tv_rect(18, 10, 29, 12), "OK", cmOK, bfDefault);
    tgroup_insert(&aboutDlgBox->window.group, (TView *)ok);

    aboutDlgBox->window.group.view.options |= (ofCenterX | ofCenterY);

    tgroup_exec_view(&tprogram_desktop->group, (TView *)aboutDlgBox);
    tdialog_destroy(aboutDlgBox);
    free(aboutDlgBox);
}

void ttestapp_handle_event(TTestApp *self, TEvent *event)
{
    (void)self;
    tapplication_handle_event(&self->base, event);
    switch (event->what) {
    case evCommand:
        switch (event->message.command) {
        case cmAbout_pal:
            ttestapp_about_dlg();
            break;
        case cmPaletteView_pal:
            /* Palette view not yet fully implemented in C99 */
            break;
        default:
            return;
        }
        break;
    default:
        return;
    }
    event->what = evNothing;
}

/* Vtable-compatible handleEvent wrapper */
static void ttestapp_handle_event_impl(TView *self, TEvent *event)
{
    ttestapp_handle_event((TTestApp *)self, event);
}

/* Custom vtable with overridden handleEvent */
static TGroupVTable ttestapp_pal_vtable;

static void ttestapp_install_vtable(TApplication *app)
{
    memcpy(&ttestapp_pal_vtable, app->program.group.view.base.vtable,
           sizeof(TGroupVTable));
    ttestapp_pal_vtable.base.handleEvent = ttestapp_handle_event_impl;
    app->program.group.view.base.vtable =
        (const TObjectVTable *)&ttestapp_pal_vtable;
}

int main(void)
{
    (void)ttestapp_init;
    TApplication app;
    tapplication_init_ex(&app,
        NULL,
        ttestapp_init_menu_bar,
        NULL);
    ttestapp_install_vtable(&app);
    tapplication_run(&app);
    tapplication_destroy(&app);
    return 0;
}
