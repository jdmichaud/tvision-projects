/*------------------------------------------------------------*/
/* filename -       popupmnu.c                                */
/*                                                            */
/* function(s)                                                */
/*            popupMenu - spawn and execute a popup menu      */
/*------------------------------------------------------------*/

#include <tvision/menus.h>
#include <tvision/views.h>
#include <tvision/app.h>
#include <stdlib.h>

/*
 * popupMenu: creates a TMenuPopup at the given position, executes it,
 * and optionally generates an event on the receiver.
 *
 * arguments:
 *   where    - position in absolute coordinates
 *   aMenu    - chain of menu items (ownership transferred)
 *   receiver - if not NULL, an evCommand event is generated
 *
 * returns:   the selected command, or 0 if cancelled
 */

static void auto_place_popup(TMenuPopup *m, TPoint p)
{
    TProgram *app = tprogram_application;
    if (app == NULL) return;

    TRect r = tview_get_bounds(&m->menubox.menuview.view);
    TPoint appSize = app->group.view.size;
    TPoint d;
    d.x = appSize.x - p.x;
    d.y = appSize.y - p.y;

    int moveX = m->menubox.menuview.view.size.x < d.x ?
                m->menubox.menuview.view.size.x : d.x;
    int moveY = m->menubox.menuview.view.size.y + 1 < d.y ?
                m->menubox.menuview.view.size.y + 1 : d.y;

    r.a.x += moveX;
    r.a.y += moveY;
    r.b.x += moveX;
    r.b.y += moveY;

    /* If popup contains the point, try moving it */
    if (r.a.x <= p.x && p.x < r.b.x &&
        r.a.y <= p.y && p.y < r.b.y) {
        if (r.b.y - r.a.y < p.y) {
            int shift = -(r.b.y - p.y);
            r.a.y += shift;
            r.b.y += shift;
        }
    }

    tview_set_bounds(&m->menubox.menuview.view, r);
}

ushort tv_popup_menu(TPoint where, TMenuItem *aMenuItems, TGroup *receiver)
{
    ushort res = 0;
    TProgram *app = tprogram_application;
    if (app == NULL) return 0;

    TPoint p = tview_make_local(&app->group.view, where);
    TRect bounds = tv_rect(p.x, p.y, p.x, p.y);
    TMenu *menu = tmenu_create(aMenuItems);
    TMenuPopup *menuPopup = (TMenuPopup *)malloc(sizeof(TMenuPopup));
    if (menuPopup == NULL) {
        tmenu_destroy(menu);
        return 0;
    }
    tmenupopup_init(menuPopup, bounds, menu, NULL);
    auto_place_popup(menuPopup, p);

    /* Execute the popup */
    res = tgroup_exec_view(&app->group, &menuPopup->menubox.menuview.view);

    tmenupopup_destroy(menuPopup);
    free(menuPopup);

    /* Generate event on receiver */
    if (res != 0 && receiver != NULL) {
        TEvent event;
        memset(&event, 0, sizeof(TEvent));
        event.what = evCommand;
        event.message.command = res;
        tgroup_put_event(receiver, &event);
    }

    return res;
}
