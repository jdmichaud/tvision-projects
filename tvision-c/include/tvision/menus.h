#ifndef TVISION_MENUS_H
#define TVISION_MENUS_H

#include <tvision/views.h>

/* Forward declarations */
typedef struct TMenu TMenu;
typedef struct TMenuItem TMenuItem;
typedef struct TMenuView TMenuView;
typedef struct TSubMenu TSubMenu;

/* TMenuItem */
struct TMenuItem {
    TMenuItem *next;
    const char *name;       /* Display text, may contain ~X~ for shortcut */
    ushort command;         /* 0 if submenu */
    ushort keyCode;         /* Hotkey code */
    ushort helpCtx;
    union {
        const char *param;  /* Shortcut text for leaf items */
        TMenu *subMenu;     /* Submenu for non-leaf items */
    };
    Boolean disabled;
};

/* TMenu */
struct TMenu {
    TMenuItem *items;
    TMenuItem *deflt;
};

/* TMenuView */
struct TMenuView {
    TView view;
    TMenu *menu;
    TMenuView *parentMenu;
    TMenuItem *current;
};

/* API */
TMenuItem *tmenuitem_create(const char *name, ushort command, ushort keyCode,
                            ushort helpCtx, const char *param);
TMenuItem *tmenuitem_create_submenu(const char *name, ushort keyCode,
                                     ushort helpCtx, TMenu *subMenu);
TMenuItem *tmenuitem_chain(TMenuItem *a, TMenuItem *b);
void tmenuitem_destroy(TMenuItem *item);

TMenu *tmenu_create(TMenuItem *items);
void tmenu_destroy(TMenu *menu);

void tmenuview_init(TMenuView *self, TRect bounds, TMenu *aMenu, TMenuView *aParent);
void tmenuview_destroy(TMenuView *self);
ushort tmenuview_execute(TMenuView *self);
void tmenuview_select(TMenuView *self);
void tmenuview_handle_event(TMenuView *self, TEvent *event);

/* Forward declarations */
typedef struct TMenuBar TMenuBar;
typedef struct TMenuBox TMenuBox;
typedef struct TMenuPopup TMenuPopup;

/* TMenuBar - horizontal menu bar */
struct TMenuBar {
    TMenuView menuview;
};

void tmenubar_init(TMenuBar *self, TRect bounds, TMenu *aMenu);
void tmenubar_destroy(TMenuBar *self);
void tmenubar_draw(TMenuBar *self);
TRect tmenubar_get_item_rect(TMenuBar *self, TMenuItem *item);

/* TMenuBox - vertical drop-down menu box */
struct TMenuBox {
    TMenuView menuview;
};

void tmenubox_init(TMenuBox *self, TRect bounds, TMenu *aMenu, TMenuView *aParentMenu);
void tmenubox_destroy(TMenuBox *self);
void tmenubox_draw(TMenuBox *self);
TRect tmenubox_get_item_rect(TMenuBox *self, TMenuItem *item);

/* Frame characters for TMenuBox */
extern const char tmenubox_frameChars[];

/* TMenuPopup - popup context menu (owns its TMenu) */
struct TMenuPopup {
    TMenuBox menubox;
};

void tmenupopup_init(TMenuPopup *self, TRect bounds, TMenu *aMenu, TMenuView *aParentMenu);
void tmenupopup_destroy(TMenuPopup *self);
ushort tmenupopup_execute(TMenuPopup *self);
void tmenupopup_handle_event(TMenuPopup *self, TEvent *event);

#endif /* TVISION_MENUS_H */
