/*-------------------------------------------------------*/
/*   mmenu.h: TMultiMenu class definition (C99)          */
/*                                                       */
/*   A menubar that supports dynamic changing of menus   */
/*   via the messaging system.                           */
/*-------------------------------------------------------*/

#ifndef MMENU_H
#define MMENU_H

#include <tvision/tv.h>

typedef struct TMultiMenu {
    TMenuBar  base;
    TMenu   **mList;
    int        numMenus;
} TMultiMenu;

enum { cmMMChangeMenu = 0x1600 };

TMultiMenu *tmultimenu_init_menus(TMultiMenu *self, const TRect *bounds,
                                  TMenu *aMenu[], int nMenus);
void         tmultimenu_destroy(TMultiMenu *self);
void         tmultimenu_handle_event(TMultiMenu *self, TEvent *event);

#endif /* MMENU_H */
