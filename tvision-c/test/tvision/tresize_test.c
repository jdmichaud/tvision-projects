/*
 * tresize_test.c - Tests for view resize and buffer overflow prevention.
 *
 * Reproduces heap-buffer-overflow in tvw_L50 when a window's group buffer
 * is too small for the new bounds after a resize/drag operation.
 */
#include "test.h"
#include <tvision/tv.h>

TEST(Resize, WindowResizeShouldNotOverflowGroupBuffer)
{
    /* Reproduce the bug:
     * 1. Create a desktop-like group (80x25) with a screen buffer
     * 2. Create a TWindow (30x10) inside it — window gets its own group buffer
     * 3. Resize the window to 60x20 — the window's group buffer must be
     *    reallocated, otherwise frame draw overflows */

    tscreen_screen_width = 80;
    tscreen_screen_height = 25;
    if (!tscreen_screen_buffer)
        tscreen_screen_buffer = (TScreenCell *)calloc(80 * 25, sizeof(TScreenCell));

    TGroup desktop;
    tgroup_init(&desktop, tv_rect(0, 0, 80, 25));
    desktop.view.state = sfVisible | sfSelected | sfFocused | sfModal | sfExposed;
    desktop.buffer = tscreen_screen_buffer;

    /* Create a small window */
    TWindow *win = (TWindow *)calloc(1, sizeof(TWindow));
    twindow_init(win, tv_rect(5, 3, 35, 13), "Test", 0);
    tgroup_insert(&desktop, (TView *)win);

    /* Window size is 30x10 */
    EXPECT_EQ(win->group.view.size.x, 30);
    EXPECT_EQ(win->group.view.size.y, 10);

    /* The window's group buffer should exist (allocated by tgroup_get_buffer
     * during insert → show → draw) */
    /* Whether it exists depends on ofBuffered being set */

    /* Now resize the window to be much larger — this is what happens
     * when the user drags the bottom-right corner */
    TRect newBounds = tv_rect(5, 3, 70, 22);
    tgroup_change_bounds(&win->group, newBounds);

    /* After resize, the window should be 65x19 */
    EXPECT_EQ(win->group.view.size.x, 65);
    EXPECT_EQ(win->group.view.size.y, 19);

    /* Force a draw — this is where the overflow happened */
    tview_draw_view((TView *)win);

    /* If we get here without ASAN crash, the buffer was properly handled */
    EXPECT_TRUE(1);

    /* Cleanup — don't free screen_buffer since we set it manually */
    desktop.buffer = NULL;
    free(tscreen_screen_buffer);
    tscreen_screen_buffer = NULL;
}

TEST(Resize, WindowFrameDrawAfterGrowShouldNotOverflow)
{
    /* More targeted test: create window, get its buffer, grow it,
     * draw the frame — the frame writes to the group buffer */
    tscreen_screen_width = 80;
    tscreen_screen_height = 25;
    if (!tscreen_screen_buffer)
        tscreen_screen_buffer = (TScreenCell *)calloc(80 * 25, sizeof(TScreenCell));

    TGroup desktop;
    tgroup_init(&desktop, tv_rect(0, 0, 80, 25));
    desktop.view.state = sfVisible | sfSelected | sfFocused | sfModal | sfExposed;
    desktop.buffer = tscreen_screen_buffer;

    TWindow *win = (TWindow *)calloc(1, sizeof(TWindow));
    twindow_init(win, tv_rect(1, 1, 40, 12), "Grow Test", 0);
    tgroup_insert(&desktop, (TView *)win);

    /* Simulate what tview_drag_view does: locate to new larger bounds */
    TRect bigger = tv_rect(1, 1, 75, 23);
    tview_locate((TView *)win, &bigger);

    EXPECT_EQ(win->group.view.size.x, 74);
    EXPECT_EQ(win->group.view.size.y, 22);

    /* Draw frame — this writes into the window's group buffer.
     * If the buffer wasn't reallocated, this overflows. */
    if (win->frame)
        tview_draw_view((TView *)win->frame);

    EXPECT_TRUE(1);

    desktop.buffer = NULL;
    free(tscreen_screen_buffer);
    tscreen_screen_buffer = NULL;
}
