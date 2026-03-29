/*
 * tscrollbar_scroll_test.c - Tests for scrollbar <-> scroller integration.
 *
 * When a scrollbar value changes, it broadcasts cmScrollBarChanged.
 * The associated TScroller should receive this and update its delta.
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

TEST(ScrollIntegration, ScrollBarChangeShouldUpdateScrollerDelta)
{
    /* Create a window with a scroller and a scrollbar.
     * Change the scrollbar value.
     * Verify the scroller's delta updates. */
    setup_screen();
    TProgram prog;
    tprogram_init(&prog, NULL, NULL, NULL);

    TWindow *win = (TWindow *)calloc(1, sizeof(TWindow));
    twindow_init(win, tv_rect(0, 0, 40, 20), "ScrollTest", 0);
    tgroup_insert(&tprogram_desktop->group, (TView *)win);

    TScrollBar *vsb = (TScrollBar *)calloc(1, sizeof(TScrollBar));
    tscrollbar_init(vsb, tv_rect(39, 1, 40, 19));
    tscrollbar_set_params(vsb, 0, 0, 100, 10, 1);
    tgroup_insert(&win->group, (TView *)vsb);

    TScroller *scroller = (TScroller *)calloc(1, sizeof(TScroller));
    tscroller_init(scroller, tv_rect(1, 1, 38, 19), NULL, vsb);
    tscroller_set_limit(scroller, 80, 200);
    tgroup_insert(&win->group, (TView *)scroller);

    /* Initial delta should be 0 */
    EXPECT_EQ(scroller->delta.y, 0);

    /* Change scrollbar value — this broadcasts cmScrollBarChanged */
    tscrollbar_set_value(vsb, 50);

    /* The broadcast should reach the scroller via tgroup_handle_event.
     * But scrollDraw only broadcasts — it doesn't dispatch.
     * The scroller needs to receive the broadcast through the group. */

    /* Check: did scrollbar_scroll_draw broadcast the message? */
    EXPECT_EQ(vsb->value, 50);

    /* The scroller's delta should update after receiving cmScrollBarChanged.
     * This requires the scroller to have a proper vtable with handleEvent. */
    /* For now, manually call tscroller_handle_event to simulate the broadcast */
    TEvent ev;
    memset(&ev, 0, sizeof(ev));
    ev.what = evBroadcast;
    ev.message.command = cmScrollBarChanged;
    ev.message.infoPtr = vsb;

    tscroller_handle_event(scroller, &ev);

    EXPECT_EQ(scroller->delta.y, 50);

    teardown_screen();
}

TEST(ScrollIntegration, ScrollerShouldHaveVtableWithHandleEvent)
{
    /* TScroller must have a vtable that dispatches handleEvent to
     * tscroller_handle_event. Without this, cmScrollBarChanged
     * broadcasts from the scrollbar never reach the scroller. */
    TScroller scroller;
    tscroller_init(&scroller, tv_rect(0, 0, 20, 10), NULL, NULL);

    TView baseView;
    tview_init(&baseView, tv_rect(0, 0, 1, 1));

    const TViewVTable *svt = (const TViewVTable *)scroller.view.base.vtable;
    const TViewVTable *bvt = (const TViewVTable *)baseView.base.vtable;

    /* Scroller should have its own vtable, different from base TView */
    EXPECT_TRUE(svt != bvt);
    EXPECT_TRUE(svt->handleEvent != bvt->handleEvent);
}

TEST(ScrollIntegration, BroadcastShouldReachScrollerViaGroup)
{
    /* Full integration: scrollbar broadcasts cmScrollBarChanged,
     * the group dispatches it to all children including the scroller,
     * and the scroller updates its delta. */
    setup_screen();
    TProgram prog;
    tprogram_init(&prog, NULL, NULL, NULL);

    TWindow *win = (TWindow *)calloc(1, sizeof(TWindow));
    twindow_init(win, tv_rect(0, 0, 40, 20), "ScrollTest2", 0);
    tgroup_insert(&tprogram_desktop->group, (TView *)win);

    TScrollBar *vsb = (TScrollBar *)calloc(1, sizeof(TScrollBar));
    tscrollbar_init(vsb, tv_rect(39, 1, 40, 19));
    tscrollbar_set_params(vsb, 0, 0, 100, 10, 1);
    tgroup_insert(&win->group, (TView *)vsb);

    TScroller *scroller = (TScroller *)calloc(1, sizeof(TScroller));
    tscroller_init(scroller, tv_rect(1, 1, 38, 19), NULL, vsb);
    tscroller_set_limit(scroller, 80, 200);
    tgroup_insert(&win->group, (TView *)scroller);

    EXPECT_EQ(scroller->delta.y, 0);

    /* Change scrollbar — this calls tscrollbar_scroll_draw which broadcasts */
    tscrollbar_set_value(vsb, 30);

    /* If the scroller has a proper vtable AND the broadcast reaches it,
     * delta.y should now be 30 */
    EXPECT_EQ(scroller->delta.y, 30);

    teardown_screen();
}
