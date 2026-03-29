/*------------------------------------------------------------*/
/* filename -       menu.c                                    */
/*                                                            */
/* function(s)                                                */
/*            TSubMenu helper functions                       */
/*            TStatusDef/TStatusItem builder helpers           */
/*            TMenuItem chaining (C version of operator+)     */
/*------------------------------------------------------------*/

#include <tvision/menus.h>
#include <tvision/dialogs.h>
#include <stdlib.h>
#include <string.h>

/*
 * NOTE: The main menu infrastructure (tmenuitem_create, tmenu_create,
 * tmenuview_*, tmenubar_*, tmenubox_*, tmenupopup_*) is already
 * in menus.c. This file adds the TSubMenu builder helpers and
 * TStatusDef/TStatusItem chain helpers (from menu.cpp in C++).
 */

/* ---- TSubMenu ---- */

/*
 * Create a TSubMenu - a TMenuItem that has a submenu.
 * In C++: TSubMenu::TSubMenu(name, key, helpCtx) creates a TMenuItem
 *         with an empty TMenu as its submenu.
 */
TMenuItem *tsubmenu_create(const char *name, ushort keyCode, ushort helpCtx)
{
    TMenu *subMenu = tmenu_create(NULL);
    return tmenuitem_create_submenu(name, keyCode, helpCtx, subMenu);
}

/*
 * Add a TMenuItem to a TSubMenu chain.
 * C++ equivalent: TSubMenu& operator+(TSubMenu& s, TMenuItem& i)
 */
TMenuItem *tsubmenu_add_item(TMenuItem *submenu, TMenuItem *item)
{
    if (submenu == NULL) return item;

    /* Find last submenu in chain */
    TMenuItem *sub = submenu;
    while (sub->next != NULL)
        sub = sub->next;

    if (sub->subMenu == NULL) return submenu;

    if (sub->subMenu->items == NULL) {
        sub->subMenu->items = item;
        sub->subMenu->deflt = item;
    } else {
        TMenuItem *cur = sub->subMenu->items;
        while (cur->next != NULL)
            cur = cur->next;
        cur->next = item;
    }
    return submenu;
}

/*
 * Chain two TSubMenus together.
 * C++ equivalent: TSubMenu& operator+(TSubMenu& s1, TSubMenu& s2)
 */
TMenuItem *tsubmenu_chain(TMenuItem *s1, TMenuItem *s2)
{
    return tmenuitem_chain(s1, s2);
}

/* TStatusDef/TStatusItem builders are in tstatusl.c */
