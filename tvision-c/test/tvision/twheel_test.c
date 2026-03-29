/*
 * twheel_test.c - Tests for mouse wheel scrolling in split-pane windows.
 *
 * When a window has two panels (left and right) each with their own
 * scrollbar, wheeling over the left panel should scroll the left
 * scrollbar, and wheeling over the right panel should scroll the right.
 */
#include "test.h"
#include <tvision/tv.h>

static void setup_screen(void) {
    tscreen_screen_width = 80;
    tscreen_screen_height = 25;
    if (!tscreen_screen_buffer)
        tscreen_screen_buffer = (TScreenCell *)calloc(80 * 25, sizeof(TScreenCell));
}

static void teardown_screen(void) {
    free(tscreen_screen_buffer);
    tscreen_screen_buffer = NULL;
}

TEST(Wheel, WheelOverScrollerShouldScrollItsScrollbar)
{
    /* Create a window with a scroller and vertical scrollbar.
     * Send a wheel-down event with mouse position inside the scroller.
     * Verify the scrollbar value increases. */
    setup_screen();
    TProgram prog;
    tprogram_init(&prog, NULL, NULL, NULL);

    TWindow *win = (TWindow *)calloc(1, sizeof(TWindow));
    twindow_init(win, tv_rect(0, 0, 40, 20), "WheelTest", 0);
    tgroup_insert(&tprogram_desktop->group, (TView *)win);

    TScrollBar *vsb = (TScrollBar *)calloc(1, sizeof(TScrollBar));
    tscrollbar_init(vsb, tv_rect(39, 1, 40, 19));
    tscrollbar_set_params(vsb, 0, 0, 100, 10, 1);
    tgroup_insert(&win->group, (TView *)vsb);

    TScroller *scroller = (TScroller *)calloc(1, sizeof(TScroller));
    tscroller_init(scroller, tv_rect(1, 1, 38, 19), NULL, vsb);
    tscroller_set_limit(scroller, 80, 200);
    tgroup_insert(&win->group, (TView *)scroller);

    EXPECT_EQ(vsb->value, 0);

    /* Send wheel-down with mouse inside the scroller.
     * Scroller is at (1,1)-(38,19) within the window.
     * Window is at (0,0) within the desktop.
     * Desktop is at (0,1) within the program.
     * Global position inside scroller: (10, 10) */
    TEvent ev;
    memset(&ev, 0, sizeof(ev));
    ev.what = evMouseWheel;
    ev.mouse.where.x = 10;
    ev.mouse.where.y = 10;
    ev.mouse.wheel = mwDown;

    /* Dispatch through the window's group */
    tgroup_handle_event(&win->group, &ev);

    /* The scrollbar should have scrolled */
    EXPECT_TRUE(vsb->value > 0);

    teardown_screen();
}

TEST(Wheel, WheelOverLeftPanelShouldNotScrollRightPanel)
{
    /* Two panels in a window: left scroller at (1,1)-(19,19),
     * right scroller at (21,1)-(38,19).
     * Wheel over the LEFT panel should scroll LEFT scrollbar,
     * NOT the right scrollbar. */
    setup_screen();
    TProgram prog;
    tprogram_init(&prog, NULL, NULL, NULL);

    TWindow *win = (TWindow *)calloc(1, sizeof(TWindow));
    twindow_init(win, tv_rect(0, 0, 40, 20), "SplitTest", 0);
    tgroup_insert(&tprogram_desktop->group, (TView *)win);

    /* Left panel */
    TScrollBar *left_vsb = (TScrollBar *)calloc(1, sizeof(TScrollBar));
    tscrollbar_init(left_vsb, tv_rect(19, 1, 20, 19));
    tscrollbar_set_params(left_vsb, 0, 0, 100, 10, 1);
    tgroup_insert(&win->group, (TView *)left_vsb);

    TScroller *left_scroller = (TScroller *)calloc(1, sizeof(TScroller));
    tscroller_init(left_scroller, tv_rect(1, 1, 19, 19), NULL, left_vsb);
    tscroller_set_limit(left_scroller, 40, 200);
    tgroup_insert(&win->group, (TView *)left_scroller);

    /* Right panel */
    TScrollBar *right_vsb = (TScrollBar *)calloc(1, sizeof(TScrollBar));
    tscrollbar_init(right_vsb, tv_rect(38, 1, 39, 19));
    tscrollbar_set_params(right_vsb, 0, 0, 100, 10, 1);
    tgroup_insert(&win->group, (TView *)right_vsb);

    TScroller *right_scroller = (TScroller *)calloc(1, sizeof(TScroller));
    tscroller_init(right_scroller, tv_rect(21, 1, 38, 19), NULL, right_vsb);
    tscroller_set_limit(right_scroller, 40, 200);
    tgroup_insert(&win->group, (TView *)right_scroller);

    EXPECT_EQ(left_vsb->value, 0);
    EXPECT_EQ(right_vsb->value, 0);

    /* Wheel over LEFT panel (global x=10, inside left scroller) */
    TEvent ev;
    memset(&ev, 0, sizeof(ev));
    ev.what = evMouseWheel;
    ev.mouse.where.x = 10;
    ev.mouse.where.y = 10;
    ev.mouse.wheel = mwDown;

    tgroup_handle_event(&win->group, &ev);

    /* Left scrollbar should have scrolled */
    EXPECT_TRUE(left_vsb->value > 0);
    /* Right scrollbar should NOT have scrolled */
    EXPECT_EQ(right_vsb->value, 0);

    teardown_screen();
}

TEST(Wheel, WheelOverRightPanelShouldNotScrollLeftPanel)
{
    setup_screen();
    TProgram prog;
    tprogram_init(&prog, NULL, NULL, NULL);

    TWindow *win = (TWindow *)calloc(1, sizeof(TWindow));
    twindow_init(win, tv_rect(0, 0, 40, 20), "SplitTest2", 0);
    tgroup_insert(&tprogram_desktop->group, (TView *)win);

    /* Left panel */
    TScrollBar *left_vsb = (TScrollBar *)calloc(1, sizeof(TScrollBar));
    tscrollbar_init(left_vsb, tv_rect(19, 1, 20, 19));
    tscrollbar_set_params(left_vsb, 0, 0, 100, 10, 1);
    tgroup_insert(&win->group, (TView *)left_vsb);

    TScroller *left_scroller = (TScroller *)calloc(1, sizeof(TScroller));
    tscroller_init(left_scroller, tv_rect(1, 1, 19, 19), NULL, left_vsb);
    tscroller_set_limit(left_scroller, 40, 200);
    tgroup_insert(&win->group, (TView *)left_scroller);

    /* Right panel */
    TScrollBar *right_vsb = (TScrollBar *)calloc(1, sizeof(TScrollBar));
    tscrollbar_init(right_vsb, tv_rect(38, 1, 39, 19));
    tscrollbar_set_params(right_vsb, 0, 0, 100, 10, 1);
    tgroup_insert(&win->group, (TView *)right_vsb);

    TScroller *right_scroller = (TScroller *)calloc(1, sizeof(TScroller));
    tscroller_init(right_scroller, tv_rect(21, 1, 38, 19), NULL, right_vsb);
    tscroller_set_limit(right_scroller, 40, 200);
    tgroup_insert(&win->group, (TView *)right_scroller);

    EXPECT_EQ(left_vsb->value, 0);
    EXPECT_EQ(right_vsb->value, 0);

    /* Wheel over RIGHT panel (global x=30, inside right scroller) */
    TEvent ev;
    memset(&ev, 0, sizeof(ev));
    ev.what = evMouseWheel;
    ev.mouse.where.x = 30;
    ev.mouse.where.y = 10;
    ev.mouse.wheel = mwDown;

    tgroup_handle_event(&win->group, &ev);

    /* Right scrollbar should have scrolled */
    EXPECT_TRUE(right_vsb->value > 0);
    /* Left scrollbar should NOT have scrolled */
    EXPECT_EQ(left_vsb->value, 0);

    teardown_screen();
}

TEST(Wheel, WheelUpShouldDecreaseScrollbarValue)
{
    setup_screen();
    TProgram prog;
    tprogram_init(&prog, NULL, NULL, NULL);

    TWindow *win = (TWindow *)calloc(1, sizeof(TWindow));
    twindow_init(win, tv_rect(0, 0, 40, 20), "WheelUpTest", 0);
    tgroup_insert(&tprogram_desktop->group, (TView *)win);

    TScrollBar *vsb = (TScrollBar *)calloc(1, sizeof(TScrollBar));
    tscrollbar_init(vsb, tv_rect(39, 1, 40, 19));
    tscrollbar_set_params(vsb, 50, 0, 100, 10, 1);
    tgroup_insert(&win->group, (TView *)vsb);

    TScroller *scroller = (TScroller *)calloc(1, sizeof(TScroller));
    tscroller_init(scroller, tv_rect(1, 1, 38, 19), NULL, vsb);
    tscroller_set_limit(scroller, 80, 200);
    tgroup_insert(&win->group, (TView *)scroller);

    EXPECT_EQ(vsb->value, 50);

    /* Wheel up */
    TEvent ev;
    memset(&ev, 0, sizeof(ev));
    ev.what = evMouseWheel;
    ev.mouse.where.x = 10;
    ev.mouse.where.y = 10;
    ev.mouse.wheel = mwUp;

    tgroup_handle_event(&win->group, &ev);

    EXPECT_TRUE(vsb->value < 50);

    teardown_screen();
}
