/*
 * tmenu_exec_test.c - Integration tests for menu execution flow.
 *
 * Tests the full menu execution path: TMenuBar + TMenuBox submenus,
 * keyboard navigation, Alt shortcuts, Esc cancellation, and hotkeys.
 * Uses the C++ TMenuView::execute() as the reference specification.
 *
 * Two test group types are used:
 *   ExecTestGroup    - uses group.pendingEvent for get/put (simple, masks vtable bugs)
 *   ProgTestGroup    - uses a SEPARATE pending slot (like TProgram), exposes vtable bugs
 */
#include "test.h"
#include "test_charops.h"
#include <tvision/tv.h>

/* Test command constants */
enum {
    cmNewFile  = 100,
    cmOpenFile = 101,
    cmSaveFile = 102
};

/* --- Event helper functions (shared with tmnuview_test.c patterns) --- */

static TEvent make_key_event(ushort keyCode, ushort controlKeyState)
{
    TEvent ev;
    memset(&ev, 0, sizeof(ev));
    ev.what = evKeyDown;
    ev.keyDown.keyCode = keyCode;
    ev.keyDown.controlKeyState = controlKeyState;
    return ev;
}

static TEvent make_command_event(ushort command)
{
    TEvent ev;
    memset(&ev, 0, sizeof(ev));
    ev.what = evCommand;
    ev.message.command = command;
    ev.message.infoPtr = NULL;
    return ev;
}

/* --- ExecTestGroup: feeds events from a queue --- */

#define MAX_TEST_EVENTS 32

typedef struct {
    TGroup group;
    TEvent eventQueue[MAX_TEST_EVENTS];
    int eventHead;
    int eventTail;
    int eventCount;
    /* Capture the result command event pushed back by the menu */
    TEvent resultEvent;
    Boolean hasResult;
} ExecTestGroup;

static void exec_test_get_event(TView *self, TEvent *event);
static void exec_test_put_event(TView *self, TEvent *event);

static const TGroupVTable exec_test_group_vtable = {
    {
        { (void (*)(TObject *))tgroup_destroy },
        (void (*)(TView *, TEvent *))tgroup_handle_event,
        (void (*)(TView *))tgroup_draw,
        (void (*)(TView *, ushort, Boolean))tgroup_set_state,
        tview_map_color,
        NULL, NULL, NULL, NULL,
        exec_test_get_event,
        exec_test_put_event,
        NULL,
        NULL
    },
    tgroup_get_buffer,
    tgroup_release_buffer
};

static void exec_test_get_event(TView *self, TEvent *event)
{
    ExecTestGroup *tg = (ExecTestGroup *)self;
    /* Check pending event first (used by putEvent) */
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
        /* No more events: send a cmCancel command to force menu to exit.
         * In the execute loop, evCommand with anything != cmMenu causes doReturn. */
        *event = make_command_event(cmCancel);
    }
}

static void exec_test_put_event(TView *self, TEvent *event)
{
    ExecTestGroup *tg = (ExecTestGroup *)self;
    /* Capture the LATEST command result for test verification.
     * In C++ do_a_select, putEvent is called twice: first to push the
     * trigger event back, then to push the result command. We want the
     * last one, so always overwrite. */
    if (event->what == evCommand) {
        tg->resultEvent = *event;
        tg->hasResult = True;
    }
    /* Also store as pending event for the normal mechanism */
    tg->group.pendingEvent = *event;
    tg->group.hasPendingEvent = True;
}

static void exec_test_group_init(ExecTestGroup *tg, TRect bounds)
{
    tgroup_init(&tg->group, bounds);
    tg->group.view.base.vtable = (const TObjectVTable *)&exec_test_group_vtable;
    tg->eventHead = 0;
    tg->eventTail = 0;
    tg->eventCount = 0;
    tg->hasResult = False;
    memset(&tg->resultEvent, 0, sizeof(tg->resultEvent));
}

static void exec_test_push_event(ExecTestGroup *tg, TEvent ev)
{
    if (tg->eventCount < MAX_TEST_EVENTS) {
        tg->eventQueue[tg->eventTail] = ev;
        tg->eventTail = (tg->eventTail + 1) % MAX_TEST_EVENTS;
        tg->eventCount++;
    }
}

/* ======================================================================
 * ProgTestGroup: simulates TProgram's separate pending event storage.
 *
 * In TProgram, putEvent writes to a static `tprogram_pending` variable,
 * and getEvent reads from that same variable. This is SEPARATE from the
 * TGroup::pendingEvent field. The bug is that menus.c calls
 * tgroup_put_event() directly (writes to group.pendingEvent) instead
 * of going through the vtable putEvent (which should write to the
 * separate pending slot).
 *
 * This test group exposes that mismatch.
 * ====================================================================== */

typedef struct {
    TGroup group;
    TEvent eventQueue[MAX_TEST_EVENTS];
    int eventHead;
    int eventTail;
    int eventCount;
    /* Separate pending event slot (like tprogram_pending) */
    TEvent progPending;
    /* Capture the result command event */
    TEvent resultEvent;
    Boolean hasResult;
} ProgTestGroup;

static void prog_test_get_event(TView *self, TEvent *event);
static void prog_test_put_event(TView *self, TEvent *event);

static const TGroupVTable prog_test_group_vtable = {
    {
        { (void (*)(TObject *))tgroup_destroy },
        (void (*)(TView *, TEvent *))tgroup_handle_event,
        (void (*)(TView *))tgroup_draw,
        (void (*)(TView *, ushort, Boolean))tgroup_set_state,
        tview_map_color,
        NULL, NULL, NULL, NULL,
        prog_test_get_event,
        prog_test_put_event,
        NULL,
        NULL
    },
    tgroup_get_buffer,
    tgroup_release_buffer
};

static void prog_test_get_event(TView *self, TEvent *event)
{
    ProgTestGroup *tg = (ProgTestGroup *)self;
    /* TProgram::getEvent checks its own pending slot FIRST, before
     * checking the event queue. It does NOT check group.pendingEvent. */
    if (tg->progPending.what != evNothing) {
        *event = tg->progPending;
        tg->progPending.what = evNothing;
        return;
    }
    if (tg->eventCount > 0) {
        *event = tg->eventQueue[tg->eventHead];
        tg->eventHead = (tg->eventHead + 1) % MAX_TEST_EVENTS;
        tg->eventCount--;
    } else {
        *event = make_command_event(cmCancel);
    }
}

static void prog_test_put_event(TView *self, TEvent *event)
{
    ProgTestGroup *tg = (ProgTestGroup *)self;
    /* TProgram::putEvent writes to its OWN pending slot, NOT group.pendingEvent */
    tg->progPending = *event;
    /* Capture the LATEST command result for verification */
    if (event->what == evCommand) {
        tg->resultEvent = *event;
        tg->hasResult = True;
    }
}

static void prog_test_group_init(ProgTestGroup *tg, TRect bounds)
{
    tgroup_init(&tg->group, bounds);
    tg->group.view.base.vtable = (const TObjectVTable *)&prog_test_group_vtable;
    tg->eventHead = 0;
    tg->eventTail = 0;
    tg->eventCount = 0;
    tg->hasResult = False;
    memset(&tg->progPending, 0, sizeof(tg->progPending));
    memset(&tg->resultEvent, 0, sizeof(tg->resultEvent));
}

static void prog_test_push_event(ProgTestGroup *tg, TEvent ev)
{
    if (tg->eventCount < MAX_TEST_EVENTS) {
        tg->eventQueue[tg->eventTail] = ev;
        tg->eventTail = (tg->eventTail + 1) % MAX_TEST_EVENTS;
        tg->eventCount++;
    }
}

/* --- Menu construction helpers --- */

/* Build a standard File menu:
 *   ~F~ile -> submenu:
 *     ~N~ew    cmd=cmNewFile (100)
 *     ~O~pen   cmd=cmOpenFile (101)
 *     E~x~it   cmd=cmQuit, hotkey=kbAltX
 */
static TMenu *make_file_submenu(void)
{
    TMenuItem *itemNew  = tmenuitem_create("~N~ew", cmNewFile, kbNoKey, 0, NULL);
    TMenuItem *itemOpen = tmenuitem_create("~O~pen", cmOpenFile, kbNoKey, 0, NULL);
    TMenuItem *itemExit = tmenuitem_create("E~x~it", cmQuit, kbAltX, 0, "Alt+X");
    tmenuitem_chain(itemNew, itemOpen);
    tmenuitem_chain(itemOpen, itemExit);
    return tmenu_create(itemNew);
}

/* Build a menu bar with ~F~ile submenu */
static TMenu *make_file_menubar_menu(void)
{
    TMenu *fileSubMenu = make_file_submenu();
    TMenuItem *fileItem = tmenuitem_create_submenu("~F~ile", kbNoKey, 0, fileSubMenu);
    return tmenu_create(fileItem);
}

/* Build a menu bar with ~F~ile and ~E~dit */
static TMenu *make_file_edit_menubar_menu(void)
{
    TMenu *fileSubMenu = make_file_submenu();
    TMenuItem *fileItem = tmenuitem_create_submenu("~F~ile", kbNoKey, 0, fileSubMenu);

    TMenuItem *editNew  = tmenuitem_create("~U~ndo", 200, kbNoKey, 0, NULL);
    TMenu *editSubMenu = tmenu_create(editNew);
    TMenuItem *editItem = tmenuitem_create_submenu("~E~dit", kbNoKey, 0, editSubMenu);

    tmenuitem_chain(fileItem, editItem);
    return tmenu_create(fileItem);
}

/* --- Helper: execute a menu bar and return the result --- */

/*
 * Run a full menu execution test with ExecTestGroup.
 * 1. Creates a TMenuBar inside the ExecTestGroup.
 * 2. The group's event queue is pre-loaded with the events to feed.
 * 3. Calls menuview_do_a_select (via handleEvent) which triggers execute().
 * 4. Returns the result command from execute.
 */
static ushort run_exec_test(ExecTestGroup *group, TMenuBar *bar)
{
    /* Insert the menu bar into the group */
    tgroup_insert(&group->group, (TView *)bar);

    /* The first event from the queue is the trigger (e.g., Alt+F).
     * handleEvent will call menuview_do_a_select which pushes the event back
     * and calls exec_view -> execute(). execute() reads it back as its first event. */
    TEvent triggerEvent;
    memset(&triggerEvent, 0, sizeof(triggerEvent));
    exec_test_get_event((TView *)group, &triggerEvent);

    /* Dispatch the trigger to the menu bar via its handleEvent */
    const TViewVTable *vt = (const TViewVTable *)bar->menuview.view.base.vtable;
    if (vt && vt->handleEvent)
        vt->handleEvent((TView *)bar, &triggerEvent);

    /* After handleEvent returns, the result (if any) has been pushed to
     * the group as a command event. Check both the captured result
     * and the pending event. */
    if (group->hasResult && group->resultEvent.what == evCommand)
        return group->resultEvent.message.command;

    /* Also check if there's a pending event in the group */
    if (group->group.hasPendingEvent &&
        group->group.pendingEvent.what == evCommand)
        return group->group.pendingEvent.message.command;

    return 0;
}

/*
 * Run a full menu execution test with ProgTestGroup (TProgram-like).
 * This exposes bugs where menus.c uses tgroup_put_event() directly
 * instead of the vtable putEvent.
 */
static ushort run_prog_test(ProgTestGroup *group, TMenuBar *bar)
{
    tgroup_insert(&group->group, (TView *)bar);

    TEvent triggerEvent;
    memset(&triggerEvent, 0, sizeof(triggerEvent));
    prog_test_get_event((TView *)group, &triggerEvent);

    const TViewVTable *vt = (const TViewVTable *)bar->menuview.view.base.vtable;
    if (vt && vt->handleEvent)
        vt->handleEvent((TView *)bar, &triggerEvent);

    if (group->hasResult && group->resultEvent.what == evCommand)
        return group->resultEvent.message.command;

    /* Check the prog-specific pending slot */
    if (group->progPending.what == evCommand)
        return group->progPending.message.command;

    return 0;
}

static void cleanup_exec_test(ExecTestGroup *group, TMenuBar *bar)
{
    /* Detach bar from group before destroying */
    bar->menuview.view.owner = NULL;
    bar->menuview.view.next = NULL;
    group->group.last = NULL;
    group->group.current = NULL;
}

static void cleanup_prog_test(ProgTestGroup *group, TMenuBar *bar)
{
    bar->menuview.view.owner = NULL;
    bar->menuview.view.next = NULL;
    group->group.last = NULL;
    group->group.current = NULL;
}

/* ======================================================================
 * Test 1: Alt+F opens File submenu, Down selects next, Enter confirms
 * Expected: first item "New" (cmNewFile=100) is selected
 * ====================================================================== */
TEST(TMenuExec, AltFOpensFileAndEnterSelectsFirstItem)
{
    test_charops_init();

    TMenu *menu = make_file_menubar_menu();
    TMenuBar *bar = (TMenuBar *)calloc(1, sizeof(TMenuBar));
    tmenubar_init(bar, tv_rect(0, 0, 80, 1), menu);

    ExecTestGroup *group = (ExecTestGroup *)calloc(1, sizeof(ExecTestGroup));
    exec_test_group_init(group, tv_rect(0, 0, 80, 25));

    /* Events: Alt+F (opens File menu), Enter (selects current=New) */
    exec_test_push_event(group, make_key_event(kbAltF, kbLeftAlt));
    exec_test_push_event(group, make_key_event(kbEnter, 0));

    ushort result = run_exec_test(group, bar);
    EXPECT_EQ(result, cmNewFile);

    cleanup_exec_test(group, bar);
    tmenubar_destroy(bar);
    free(bar);
    tgroup_destroy(&group->group);
    free(group);
}

/* ======================================================================
 * Test 2: Alt+F selects ~F~ile, not ~\xF0~ (hamburger/space)
 * Menu bar: "~\xE2\x89\xA1~" (hamburger ≡) + "~F~ile"
 * Alt+F should match ~F~ile, not the hamburger.
 * ====================================================================== */
TEST(TMenuExec, AltFSelectsFileNotHamburger)
{
    test_charops_init();

    /* Build menu bar: hamburger (≡) + File */
    TMenu *hamburgerSub = tmenu_create(
        tmenuitem_create("~A~bout", 999, kbNoKey, 0, NULL));
    TMenuItem *hamburgerItem = tmenuitem_create_submenu(
        "~\xE2\x89\xA1~", kbNoKey, 0, hamburgerSub);

    TMenu *fileSub = make_file_submenu();
    TMenuItem *fileItem = tmenuitem_create_submenu("~F~ile", kbNoKey, 0, fileSub);

    tmenuitem_chain(hamburgerItem, fileItem);
    TMenu *menu = tmenu_create(hamburgerItem);

    TMenuBar *bar = (TMenuBar *)calloc(1, sizeof(TMenuBar));
    tmenubar_init(bar, tv_rect(0, 0, 80, 1), menu);

    ExecTestGroup *group = (ExecTestGroup *)calloc(1, sizeof(ExecTestGroup));
    exec_test_group_init(group, tv_rect(0, 0, 80, 25));

    /* Alt+F, then Enter to select the first item in whichever submenu opens */
    exec_test_push_event(group, make_key_event(kbAltF, kbLeftAlt));
    exec_test_push_event(group, make_key_event(kbEnter, 0));

    ushort result = run_exec_test(group, bar);

    /* Should be cmNewFile (from File submenu), NOT 999 (About from hamburger) */
    EXPECT_EQ(result, cmNewFile);

    cleanup_exec_test(group, bar);
    tmenubar_destroy(bar);
    free(bar);
    tgroup_destroy(&group->group);
    free(group);
}

/* ======================================================================
 * Test 3: Esc closes menu without selecting anything
 * ====================================================================== */
TEST(TMenuExec, EscClosesMenuWithoutSelecting)
{
    test_charops_init();

    TMenu *menu = make_file_menubar_menu();
    TMenuBar *bar = (TMenuBar *)calloc(1, sizeof(TMenuBar));
    tmenubar_init(bar, tv_rect(0, 0, 80, 1), menu);

    ExecTestGroup *group = (ExecTestGroup *)calloc(1, sizeof(ExecTestGroup));
    exec_test_group_init(group, tv_rect(0, 0, 80, 25));

    /* Alt+F opens File submenu, then Esc closes the submenu,
     * then another Esc closes the menu bar. */
    exec_test_push_event(group, make_key_event(kbAltF, kbLeftAlt));
    exec_test_push_event(group, make_key_event(kbEsc, 0));
    exec_test_push_event(group, make_key_event(kbEsc, 0));

    ushort result = run_exec_test(group, bar);
    EXPECT_EQ(result, 0);

    cleanup_exec_test(group, bar);
    tmenubar_destroy(bar);
    free(bar);
    tgroup_destroy(&group->group);
    free(group);
}

/* ======================================================================
 * Test 4: Keyboard navigation - Right arrow moves to next menu item
 * Menu bar: File, Edit
 * Events: cmMenu (F10), Right (move to Edit), Enter (open Edit), Enter (select Undo)
 * Expected: command 200 (Undo)
 * ====================================================================== */
TEST(TMenuExec, KeyboardNavRightSelectsEditMenu)
{
    test_charops_init();

    TMenu *menu = make_file_edit_menubar_menu();
    TMenuBar *bar = (TMenuBar *)calloc(1, sizeof(TMenuBar));
    tmenubar_init(bar, tv_rect(0, 0, 80, 1), menu);

    ExecTestGroup *group = (ExecTestGroup *)calloc(1, sizeof(ExecTestGroup));
    exec_test_group_init(group, tv_rect(0, 0, 80, 25));

    /* cmMenu activates the menu bar (like F10).
     * Right moves from File to Edit.
     * Down opens the submenu.
     * Enter selects the first item (Undo). */
    exec_test_push_event(group, make_command_event(cmMenu));
    exec_test_push_event(group, make_key_event(kbRight, 0));
    exec_test_push_event(group, make_key_event(kbEnter, 0));
    exec_test_push_event(group, make_key_event(kbEnter, 0));

    ushort result = run_exec_test(group, bar);
    EXPECT_EQ(result, 200);

    cleanup_exec_test(group, bar);
    tmenubar_destroy(bar);
    free(bar);
    tgroup_destroy(&group->group);
    free(group);
}

/* ======================================================================
 * Test 5: Hotkey bypass - Alt+X triggers cmQuit from submenu hotkey
 * The "Exit" item in the File submenu has hotkey kbAltX.
 * Pressing Alt+X anywhere should return cmQuit.
 * ====================================================================== */
TEST(TMenuExec, HotkeyAltXReturnsCmQuit)
{
    test_charops_init();

    TMenu *menu = make_file_menubar_menu();
    TMenuBar *bar = (TMenuBar *)calloc(1, sizeof(TMenuBar));
    tmenubar_init(bar, tv_rect(0, 0, 80, 1), menu);

    ExecTestGroup *group = (ExecTestGroup *)calloc(1, sizeof(ExecTestGroup));
    exec_test_group_init(group, tv_rect(0, 0, 80, 25));

    /* Alt+X should be caught as a hotkey for Exit (cmQuit) */
    exec_test_push_event(group, make_key_event(kbAltX, kbLeftAlt));

    /* For hotkeys, handleEvent checks hotkeys directly and pushes
     * a command event. It does NOT enter the execute loop. */
    tgroup_insert(&group->group, (TView *)bar);
    TEvent triggerEvent;
    memset(&triggerEvent, 0, sizeof(triggerEvent));
    exec_test_get_event((TView *)group, &triggerEvent);

    const TViewVTable *vt = (const TViewVTable *)bar->menuview.view.base.vtable;
    if (vt && vt->handleEvent)
        vt->handleEvent((TView *)bar, &triggerEvent);

    /* The hotkey should have produced cmQuit */
    ushort result = 0;
    if (group->hasResult && group->resultEvent.what == evCommand)
        result = group->resultEvent.message.command;
    else if (group->group.hasPendingEvent &&
             group->group.pendingEvent.what == evCommand)
        result = group->group.pendingEvent.message.command;

    EXPECT_EQ(result, cmQuit);

    cleanup_exec_test(group, bar);
    tmenubar_destroy(bar);
    free(bar);
    tgroup_destroy(&group->group);
    free(group);
}

/* ======================================================================
 * Test 6: Down arrow in submenu navigates to second item
 * Events: Alt+F (opens File submenu), Down (from New to Open), Enter
 * Expected: cmOpenFile (101)
 * ====================================================================== */
TEST(TMenuExec, DownArrowNavigatesInSubmenu)
{
    test_charops_init();

    TMenu *menu = make_file_menubar_menu();
    TMenuBar *bar = (TMenuBar *)calloc(1, sizeof(TMenuBar));
    tmenubar_init(bar, tv_rect(0, 0, 80, 1), menu);

    ExecTestGroup *group = (ExecTestGroup *)calloc(1, sizeof(ExecTestGroup));
    exec_test_group_init(group, tv_rect(0, 0, 80, 25));

    /* Alt+F opens File, Down moves to Open, Enter selects */
    exec_test_push_event(group, make_key_event(kbAltF, kbLeftAlt));
    exec_test_push_event(group, make_key_event(kbDown, 0));
    exec_test_push_event(group, make_key_event(kbEnter, 0));

    ushort result = run_exec_test(group, bar);
    EXPECT_EQ(result, cmOpenFile);

    cleanup_exec_test(group, bar);
    tmenubar_destroy(bar);
    free(bar);
    tgroup_destroy(&group->group);
    free(group);
}

/* ======================================================================
 * Test 7: Shortcut key in submenu selects the right item
 * Events: Alt+F (opens File submenu), then 'x' key (matches E~x~it)
 * Expected: cmQuit
 * ====================================================================== */
TEST(TMenuExec, ShortcutKeyInSubmenuSelectsItem)
{
    test_charops_init();

    TMenu *menu = make_file_menubar_menu();
    TMenuBar *bar = (TMenuBar *)calloc(1, sizeof(TMenuBar));
    tmenubar_init(bar, tv_rect(0, 0, 80, 1), menu);

    ExecTestGroup *group = (ExecTestGroup *)calloc(1, sizeof(ExecTestGroup));
    exec_test_group_init(group, tv_rect(0, 0, 80, 25));

    /* Alt+F opens File submenu, then 'x' matches E~x~it */
    exec_test_push_event(group, make_key_event(kbAltF, kbLeftAlt));
    TEvent xEvent;
    memset(&xEvent, 0, sizeof(xEvent));
    xEvent.what = evKeyDown;
    xEvent.keyDown.keyCode = 0x2D78; /* 'x' key */
    xEvent.keyDown.text[0] = 'x';
    xEvent.keyDown.textLength = 1;
    exec_test_push_event(group, xEvent);

    ushort result = run_exec_test(group, bar);
    EXPECT_EQ(result, cmQuit);

    cleanup_exec_test(group, bar);
    tmenubar_destroy(bar);
    free(bar);
    tgroup_destroy(&group->group);
    free(group);
}

/* ======================================================================
 * Test 8: Left arrow in menu bar wraps or navigates correctly
 * Menu bar: File, Edit (two items)
 * Events: cmMenu (activate), Left (wraps from File to Edit since File
 *         is the first/default), Enter, Enter
 * In C++ trackKey(False) for Left: prevItem from first goes to last.
 * Expected: command 200 (Undo from Edit)
 * ====================================================================== */
TEST(TMenuExec, LeftArrowNavigatesInMenuBar)
{
    test_charops_init();

    TMenu *menu = make_file_edit_menubar_menu();
    TMenuBar *bar = (TMenuBar *)calloc(1, sizeof(TMenuBar));
    tmenubar_init(bar, tv_rect(0, 0, 80, 1), menu);

    ExecTestGroup *group = (ExecTestGroup *)calloc(1, sizeof(ExecTestGroup));
    exec_test_group_init(group, tv_rect(0, 0, 80, 25));

    /* cmMenu activates, Left wraps to Edit (since default is File=first),
     * Enter opens, Enter selects first item (Undo=200) */
    exec_test_push_event(group, make_command_event(cmMenu));
    exec_test_push_event(group, make_key_event(kbLeft, 0));
    exec_test_push_event(group, make_key_event(kbEnter, 0));
    exec_test_push_event(group, make_key_event(kbEnter, 0));

    ushort result = run_exec_test(group, bar);
    EXPECT_EQ(result, 200);

    cleanup_exec_test(group, bar);
    tmenubar_destroy(bar);
    free(bar);
    tgroup_destroy(&group->group);
    free(group);
}

/* ======================================================================
 * PROG-LIKE TESTS: These use ProgTestGroup which has a separate pending
 * event slot (like TProgram), exposing the real-world vtable bug.
 * ======================================================================
 *
 * Bug reproduced: menus.c calls tgroup_put_event() directly instead of
 * going through the owner's vtable putEvent. When the owner is TProgram
 * (or ProgTestGroup), the event gets stored in group.pendingEvent but
 * getEvent reads from a different location (progPending/tprogram_pending).
 * ====================================================================== */

/* ======================================================================
 * Test 9 (ProgLike): Alt+F should open File submenu and Enter selects
 *
 * This is the same as Test 1, but with ProgTestGroup. It exposes the
 * putEvent vtable bug: do_a_select pushes the trigger event back via
 * tgroup_put_event (wrong), but getEvent reads from progPending (the
 * vtable path). The pushed-back event is lost, so execute never sees
 * the Alt+F and the dropdown never opens.
 * ====================================================================== */
TEST(TMenuExec, ProgLikeAltFOpensFileMenu)
{
    test_charops_init();

    TMenu *menu = make_file_menubar_menu();
    TMenuBar *bar = (TMenuBar *)calloc(1, sizeof(TMenuBar));
    tmenubar_init(bar, tv_rect(0, 0, 80, 1), menu);

    ProgTestGroup *group = (ProgTestGroup *)calloc(1, sizeof(ProgTestGroup));
    prog_test_group_init(group, tv_rect(0, 0, 80, 25));

    /* Alt+F should open File, Enter selects New */
    prog_test_push_event(group, make_key_event(kbAltF, kbLeftAlt));
    prog_test_push_event(group, make_key_event(kbEnter, 0));

    ushort result = run_prog_test(group, bar);
    EXPECT_EQ(result, cmNewFile);

    cleanup_prog_test(group, bar);
    tmenubar_destroy(bar);
    free(bar);
    tgroup_destroy(&group->group);
    free(group);
}

/* ======================================================================
 * Test 10 (ProgLike): Alt+F selects File, not hamburger
 *
 * Same as Test 2 but with ProgTestGroup. With the vtable bug, the
 * pushed-back Alt+F is lost, execute defaults to hamburger item.
 * ====================================================================== */
TEST(TMenuExec, ProgLikeAltFSelectsFileNotHamburger)
{
    test_charops_init();

    TMenu *hamburgerSub = tmenu_create(
        tmenuitem_create("~A~bout", 999, kbNoKey, 0, NULL));
    TMenuItem *hamburgerItem = tmenuitem_create_submenu(
        "~\xE2\x89\xA1~", kbNoKey, 0, hamburgerSub);

    TMenu *fileSub = make_file_submenu();
    TMenuItem *fileItem = tmenuitem_create_submenu("~F~ile", kbNoKey, 0, fileSub);

    tmenuitem_chain(hamburgerItem, fileItem);
    TMenu *menu = tmenu_create(hamburgerItem);

    TMenuBar *bar = (TMenuBar *)calloc(1, sizeof(TMenuBar));
    tmenubar_init(bar, tv_rect(0, 0, 80, 1), menu);

    ProgTestGroup *group = (ProgTestGroup *)calloc(1, sizeof(ProgTestGroup));
    prog_test_group_init(group, tv_rect(0, 0, 80, 25));

    prog_test_push_event(group, make_key_event(kbAltF, kbLeftAlt));
    prog_test_push_event(group, make_key_event(kbEnter, 0));

    ushort result = run_prog_test(group, bar);
    EXPECT_EQ(result, cmNewFile);

    cleanup_prog_test(group, bar);
    tmenubar_destroy(bar);
    free(bar);
    tgroup_destroy(&group->group);
    free(group);
}

/* ======================================================================
 * Test 11 (ProgLike): Esc closes menu without selecting anything
 *
 * With TProgram-like group, the Esc handling must work correctly
 * through the vtable path.
 * ====================================================================== */
TEST(TMenuExec, ProgLikeEscClosesMenu)
{
    test_charops_init();

    TMenu *menu = make_file_menubar_menu();
    TMenuBar *bar = (TMenuBar *)calloc(1, sizeof(TMenuBar));
    tmenubar_init(bar, tv_rect(0, 0, 80, 1), menu);

    ProgTestGroup *group = (ProgTestGroup *)calloc(1, sizeof(ProgTestGroup));
    prog_test_group_init(group, tv_rect(0, 0, 80, 25));

    /* Alt+F opens submenu, Esc closes submenu, Esc closes menubar */
    prog_test_push_event(group, make_key_event(kbAltF, kbLeftAlt));
    prog_test_push_event(group, make_key_event(kbEsc, 0));
    prog_test_push_event(group, make_key_event(kbEsc, 0));

    ushort result = run_prog_test(group, bar);
    EXPECT_EQ(result, 0);

    cleanup_prog_test(group, bar);
    tmenubar_destroy(bar);
    free(bar);
    tgroup_destroy(&group->group);
    free(group);
}

/* ======================================================================
 * Test 12 (ProgLike): Hotkey Alt+X returns cmQuit via handleEvent
 *
 * handleEvent also uses tgroup_put_event for hotkey results. With
 * TProgram-like group this must route through the vtable.
 * ====================================================================== */
TEST(TMenuExec, ProgLikeHotkeyAltXReturnsCmQuit)
{
    test_charops_init();

    TMenu *menu = make_file_menubar_menu();
    TMenuBar *bar = (TMenuBar *)calloc(1, sizeof(TMenuBar));
    tmenubar_init(bar, tv_rect(0, 0, 80, 1), menu);

    ProgTestGroup *group = (ProgTestGroup *)calloc(1, sizeof(ProgTestGroup));
    prog_test_group_init(group, tv_rect(0, 0, 80, 25));

    prog_test_push_event(group, make_key_event(kbAltX, kbLeftAlt));

    tgroup_insert(&group->group, (TView *)bar);
    TEvent triggerEvent;
    memset(&triggerEvent, 0, sizeof(triggerEvent));
    prog_test_get_event((TView *)group, &triggerEvent);

    const TViewVTable *vt = (const TViewVTable *)bar->menuview.view.base.vtable;
    if (vt && vt->handleEvent)
        vt->handleEvent((TView *)bar, &triggerEvent);

    ushort result = 0;
    if (group->hasResult && group->resultEvent.what == evCommand)
        result = group->resultEvent.message.command;
    else if (group->progPending.what == evCommand)
        result = group->progPending.message.command;

    EXPECT_EQ(result, cmQuit);

    cleanup_prog_test(group, bar);
    tmenubar_destroy(bar);
    free(bar);
    tgroup_destroy(&group->group);
    free(group);
}

/* ======================================================================
 * Test 13 (ProgLike): cmMenu activates, navigate, select
 *
 * cmMenu (from F10/status line) should activate the menu bar.
 * Then navigation and selection should work through the vtable path.
 * ====================================================================== */
TEST(TMenuExec, ProgLikeCmMenuThenNavAndSelect)
{
    test_charops_init();

    TMenu *menu = make_file_edit_menubar_menu();
    TMenuBar *bar = (TMenuBar *)calloc(1, sizeof(TMenuBar));
    tmenubar_init(bar, tv_rect(0, 0, 80, 1), menu);

    ProgTestGroup *group = (ProgTestGroup *)calloc(1, sizeof(ProgTestGroup));
    prog_test_group_init(group, tv_rect(0, 0, 80, 25));

    /* cmMenu activates, Right moves to Edit, Enter opens, Enter selects */
    prog_test_push_event(group, make_command_event(cmMenu));
    prog_test_push_event(group, make_key_event(kbRight, 0));
    prog_test_push_event(group, make_key_event(kbEnter, 0));
    prog_test_push_event(group, make_key_event(kbEnter, 0));

    ushort result = run_prog_test(group, bar);
    EXPECT_EQ(result, 200);

    cleanup_prog_test(group, bar);
    tmenubar_destroy(bar);
    free(bar);
    tgroup_destroy(&group->group);
    free(group);
}

/* ======================================================================
 * Test 14 (ProgLike): Down arrow navigates in submenu
 * ====================================================================== */
TEST(TMenuExec, ProgLikeDownArrowInSubmenu)
{
    test_charops_init();

    TMenu *menu = make_file_menubar_menu();
    TMenuBar *bar = (TMenuBar *)calloc(1, sizeof(TMenuBar));
    tmenubar_init(bar, tv_rect(0, 0, 80, 1), menu);

    ProgTestGroup *group = (ProgTestGroup *)calloc(1, sizeof(ProgTestGroup));
    prog_test_group_init(group, tv_rect(0, 0, 80, 25));

    /* Alt+F opens File, Down to Open, Enter selects */
    prog_test_push_event(group, make_key_event(kbAltF, kbLeftAlt));
    prog_test_push_event(group, make_key_event(kbDown, 0));
    prog_test_push_event(group, make_key_event(kbEnter, 0));

    ushort result = run_prog_test(group, bar);
    EXPECT_EQ(result, cmOpenFile);

    cleanup_prog_test(group, bar);
    tmenubar_destroy(bar);
    free(bar);
    tgroup_destroy(&group->group);
    free(group);
}
