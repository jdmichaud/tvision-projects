/*---------------------------------------------------------*/
/*                                                         */
/*   Turbo Vision Hello World Demo Source File (C99)       */
/*                                                         */
/*---------------------------------------------------------*/

#include <tvision/tv.h>
#include <stdlib.h>
#include <string.h>

enum { GreetThemCmd = 100 };

/* Forward declarations */
static void thelloapp_greeting_box(void);
static void thelloapp_handle_event(TView *self, TEvent *event);
static TMenuBar *thelloapp_init_menu_bar(TRect r);
static TStatusLine *thelloapp_init_status_line(TRect r);

static void thelloapp_greeting_box(void)
{
    TDialog *d = (TDialog *)calloc(1, sizeof(TDialog));
    if (!d) return;
    tdialog_init(d, tv_rect(25, 5, 55, 16), "Hello, World!");

    TStaticText *st = (TStaticText *)calloc(1, sizeof(TStaticText));
    tstatictext_init(st, tv_rect(3, 5, 15, 6), "How are you?");
    tgroup_insert(&d->window.group, (TView *)st);

    TButton *b1 = (TButton *)calloc(1, sizeof(TButton));
    tbutton_init(b1, tv_rect(16, 2, 28, 4), "Terrific", cmCancel, bfNormal);
    tgroup_insert(&d->window.group, (TView *)b1);

    TButton *b2 = (TButton *)calloc(1, sizeof(TButton));
    tbutton_init(b2, tv_rect(16, 4, 28, 6), "Ok", cmCancel, bfNormal);
    tgroup_insert(&d->window.group, (TView *)b2);

    TButton *b3 = (TButton *)calloc(1, sizeof(TButton));
    tbutton_init(b3, tv_rect(16, 6, 28, 8), "Lousy", cmCancel, bfNormal);
    tgroup_insert(&d->window.group, (TView *)b3);

    TButton *b4 = (TButton *)calloc(1, sizeof(TButton));
    tbutton_init(b4, tv_rect(16, 8, 28, 10), "Cancel", cmCancel, bfNormal);
    tgroup_insert(&d->window.group, (TView *)b4);

    tgroup_exec_view(&tprogram_desktop->group, (TView *)d);
    tdialog_destroy(d);
    free(d);
}

static void thelloapp_handle_event(TView *self, TEvent *event)
{
    tapplication_handle_event((TApplication *)self, event);
    if (event->what == evCommand) {
        switch (event->message.command) {
        case GreetThemCmd:
            thelloapp_greeting_box();
            event->what = evNothing;
            break;
        default:
            break;
        }
    }
}

static TMenuBar *thelloapp_init_menu_bar(TRect r)
{
    r.b.y = r.a.y + 1;

    TMenu *menu = tmenu_create(
        tmenuitem_chain(
            tmenuitem_create_submenu("~H~ello", kbAltH, 0,
                tmenu_create(
                    tmenuitem_chain(
                        tmenuitem_create("~G~reeting...", GreetThemCmd, kbAltG, 0, NULL),
                        tmenuitem_chain(
                            tmenuitem_create(NULL, 0, kbNoKey, 0, NULL), /* separator */
                            tmenuitem_create("E~x~it", cmQuit, kbAltX, 0, "Alt-X")
                        )
                    )
                )
            ),
            NULL
        )
    );

    TMenuBar *mb = (TMenuBar *)calloc(1, sizeof(TMenuBar));
    tmenubar_init(mb, r, menu);
    return mb;
}

static TStatusLine *thelloapp_init_status_line(TRect r)
{
    r.a.y = r.b.y - 1;

    TStatusDef *def = tstatusdef_create(0, 0xFFFF, NULL);
    tstatusdef_add_item(def, tstatusitem_create("~Alt-X~ Exit", kbAltX, cmQuit));
    tstatusdef_add_item(def, tstatusitem_create(NULL, kbF10, cmMenu));

    TStatusLine *sl = (TStatusLine *)calloc(1, sizeof(TStatusLine));
    tstatusline_init(sl, r, def);
    return sl;
}

/* Custom vtable with overridden handleEvent */
static TGroupVTable thelloapp_vtable;

static void thelloapp_install_vtable(TApplication *app)
{
    memcpy(&thelloapp_vtable, app->program.group.view.base.vtable,
           sizeof(TGroupVTable));
    thelloapp_vtable.base.handleEvent = thelloapp_handle_event;
    app->program.group.view.base.vtable =
        (const TObjectVTable *)&thelloapp_vtable;
}

int main(void)
{
    TApplication app;
    tapplication_init_ex(&app,
                         thelloapp_init_status_line,
                         thelloapp_init_menu_bar,
                         NULL);

    thelloapp_install_vtable(&app);

    tapplication_run(&app);
    tapplication_destroy(&app);
    return 0;
}
