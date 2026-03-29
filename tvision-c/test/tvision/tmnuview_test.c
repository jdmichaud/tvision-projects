/*
 * tmnuview_test.c - Tests for TMenuView
 */
#include "test.h"
#include "test_charops.h"
#include <tvision/tv.h>

enum {
    cmNoItemChosen = 0,
    cmMenuItemChosen = 1000,
    cmWrongItemChosen = 2000
};

/* Event helper functions */
static TEvent keyDownEvText(ushort keyCode, ushort controlKeyState,
                            const char *text, size_t textLen)
{
    TEvent ev;
    memset(&ev, 0, sizeof(ev));
    ev.what = evKeyDown;
    ev.keyDown.keyCode = keyCode;
    ev.keyDown.controlKeyState = controlKeyState;
    if (text != NULL && textLen > 0) {
        size_t n = textLen < sizeof(ev.keyDown.text) ? textLen : sizeof(ev.keyDown.text);
        memcpy(ev.keyDown.text, text, n);
        ev.keyDown.textLength = (uchar)n;
    }
    return ev;
}

static TEvent keyDownEv(ushort keyCode, ushort controlKeyState)
{
    return keyDownEvText(keyCode, controlKeyState, NULL, 0);
}

static TEvent messageEv(ushort what, ushort command)
{
    TEvent ev;
    memset(&ev, 0, sizeof(ev));
    ev.what = what;
    ev.message.command = command;
    ev.message.infoPtr = NULL;
    return ev;
}

/*
 * TestGroup: a TGroup that feeds events from a queue.
 * When the queue is empty, it generates a cmNoItemChosen command event
 * to force the menu to exit.
 */
#define MAX_TEST_EVENTS 16

typedef struct {
    TGroup group;
    TEvent eventQueue[MAX_TEST_EVENTS];
    int eventHead;
    int eventTail;
    int eventCount;
} TestGroup;

static void test_group_get_event(TView *self, TEvent *event);
static void test_group_put_event(TView *self, TEvent *event);

static const TGroupVTable test_group_vtable = {
    {
        { (void (*)(TObject *))tgroup_destroy },
        (void (*)(TView *, TEvent *))tgroup_handle_event,
        (void (*)(TView *))tgroup_draw,
        (void (*)(TView *, ushort, Boolean))tgroup_set_state,
        tview_map_color,
        NULL, NULL, NULL, NULL,
        test_group_get_event,
        test_group_put_event,
        NULL,
        NULL
    },
    tgroup_get_buffer,
    tgroup_release_buffer
};

static void test_group_get_event(TView *self, TEvent *event)
{
    TestGroup *tg = (TestGroup *)self;
    /* Check pending event first */
    if (tg->group.hasPendingEvent) {
        *event = tg->group.pendingEvent;
        tg->group.hasPendingEvent = False;
        memset(&tg->group.pendingEvent, 0, sizeof(tg->group.pendingEvent));
        return;
    }
    if (tg->eventCount > 0) {
        *event = tg->eventQueue[tg->eventHead];
        tg->eventHead = (tg->eventHead + 1) % MAX_TEST_EVENTS;
        tg->eventCount--;
    } else {
        /* Force menu to exit */
        *event = messageEv(evCommand, cmNoItemChosen);
    }
}

static void test_group_put_event(TView *self, TEvent *event)
{
    TestGroup *tg = (TestGroup *)self;
    /* Use the pending event mechanism */
    tg->group.pendingEvent = *event;
    tg->group.hasPendingEvent = True;
}

static void test_group_init(TestGroup *tg)
{
    tgroup_init(&tg->group, tv_rect(0, 0, 0, 0));
    tg->group.view.base.vtable = (const TObjectVTable *)&test_group_vtable;
    tg->eventHead = 0;
    tg->eventTail = 0;
    tg->eventCount = 0;
}

static void test_group_push_event(TestGroup *tg, TEvent ev)
{
    if (tg->eventCount < MAX_TEST_EVENTS) {
        tg->eventQueue[tg->eventTail] = ev;
        tg->eventTail = (tg->eventTail + 1) % MAX_TEST_EVENTS;
        tg->eventCount++;
    }
}

/* Helper: run one menu test case.
 * Creates a menuView with the given menu, inserts it into a TestGroup
 * with the given events, calls select(), then getEvent+handleEvent,
 * then checks the resulting event.
 */
static void run_menu_test(TMenu *menu, TestGroup *group,
                          ushort expectedCommand, const char *label)
{
    TMenuView *menuView = (TMenuView *)calloc(1, sizeof(TMenuView));
    if (menuView == NULL) {
        fprintf(stderr, "  FAIL: %s: calloc failed\n", label);
        _current_test_failed = 1;
        return;
    }
    tmenuview_init(menuView, tv_rect(0, 0, 0, 0), menu, NULL);
    menuView->view.options |= ofPreProcess;

    tgroup_insert(&group->group, (TView *)menuView);
    tmenuview_select(menuView);

    TEvent inputEvent;
    memset(&inputEvent, 0, sizeof(inputEvent));
    test_group_get_event((TView *)group, &inputEvent);
    tgroup_handle_event(&group->group, &inputEvent);

    TEvent resultEvent;
    memset(&resultEvent, 0, sizeof(resultEvent));
    test_group_get_event((TView *)group, &resultEvent);

    if (resultEvent.what != evCommand || resultEvent.message.command != expectedCommand) {
        fprintf(stderr, "  FAIL: %s: expected evCommand/%u, got what=%u/cmd=%u\n",
                label, expectedCommand, resultEvent.what, resultEvent.message.command);
        _current_test_failed = 1;
    }

    /* Cleanup: detach menuView from group before destroying */
    menuView->view.owner = NULL;
    menuView->view.next = NULL;
    group->group.last = NULL;
    group->group.current = NULL;
    tmenuview_destroy(menuView);
    free(menuView);
}

TEST(TMenuView, ShouldSelectMenuItemOnKeyPress)
{
    test_charops_init();

    /* Test case 0: ~F~ile with Alt+F */
    {
        TMenuItem *item = tmenuitem_create("~F~ile", cmMenuItemChosen, kbNoKey, 0, NULL);
        TMenu *menu = tmenu_create(item);
        TestGroup *group = (TestGroup *)calloc(1, sizeof(TestGroup));
        test_group_init(group);
        test_group_push_event(group, keyDownEv(kbAltF, kbLeftAlt));
        run_menu_test(menu, group, cmMenuItemChosen, "case 0: ~F~ile with Alt+F");
        tmenu_destroy(menu);
        tgroup_destroy(&group->group);
        free(group);
    }

    /* Test case 1: File with hotkey kbAltF */
    {
        TMenuItem *item = tmenuitem_create("File", cmMenuItemChosen, kbAltF, 0, NULL);
        TMenu *menu = tmenu_create(item);
        TestGroup *group = (TestGroup *)calloc(1, sizeof(TestGroup));
        test_group_init(group);
        test_group_push_event(group, keyDownEv(kbAltF, kbLeftAlt));
        run_menu_test(menu, group, cmMenuItemChosen, "case 1: File with hotkey kbAltF");
        tmenu_destroy(menu);
        tgroup_destroy(&group->group);
        free(group);
    }

    /* Test case 2: Cyrillic ~\xD0\xA4~\xD0\xB0\xD0\xB9\xD0\xBB (~Ф~айл) with lowercase ф */
    {
        TMenuItem *item = tmenuitem_create("~\xD0\xA4~\xD0\xB0\xD0\xB9\xD0\xBB",
                                           cmMenuItemChosen, kbNoKey, 0, NULL);
        TMenu *menu = tmenu_create(item);
        TestGroup *group = (TestGroup *)calloc(1, sizeof(TestGroup));
        test_group_init(group);
        test_group_push_event(group, keyDownEvText(kbNoKey, kbLeftAlt, "\xD1\x84", 2));
        run_menu_test(menu, group, cmMenuItemChosen, "case 2: ~Ф~айл with lowercase ф");
        tmenu_destroy(menu);
        tgroup_destroy(&group->group);
        free(group);
    }

    /* Test case 3: Cyrillic ~Ф~айл with uppercase Ф */
    {
        TMenuItem *item = tmenuitem_create("~\xD0\xA4~\xD0\xB0\xD0\xB9\xD0\xBB",
                                           cmMenuItemChosen, kbNoKey, 0, NULL);
        TMenu *menu = tmenu_create(item);
        TestGroup *group = (TestGroup *)calloc(1, sizeof(TestGroup));
        test_group_init(group);
        test_group_push_event(group, keyDownEvText(kbNoKey, kbLeftAlt, "\xD0\xA4", 2));
        run_menu_test(menu, group, cmMenuItemChosen, "case 3: ~Ф~айл with uppercase Ф");
        tmenu_destroy(menu);
        tgroup_destroy(&group->group);
        free(group);
    }

    /* Test case 4: Two items: ~F~ile (wrong) + ~Ф~айл (correct) with Alt+F + text "Ф"
     * Text should take priority: Ф matches ~Ф~айл */
    {
        TMenuItem *item1 = tmenuitem_create("~F~ile", cmWrongItemChosen, kbNoKey, 0, NULL);
        TMenuItem *item2 = tmenuitem_create("~\xD0\xA4~\xD0\xB0\xD0\xB9\xD0\xBB",
                                            cmMenuItemChosen, kbNoKey, 0, NULL);
        tmenuitem_chain(item1, item2);
        TMenu *menu = tmenu_create(item1);
        TestGroup *group = (TestGroup *)calloc(1, sizeof(TestGroup));
        test_group_init(group);
        test_group_push_event(group, keyDownEvText(kbAltF, kbLeftAlt, "\xD0\xA4", 2));
        run_menu_test(menu, group, cmMenuItemChosen, "case 4: ~F~ile + ~Ф~айл with Alt+F+Ф");
        tmenu_destroy(menu);
        tgroup_destroy(&group->group);
        free(group);
    }

    /* Test case 5: Two items reversed: ~Ф~айл (correct) + ~F~ile (wrong) with Alt+F + text "Ф" */
    {
        TMenuItem *item1 = tmenuitem_create("~\xD0\xA4~\xD0\xB0\xD0\xB9\xD0\xBB",
                                            cmMenuItemChosen, kbNoKey, 0, NULL);
        TMenuItem *item2 = tmenuitem_create("~F~ile", cmWrongItemChosen, kbNoKey, 0, NULL);
        tmenuitem_chain(item1, item2);
        TMenu *menu = tmenu_create(item1);
        TestGroup *group = (TestGroup *)calloc(1, sizeof(TestGroup));
        test_group_init(group);
        test_group_push_event(group, keyDownEvText(kbAltF, kbLeftAlt, "\xD0\xA4", 2));
        run_menu_test(menu, group, cmMenuItemChosen, "case 5: ~Ф~айл + ~F~ile with Alt+F+Ф");
        tmenu_destroy(menu);
        tgroup_destroy(&group->group);
        free(group);
    }

    /* Test case 6: Submenu ~Ф~айл with sub-item В~ы~ход
     * First event opens the submenu via Alt+F+Ф, second event matches ~ы~ with text "Ы" */
    {
        TMenuItem *subItem = tmenuitem_create("\xD0\x92~\xD1\x8B~\xD1\x85\xD0\xBE\xD0\xB4",
                                              cmMenuItemChosen, kbNoKey, 0, NULL);
        TMenu *subMenu = tmenu_create(subItem);
        TMenuItem *mainItem = tmenuitem_create_submenu(
            "~\xD0\xA4~\xD0\xB0\xD0\xB9\xD0\xBB", 0, 0, subMenu);
        TMenu *menu = tmenu_create(mainItem);
        TestGroup *group = (TestGroup *)calloc(1, sizeof(TestGroup));
        test_group_init(group);
        test_group_push_event(group, keyDownEvText(kbAltF, kbLeftAlt, "\xD0\xA4", 2));
        /* In the submenu, press ы (uppercase Ы) */
        test_group_push_event(group, keyDownEvText(kbNoKey, 0x0000, "\xD0\xAB", 2));
        run_menu_test(menu, group, cmMenuItemChosen, "case 6: submenu ~Ф~айл + В~ы~ход");
        tmenu_destroy(menu);
        tgroup_destroy(&group->group);
        free(group);
    }

    /* Test case 7: ~\xF0~ (CP437 space char) with Alt+Space */
    {
        TMenuItem *item = tmenuitem_create("~\xF0~", cmMenuItemChosen, kbNoKey, 0, NULL);
        TMenu *menu = tmenu_create(item);
        TestGroup *group = (TestGroup *)calloc(1, sizeof(TestGroup));
        test_group_init(group);
        test_group_push_event(group, keyDownEv(kbAltSpace, kbLeftAlt));
        run_menu_test(menu, group, cmMenuItemChosen, "case 7: ~\\xF0~ with Alt+Space");
        tmenu_destroy(menu);
        tgroup_destroy(&group->group);
        free(group);
    }

    /* Test case 8: ~≡~ (UTF-8: \xE2\x89\xA1) with Alt+Space
     * kbAltSpace maps to \xF0 in CP437 which is ≡ in UTF-8 */
    {
        TMenuItem *item = tmenuitem_create("~\xE2\x89\xA1~", cmMenuItemChosen, kbNoKey, 0, NULL);
        TMenu *menu = tmenu_create(item);
        TestGroup *group = (TestGroup *)calloc(1, sizeof(TestGroup));
        test_group_init(group);
        test_group_push_event(group, keyDownEv(kbAltSpace, kbLeftAlt));
        run_menu_test(menu, group, cmMenuItemChosen, "case 8: ~≡~ with Alt+Space");
        tmenu_destroy(menu);
        tgroup_destroy(&group->group);
        free(group);
    }
}

TEST(TMenuView, ShouldNotSelectMenuItemOnKeyPress)
{
    test_charops_init();

    /* Submenu test: ~F~ile submenu with Exit (no shortcut).
       Alt+F opens submenu, then a keydown with no text should not match. */
    {
        /* Create submenu with "Exit" (no shortcut) */
        TMenuItem *subItem = tmenuitem_create("Exit", cmMenuItemChosen, kbNoKey, 0, NULL);
        TMenu *subMenu = tmenu_create(subItem);

        /* Create main menu with ~F~ile submenu */
        TMenuItem *mainItem = tmenuitem_create_submenu("~F~ile", 0, 0, subMenu);
        TMenu *menu = tmenu_create(mainItem);

        TestGroup *group = (TestGroup *)calloc(1, sizeof(TestGroup));
        test_group_init(group);
        test_group_push_event(group, keyDownEv(kbAltF, kbLeftAlt));
        test_group_push_event(group, keyDownEv(kbNoKey, 0x0000)); /* No text */
        run_menu_test(menu, group, cmNoItemChosen,
                      "not-select: submenu ~F~ile + Exit with empty key");
        tmenu_destroy(menu);
        tgroup_destroy(&group->group);
        free(group);
    }
}
