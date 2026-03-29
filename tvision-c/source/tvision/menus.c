/*------------------------------------------------------------*/
/* filename -       menus.c                                   */
/*                                                            */
/* function(s)                                                */
/*            TMenuItem, TMenu, TMenuView member functions    */
/*------------------------------------------------------------*/

#include <tvision/menus.h>
#include <tvision/ttext.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

/* Forward: tgroup_exec_view from views.c */
extern ushort tgroup_exec_view_fn(TGroup *self, TView *p,
                                   ushort (*executeFn)(TView *));

/* ---- Utility functions ---- */

/* altCodes for scan code -> character mapping */
static const char altCodes1[] =
    "QWERTYUIOP\0\0\0\0ASDFGHJKL\0\0\0\0\0ZXCVBNM";
static const char altCodes2[] = "1234567890-=";
static const char altSpaceChar = '\xF0'; /* '≡' in CP437 */

/* hotKeyStr: extract text between ~ delimiters in a name */
static TStringView hotkey_str(const char *name)
{
    const char *begin;
    const char *end;
    size_t len;
    if (name == NULL)
        return tv_svn(NULL, 0);
    len = strlen(name);
    begin = (const char *)memchr(name, '~', len);
    if (begin == NULL)
        return tv_svn(NULL, 0);
    begin += 1; /* Skip the '~' */
    end = (const char *)memchr(begin, '~', (size_t)(name + len - begin));
    if (end == NULL)
        end = name + len;
    return tv_svn(begin, (size_t)(end - begin));
}

/* getAltCharStr: get the character from an Alt+key event */
static TStringView get_alt_char_str(const KeyDownEvent *keyDown)
{
    /* If Alt+Key event contains text, return it */
    if ((keyDown->controlKeyState & kbAltShift) != 0 &&
        keyDown->textLength > 0)
        return tv_svn(keyDown->text, keyDown->textLength);

    /* Otherwise map scan code to character */
    if (keyDown->charScan.charCode == 0) {
        ushort scanCode = keyDown->charScan.scanCode;
        const char *ch = NULL;

        if (keyDown->keyCode == kbAltSpace)
            ch = &altSpaceChar;
        else if (scanCode >= 0x10 && scanCode <= 0x32)
            ch = &altCodes1[scanCode - 0x10];
        else if (scanCode >= 0x78 && scanCode <= 0x83)
            ch = &altCodes2[scanCode - 0x78];

        if (ch != NULL && *ch != '\0')
            return tv_svn(ch, 1);
    }
    return tv_svn(NULL, 0);
}

/* ---- TMenuItem ---- */

static char *new_str(const char *s)
{
    if (s == NULL)
        return NULL;
    size_t len = strlen(s);
    char *result = (char *)malloc(len + 1);
    if (result != NULL) {
        memcpy(result, s, len + 1);
    }
    return result;
}

TMenuItem *tmenuitem_create(const char *name, ushort command, ushort keyCode,
                            ushort helpCtx, const char *param)
{
    TMenuItem *item = (TMenuItem *)calloc(1, sizeof(TMenuItem));
    if (item == NULL) return NULL;
    item->name = new_str(name);
    item->command = command;
    item->keyCode = keyCode;
    item->helpCtx = helpCtx;
    item->param = (param != NULL) ? new_str(param) : NULL;
    item->disabled = False;
    item->next = NULL;
    return item;
}

TMenuItem *tmenuitem_create_submenu(const char *name, ushort keyCode,
                                     ushort helpCtx, TMenu *subMenu)
{
    TMenuItem *item = (TMenuItem *)calloc(1, sizeof(TMenuItem));
    if (item == NULL) return NULL;
    item->name = new_str(name);
    item->command = 0; /* 0 means submenu */
    item->keyCode = keyCode;
    item->helpCtx = helpCtx;
    item->subMenu = subMenu;
    item->disabled = False;
    item->next = NULL;
    return item;
}

TMenuItem *tmenuitem_chain(TMenuItem *a, TMenuItem *b)
{
    if (a == NULL) return b;
    TMenuItem *p = a;
    while (p->next != NULL)
        p = p->next;
    p->next = b;
    return a;
}

void tmenuitem_destroy(TMenuItem *item)
{
    while (item != NULL) {
        TMenuItem *next = item->next;
        free((char *)item->name);
        if (item->command == 0) {
            if (item->subMenu != NULL)
                tmenu_destroy(item->subMenu);
        } else {
            free((char *)item->param);
        }
        free(item);
        item = next;
    }
}

/* ---- TMenu ---- */

TMenu *tmenu_create(TMenuItem *items)
{
    TMenu *menu = (TMenu *)calloc(1, sizeof(TMenu));
    if (menu == NULL) return NULL;
    menu->items = items;
    menu->deflt = items;
    return menu;
}

void tmenu_destroy(TMenu *menu)
{
    if (menu == NULL) return;
    tmenuitem_destroy(menu->items);
    free(menu);
}

/* ---- TMenuView ---- */

/* TMenuView vtable */
static void tmenuview_handle_event_impl(TView *self, TEvent *event);

static TViewVTable tmenuview_vtable_data;
static Boolean tmenuview_vtable_ready = False;

static void tmenuview_ensure_vtable(void)
{
    if (!tmenuview_vtable_ready)
    {
        TView tmp;
        tview_init(&tmp, tv_rect(0,0,1,1));
        memcpy(&tmenuview_vtable_data, tmp.base.vtable, sizeof(TViewVTable));
        tmenuview_vtable_data.base.destroy = (void (*)(TObject *))tmenuview_destroy;
        tmenuview_vtable_data.handleEvent = tmenuview_handle_event_impl;
        tmenuview_vtable_ready = True;
    }
}

/* TMenuBar vtable */
static void tmenubar_draw_impl(TView *self)
{
    tmenubar_draw((TMenuBar *)self);
}
static void tmenubar_handle_event_dispatch(TView *self, TEvent *event)
{
    tmenuview_handle_event((TMenuView *)self, event);
}

TViewVTable tmenubar_vtable_data;
static Boolean tmenubar_vtable_ready = False;

void tmenubar_ensure_vtable(void)
{
    if (!tmenubar_vtable_ready)
    {
        TView tmp;
        tview_init(&tmp, tv_rect(0,0,1,1));
        memcpy(&tmenubar_vtable_data, tmp.base.vtable, sizeof(TViewVTable));
        tmenubar_vtable_data.base.destroy = (void (*)(TObject *))tmenubar_destroy;
        tmenubar_vtable_data.handleEvent = tmenubar_handle_event_dispatch;
        tmenubar_vtable_data.draw = tmenubar_draw_impl;
        tmenubar_vtable_ready = True;
    }
}

/* cpMenuView: maps menu-level indices to application-level palette indices.
 * Matches C++ cpMenuView = "\x02\x03\x04\x05\x06\x07" */
static const uchar cpMenuView[] = { 0x02, 0x03, 0x04, 0x05, 0x06, 0x07 };

void tmenuview_init(TMenuView *self, TRect bounds, TMenu *aMenu, TMenuView *aParent)
{
    tview_init(&self->view, bounds);
    tmenuview_ensure_vtable();
    self->view.base.vtable = (const TObjectVTable *)&tmenuview_vtable_data;
    self->view.palette = cpMenuView;
    self->view.paletteLen = sizeof(cpMenuView);
    self->menu = aMenu;
    self->parentMenu = aParent;
    self->current = NULL;
    self->view.eventMask |= evBroadcast;
}

void tmenuview_destroy(TMenuView *self)
{
    /* Note: menu is owned externally in our C implementation */
    (void)self;
}

/* findItem: find a menu item whose shortcut matches the given string (case-insensitive) */
static TMenuItem *menuview_find_item(TMenuView *self, TStringView ch)
{
    TMenuItem *p = self->menu->items;
    while (p != NULL) {
        TStringView shortcut = hotkey_str(p->name);
        if (!p->disabled &&
            shortcut.str != NULL && shortcut.len > 0 &&
            ttext_equals_ignore_case(ch, shortcut))
            return p;
        p = p->next;
    }
    return NULL;
}

/* findAltShortcut: find a menu item matching an Alt+key event */
static TMenuItem *menuview_find_alt_shortcut(TMenuView *self, const KeyDownEvent *keyDown)
{
    TMenuItem *p = NULL;
    /* First try text from the event */
    TStringView text = get_alt_char_str(keyDown);
    if (text.str != NULL && text.len > 0) {
        p = menuview_find_item(self, text);
    }
    /* If no match and there's a keyCode-derived character, try that */
    if (p == NULL) {
        /* getAltChar: derive character from keyCode */
        ushort keyCode = keyDown->keyCode;
        TStringView altCharFromCode = tv_svn(NULL, 0);
        KeyDownEvent fakeKd;
        memset(&fakeKd, 0, sizeof(fakeKd));
        fakeKd.keyCode = keyCode;
        altCharFromCode = get_alt_char_str(&fakeKd);
        if (altCharFromCode.str != NULL && altCharFromCode.len > 0)
            p = menuview_find_item(self, altCharFromCode);
    }
    return p;
}

/* findHotKey: find a menu item with matching keyCode (recursive into submenus) */
static TMenuItem *menuview_find_hot_key(TMenuItem *p, ushort keyCode)
{
    while (p != NULL) {
        if (p->name != NULL) {
            if (p->command == 0) {
                /* Submenu */
                if (p->subMenu != NULL) {
                    TMenuItem *found = menuview_find_hot_key(p->subMenu->items, keyCode);
                    if (found != NULL)
                        return found;
                }
            } else {
                if (!p->disabled && p->keyCode != kbNoKey && p->keyCode == keyCode)
                    return p;
            }
        }
        p = p->next;
    }
    return NULL;
}

/* Helper: get item rect dispatching to the right type */
static TRect menuview_get_item_rect(TMenuView *self, TMenuItem *item)
{
    if (self->view.size.y == 1)
        return tmenubar_get_item_rect((TMenuBar *)self, item);
    else
        return tmenubox_get_item_rect((TMenuBox *)self, item);
}

/* trackMouse: find which menu item the mouse is over and set current */
static void menuview_track_mouse(TMenuView *self, TEvent *e, Boolean *mouseActive)
{
    TPoint mouse = tview_make_local(&self->view, e->mouse.where);
    TMenuItem *p;
    for (p = self->menu->items; p != NULL; p = p->next) {
        TRect r = menuview_get_item_rect(self, p);
        if (mouse.x >= r.a.x && mouse.x < r.b.x &&
            mouse.y >= r.a.y && mouse.y < r.b.y) {
            self->current = p;
            *mouseActive = True;
            return;
        }
    }
}

/* mouseInOwner: check if mouse is within the parent menu's current item */
static Boolean menuview_mouse_in_owner(TMenuView *self, TEvent *e)
{
    if (self->parentMenu == NULL || self->parentMenu->current == NULL)
        return False;
    TPoint mouse = tview_make_local(&self->parentMenu->view, e->mouse.where);
    TRect r = menuview_get_item_rect(self->parentMenu, self->parentMenu->current);
    return (Boolean)(mouse.x >= r.a.x && mouse.x < r.b.x &&
                     mouse.y >= r.a.y && mouse.y < r.b.y);
}

/* mouseInMenus: check if mouse is within any parent menu */
static Boolean menuview_mouse_in_menus(TMenuView *self, TEvent *e)
{
    TMenuView *p = self->parentMenu;
    while (p != NULL && !tview_mouse_in_view(&p->view, e->mouse.where))
        p = p->parentMenu;
    return (Boolean)(p != NULL);
}

/* Wrapper for tmenuview_execute to match ushort (*)(TView *) signature */
static ushort tmenuview_execute_wrapper(TView *self)
{
    return tmenuview_execute((TMenuView *)self);
}

/* putEvent through the owner's vtable (like C++ TView::putEvent).
 * In C++, putEvent is virtual: TView::putEvent delegates to owner->putEvent(),
 * and TProgram::putEvent writes to TProgram::pending. Calling tgroup_put_event()
 * directly writes to TGroup::pendingEvent, which TProgram::getEvent never reads.
 * This helper ensures the event reaches the correct pending slot. */
static void menuview_put_event(TView *owner, TEvent *event)
{
    if (owner != NULL) {
        const TViewVTable *vt = (const TViewVTable *)owner->base.vtable;
        if (vt && vt->putEvent)
            vt->putEvent(owner, event);
    }
}

/* Menu action enum */
enum { doNothing = 0, doSelect = 1, doReturn = 2 };

/* execute: modal loop for menu selection */
ushort tmenuview_execute(TMenuView *self)
{
    Boolean autoSelect = False;
    Boolean mouseActive = False;
    int action;
    ushort result = 0;
    TMenuItem *itemShown = NULL;
    TEvent e;
    self->current = self->menu->deflt;

    do {
        action = doNothing;

        /* getEvent from owner */
        if (self->view.owner != NULL) {
            TGroup *grp = (TGroup *)self->view.owner;
            const TGroupVTable *gvt = (const TGroupVTable *)grp->view.base.vtable;
            if (gvt && gvt->base.getEvent)
                gvt->base.getEvent((TView *)grp, &e);
            else {
                e.what = evNothing;
            }
        } else {
            e.what = evNothing;
        }

        switch (e.what) {
        case evMouseDown:
            if (tview_mouse_in_view(&self->view, e.mouse.where) ||
                menuview_mouse_in_owner(self, &e)) {
                menuview_track_mouse(self, &e, &mouseActive);
                if (self->view.size.y == 1)
                    autoSelect = True;
                else if (menuview_mouse_in_owner(self, &e))
                    action = doReturn;
            } else {
                action = doReturn;
            }
            break;
        case evMouseUp:
            menuview_track_mouse(self, &e, &mouseActive);
            if (menuview_mouse_in_owner(self, &e))
                self->current = self->menu->deflt;
            else if (self->current != NULL && self->current->name != NULL)
                action = doSelect;
            else if (mouseActive && !tview_mouse_in_view(&self->view, e.mouse.where))
                action = doReturn;
            else if (self->view.size.y != 1) {
                self->current = self->menu->deflt;
                if (self->current == NULL)
                    self->current = self->menu->items;
                action = doNothing;
            }
            break;
        case evMouseMove:
            if (e.mouse.buttons != 0) {
                menuview_track_mouse(self, &e, &mouseActive);
                if (!(tview_mouse_in_view(&self->view, e.mouse.where) ||
                      menuview_mouse_in_owner(self, &e)) &&
                    menuview_mouse_in_menus(self, &e))
                    action = doReturn;
                else if (self->view.size.y == 1 && mouseActive)
                    autoSelect = True;
            }
            break;
        case evKeyDown: {
            ushort kc = e.keyDown.keyCode;
            switch (kc) {
            case kbUp:
            case kbDown:
                if (self->view.size.y != 1) {
                    /* trackKey(findNext) - C++ faithful implementation */
                    Boolean findNext = (Boolean)(kc == kbDown);
                    if (self->current == NULL) {
                        self->current = self->menu->items;
                        if (!findNext) {
                            /* prevItem: wrap to last */
                            TMenuItem *pp = (self->current == self->menu->items) ? NULL : self->current;
                            do {
                                if (self->current->next != NULL)
                                    self->current = self->current->next;
                                else
                                    self->current = self->menu->items;
                            } while (self->current->next != pp);
                        }
                        if (self->current->name != NULL)
                            break; /* already on a named item, done */
                    }
                    /* Advance in the chosen direction, skipping nameless items */
                    do {
                        if (findNext) {
                            /* nextItem */
                            if (self->current->next != NULL)
                                self->current = self->current->next;
                            else
                                self->current = self->menu->items;
                        } else {
                            /* prevItem */
                            TMenuItem *pp = (self->current == self->menu->items) ? NULL : self->current;
                            do {
                                if (self->current->next != NULL)
                                    self->current = self->current->next;
                                else
                                    self->current = self->menu->items;
                            } while (self->current->next != pp);
                        }
                    } while (self->current->name == NULL);
                } else if (kc == kbDown)
                    autoSelect = True;
                break;
            case kbLeft:
            case kbRight:
                if (self->view.size.y == 1) {
                    /* trackKey for menu bar: Left/Right navigation */
                    if (kc == kbRight) {
                        /* nextItem: advance, wrap at end */
                        if (self->current != NULL && self->current->next != NULL)
                            self->current = self->current->next;
                        else
                            self->current = self->menu->items;
                        /* Skip items without names (separators) */
                        while (self->current != NULL && self->current->name == NULL) {
                            if (self->current->next != NULL)
                                self->current = self->current->next;
                            else
                                self->current = self->menu->items;
                        }
                    } else {
                        /* prevItem: go to previous item, wrap at beginning */
                        if (self->current == NULL)
                            self->current = self->menu->items;
                        TMenuItem *target = self->current;
                        /* If current is the first item, wrap means target is NULL
                         * (prevItem stops when current->next == p where p was set
                         * to NULL when current was the first item). */
                        TMenuItem *p = (target == self->menu->items) ? NULL : target;
                        /* Advance until current->next == p */
                        do {
                            if (self->current->next != NULL)
                                self->current = self->current->next;
                            else
                                self->current = self->menu->items;
                        } while (self->current->next != p);
                        /* Skip items without names (separators) */
                        while (self->current != NULL && self->current->name == NULL) {
                            p = (self->current == self->menu->items) ? NULL : self->current;
                            do {
                                if (self->current->next != NULL)
                                    self->current = self->current->next;
                                else
                                    self->current = self->menu->items;
                            } while (self->current->next != p);
                        }
                    }
                } else if (self->parentMenu != NULL)
                    action = doReturn;
                break;
            case kbEnter:
                if (self->view.size.y == 1)
                    autoSelect = True;
                action = doSelect;
                break;
            case kbEsc:
                action = doReturn;
                /* C++ clearEvent: clear the event when closing from the
                 * top-level menu bar (parentMenu == NULL) or from a non-bar
                 * parent (parentMenu->size.y != 1). This prevents Esc from
                 * being pushed back to the parent when it shouldn't be. */
                if (self->parentMenu == NULL || self->parentMenu->view.size.y != 1) {
                    e.what = evNothing;
                    e.message.infoPtr = self;
                }
                break;
            default: {
                /* Try Alt shortcut matching */
                TMenuView *target = self;
                TStringView altStr = get_alt_char_str(&e.keyDown);
                TMenuItem *p = NULL;

                if (altStr.str != NULL && altStr.len > 0) {
                    /* Go to top menu for alt shortcuts */
                    TMenuView *top = self;
                    while (top->parentMenu != NULL)
                        top = top->parentMenu;
                    target = top;
                    p = menuview_find_alt_shortcut(target, &e.keyDown);
                } else {
                    /* Try matching just the text */
                    TStringView text = keydown_get_text(&e.keyDown);
                    if (text.str != NULL && text.len > 0)
                        p = menuview_find_item(self, text);
                }

                if (p == NULL) {
                    /* Check hotkeys */
                    TMenuView *top = self;
                    while (top->parentMenu != NULL)
                        top = top->parentMenu;
                    TMenuItem *hp = menuview_find_hot_key(top->menu->items, e.keyDown.keyCode);
                    if (hp != NULL && hp->command != 0) {
                        result = hp->command;
                        action = doReturn;
                    }
                } else if (target == self) {
                    if (self->view.size.y == 1)
                        autoSelect = True;
                    action = doSelect;
                    self->current = p;
                } else if (self->parentMenu != target ||
                           self->parentMenu->current != p)
                    action = doReturn;
                break;
            }
            }
            break;
        }
        case evCommand:
            if (e.message.command == 3 /* cmMenu */) {
                autoSelect = False;
                if (self->parentMenu != NULL)
                    action = doReturn;
            } else
                action = doReturn;
            break;
        default:
            break;
        }

        if (itemShown != self->current)
        {
            itemShown = self->current;
            tview_draw_view(&self->view);
        }

        if ((action == doSelect || (action == doNothing && autoSelect)) &&
            self->current != NULL &&
            self->current->name != NULL) {
            if (self->current->command == 0 && !self->current->disabled) {
                /* Open submenu */
                if ((e.what & (evMouseDown | evMouseMove)) != 0) {
                    menuview_put_event(self->view.owner, &e);
                }
                /* Calculate submenu bounds using getItemRect */
                TRect r;
                if (self->view.size.y == 1)
                    r = tmenubar_get_item_rect((TMenuBar *)self, self->current);
                else
                    r = tmenubox_get_item_rect((TMenuBox *)self, self->current);
                r.a.x = r.a.x + self->view.origin.x;
                r.a.y = r.b.y + self->view.origin.y;
                r.b = ((TGroup *)self->view.owner)->view.size;
                if (self->view.size.y == 1)
                    r.a.x--;
                /* Create a TMenuBox for the submenu */
                TMenuBox *box = (TMenuBox *)calloc(1, sizeof(TMenuBox));
                tmenubox_init(box, r, self->current->subMenu, self);
                /* Execute it via owner's execView */
                if (self->view.owner != NULL) {
                    TGroup *ownerGrp = (TGroup *)self->view.owner;
                    result = tgroup_exec_view_fn(ownerGrp,
                                                 (TView *)box,
                                                 tmenuview_execute_wrapper);
                }
                tmenubox_destroy(box);
                free(box);
                self->menu->deflt = self->current;
                /* If the submenu returned 0 (no selection) and the event
                 * was a mouse event, clear it to prevent infinite re-push.
                 * In C++, the real terminal delivers evMouseUp which breaks
                 * the cycle. With ncurses CLICKED, there's no separate release,
                 * so we must stop the re-dispatch here. */
                if (result == 0 && (e.what & evMouse) != 0) {
                    e.what = evNothing;
                    autoSelect = False;
                }
            } else if (action == doSelect)
                result = self->current->command;
        }

        if (result != 0) {
            action = doReturn;
            e.what = evNothing;
            e.message.infoPtr = self;
        } else
            result = 0;

    } while (action != doReturn);

    if (e.what != evNothing &&
        (self->parentMenu != NULL || e.what == evCommand)) {
        /* Don't push back mouse events that are on the parent menu bar.
         * In C++, the real terminal delivers evMouseUp which breaks the
         * cycle. With ncurses KEY_MOUSE (CLICKED = instant press+release),
         * there's no separate release, so pushing back the mouseDown
         * creates an infinite loop. */
        if ((e.what & evMouse) != 0 && self->parentMenu != NULL &&
            menuview_mouse_in_owner(self, &e)) {
            /* Mouse is on parent — don't push back */
        } else {
            menuview_put_event(self->view.owner, &e);
        }
    }

    if (self->current != NULL) {
        self->menu->deflt = self->current;
        self->current = NULL;
        tview_draw_view(&self->view);
    }
    return result;
}

/* do_a_select: trigger modal menu execution */
static void menuview_do_a_select(TMenuView *self, TEvent *event)
{
    /* Push the triggering event back */
    menuview_put_event(self->view.owner, event);

    /* Execute the menu view modally */
    ushort command = 0;
    if (self->view.owner != NULL) {
        TGroup *ownerGrp = (TGroup *)self->view.owner;
        command = tgroup_exec_view_fn(ownerGrp, (TView *)self,
                                         tmenuview_execute_wrapper);
    }

    if (command != 0) {
        event->what = evCommand;
        event->message.command = command;
        event->message.infoPtr = NULL;
        menuview_put_event(self->view.owner, event);
    }
    event->what = evNothing;
    event->message.infoPtr = self;
}

void tmenuview_handle_event(TMenuView *self, TEvent *event)
{
    if (self->menu == NULL)
        return;

    switch (event->what) {
    case evMouseDown:
        menuview_do_a_select(self, event);
        break;
    case evKeyDown:
        if (menuview_find_alt_shortcut(self, &event->keyDown) != NULL) {
            menuview_do_a_select(self, event);
        } else {
            /* Check hotkeys */
            TMenuItem *p = menuview_find_hot_key(self->menu->items, event->keyDown.keyCode);
            if (p != NULL && p->command != 0) {
                event->what = evCommand;
                event->message.command = p->command;
                event->message.infoPtr = NULL;
                menuview_put_event(self->view.owner, event);
                event->what = evNothing;
                event->message.infoPtr = self;
            }
        }
        break;
    case evCommand:
        if (event->message.command == 3 /* cmMenu */)
            menuview_do_a_select(self, event);
        break;
    default:
        break;
    }
}

static void tmenuview_handle_event_impl(TView *self, TEvent *event)
{
    tmenuview_handle_event((TMenuView *)self, event);
}

/* select: make this menu view the current one in its owner group,
   then trigger normal TView::select logic. */
void tmenuview_select(TMenuView *self)
{
    if ((self->view.options & ofSelectable) != 0 && self->view.owner != NULL) {
        TGroup *grp = (TGroup *)self->view.owner;
        grp->current = (TView *)self;
    }
}
