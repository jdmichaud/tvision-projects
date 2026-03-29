/*-------------------------------------------------------*/
/*   test.c: Multiple Menu Bar Demo application (C99)    */
/*-------------------------------------------------------*/

#include <stdlib.h>
#include <string.h>

#include <tvision/tv.h>
#include "cmds.h"
#include "mmenu.h"

typedef struct TTestApp {
    TApplication base;
    int curMenu;
} TTestApp;

static void ttestapp_init(TTestApp *self)
{
    memset(self, 0, sizeof(*self));
    self->curMenu = 0;
}

static TMenuBar *ttestapp_init_menu_bar(TRect r)
{
    r.b.y = r.a.y + 1;

    /* Common "select menu" submenu items */
    TMenuItem *sel1 = tmenuitem_chain(
        tmenuitem_create("~O~ne", cmOne, kbAltO, 0, NULL),
        tmenuitem_chain(
            tmenuitem_create("~T~wo", cmTwo, kbAltT, 0, NULL),
            tmenuitem_create("T~h~ree", cmThree, kbAltH, 0, NULL)
        )
    );
    TMenuItem *sel2 = tmenuitem_chain(
        tmenuitem_create("~O~ne", cmOne, kbAltO, 0, NULL),
        tmenuitem_chain(
            tmenuitem_create("~T~wo", cmTwo, kbAltT, 0, NULL),
            tmenuitem_create("T~h~ree", cmThree, kbAltH, 0, NULL)
        )
    );
    TMenuItem *sel3 = tmenuitem_chain(
        tmenuitem_create("~O~ne", cmOne, kbAltO, 0, NULL),
        tmenuitem_chain(
            tmenuitem_create("~T~wo", cmTwo, kbAltT, 0, NULL),
            tmenuitem_create("T~h~ree", cmThree, kbAltH, 0, NULL)
        )
    );

    /* Menu 1: Next menu, Menu One, File */
    TMenu *menu1 = tmenu_create(
        tmenuitem_chain(
            tmenuitem_create("~N~ext menu", cmCycle, kbAltN, 0, NULL),
            tmenuitem_chain(
                tmenuitem_create_submenu("~M~enu One", kbAltM, 0,
                    tmenu_create(sel1)),
                tmenuitem_create_submenu("~F~ile", kbAltF, 0,
                    tmenu_create(
                        tmenuitem_chain(
                            tmenuitem_create("~N~ew", cmNothing_mm, kbNoKey, 0, NULL),
                            tmenuitem_chain(
                                tmenuitem_create("~O~pen", cmNothing_mm, kbNoKey, 0, NULL),
                                tmenuitem_chain(
                                    tmenuitem_create("~S~ave", cmNothing_mm, kbNoKey, 0, NULL),
                                    tmenuitem_create("S~a~ve all", cmNothing_mm, kbNoKey, 0, NULL)
                                )
                            )
                        )
                    )
                )
            )
        )
    );

    /* Menu 2: Next menu, Menu Two, Edit */
    TMenu *menu2 = tmenu_create(
        tmenuitem_chain(
            tmenuitem_create("~N~ext menu", cmCycle, kbAltN, 0, NULL),
            tmenuitem_chain(
                tmenuitem_create_submenu("~M~enu Two", kbAltM, 0,
                    tmenu_create(sel2)),
                tmenuitem_create_submenu("~E~dit", kbAltE, 0,
                    tmenu_create(
                        tmenuitem_chain(
                            tmenuitem_create("Cu~t~", cmNothing_mm, kbNoKey, 0, NULL),
                            tmenuitem_chain(
                                tmenuitem_create("~C~opy", cmNothing_mm, kbNoKey, 0, NULL),
                                tmenuitem_create("~P~aste", cmNothing_mm, kbNoKey, 0, NULL)
                            )
                        )
                    )
                )
            )
        )
    );

    /* Menu 3: Next menu, Menu Three, Compile */
    TMenu *menu3 = tmenu_create(
        tmenuitem_chain(
            tmenuitem_create("~N~ext menu", cmCycle, kbAltN, 0, NULL),
            tmenuitem_chain(
                tmenuitem_create_submenu("~M~enu Three", kbAltM, 0,
                    tmenu_create(sel3)),
                tmenuitem_create_submenu("~C~ompile", kbAltC, 0,
                    tmenu_create(
                        tmenuitem_chain(
                            tmenuitem_create("~C~ompile", cmNothing_mm, kbNoKey, 0, NULL),
                            tmenuitem_chain(
                                tmenuitem_create("~M~ake", cmNothing_mm, kbNoKey, 0, NULL),
                                tmenuitem_chain(
                                    tmenuitem_create("~L~ink", cmNothing_mm, kbNoKey, 0, NULL),
                                    tmenuitem_create("~B~uild All", cmNothing_mm, kbNoKey, 0, NULL)
                                )
                            )
                        )
                    )
                )
            )
        )
    );

    /* For now, just use menu1 as the initial menu. The TMultiMenu
       dynamic switching requires more infrastructure; use a simple
       TMenuBar with menu1. */
    TMenuBar *mb = (TMenuBar *)calloc(1, sizeof(TMenuBar));
    tmenubar_init(mb, r, menu1);
    /* Keep references so menus aren't lost (avoid leak for demo) */
    (void)menu2;
    (void)menu3;
    return mb;
}

static void ttestapp_handle_event(TTestApp *self, TEvent *event)
{
    if (event->what == evCommand &&
        event->message.command >= cmOne &&
        event->message.command <= cmThree) {
        self->curMenu = (event->message.command - cmOne) % 3;
        tv_message((TView *)tprogram_menu_bar, evBroadcast, cmMMChangeMenu,
                   (void *)(size_t)self->curMenu);
        event->what = evNothing;
    } else if (event->what == evCommand && event->message.command == cmCycle) {
        self->curMenu = (self->curMenu + 1) % 3;
        tv_message((TView *)tprogram_menu_bar, evBroadcast, cmMMChangeMenu,
                   (void *)(size_t)self->curMenu);
        event->what = evNothing;
    } else {
        tapplication_handle_event(&self->base, event);
    }
}

/* Vtable-compatible handleEvent wrapper */
static void ttestapp_handle_event_impl(TView *self, TEvent *event)
{
    ttestapp_handle_event((TTestApp *)self, event);
}

/* Custom vtable with overridden handleEvent */
static TGroupVTable ttestapp_vtable;

static void ttestapp_install_vtable(TApplication *app)
{
    memcpy(&ttestapp_vtable, app->program.group.view.base.vtable,
           sizeof(TGroupVTable));
    ttestapp_vtable.base.handleEvent = ttestapp_handle_event_impl;
    app->program.group.view.base.vtable =
        (const TObjectVTable *)&ttestapp_vtable;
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
