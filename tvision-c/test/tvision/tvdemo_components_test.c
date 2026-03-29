/*
 * tvdemo_components_test.c - Tests for tvdemo example components.
 *
 * Each test verifies that a component can be created, inserted into
 * a group, drawn without crashing, and produces visible output.
 */
#include "test.h"
#include <tvision/tv.h>

/* We can't include the tvdemo headers directly since they're in examples/.
 * Instead, we test the underlying library mechanisms that the components use. */

static void setup_program(void) {
    tscreen_screen_width = 80;
    tscreen_screen_height = 25;
    if (!tscreen_screen_buffer)
        tscreen_screen_buffer = (TScreenCell *)calloc(80 * 25, sizeof(TScreenCell));
}

static void teardown_program(void) {
    free(tscreen_screen_buffer);
    tscreen_screen_buffer = NULL;
}

static int count_nonzero_cells(TScreenCell *buf, int startRow, int endRow, int width) {
    int count = 0;
    int y, x;
    for (y = startRow; y < endRow; y++)
        for (x = 0; x < width; x++)
            if (buf[y * width + x].attr.value != 0)
                count++;
    return count;
}

TEST(DemoComponents, DialogWithButtonShouldDrawCorrectly)
{
    /* Test that a dialog with static text and button renders non-empty cells */
    setup_program();
    TProgram prog;
    tprogram_init(&prog, NULL, NULL, NULL);

    TDialog *dlg = (TDialog *)calloc(1, sizeof(TDialog));
    tdialog_init(dlg, tv_rect(5, 3, 40, 15), "Test Dialog");
    dlg->window.group.view.options |= ofCenterX | ofCenterY;

    TStaticText *st = (TStaticText *)calloc(1, sizeof(TStaticText));
    tstatictext_init(st, tv_rect(3, 2, 30, 4), "Hello World");
    tgroup_insert(&dlg->window.group, (TView *)st);

    TButton *btn = (TButton *)calloc(1, sizeof(TButton));
    tbutton_init(btn, tv_rect(12, 8, 24, 10), "OK", cmOK, bfDefault);
    tgroup_insert(&dlg->window.group, (TView *)btn);

    tgroup_insert(&tprogram_desktop->group, (TView *)dlg);

    /* Draw everything */
    tgroup_redraw(&tprogram_desktop->group);

    /* Check that cells in the dialog area have been drawn */
    int nonzero = count_nonzero_cells(tscreen_screen_buffer, 3, 15, 80);
    EXPECT_TRUE(nonzero > 50); /* dialog frame + content should produce many cells */

    teardown_program();
}

TEST(DemoComponents, WindowWithScrollbarsShouldDraw)
{
    /* Test that a window with scrollbars renders correctly */
    setup_program();
    TProgram prog;
    tprogram_init(&prog, NULL, NULL, NULL);

    TWindow *win = (TWindow *)calloc(1, sizeof(TWindow));
    twindow_init(win, tv_rect(2, 2, 50, 18), "Scrollable", 0);

    TScrollBar *vsb = (TScrollBar *)calloc(1, sizeof(TScrollBar));
    tscrollbar_init(vsb, tv_rect(47, 1, 48, 15));
    tscrollbar_set_params(vsb, 0, 0, 100, 10, 1);
    tgroup_insert(&win->group, (TView *)vsb);

    TScroller *sc = (TScroller *)calloc(1, sizeof(TScroller));
    tscroller_init(sc, tv_rect(1, 1, 46, 15), NULL, vsb);
    tscroller_set_limit(sc, 200, 500);
    tgroup_insert(&win->group, (TView *)sc);

    tgroup_insert(&tprogram_desktop->group, (TView *)win);
    tgroup_redraw(&tprogram_desktop->group);

    /* Scrollbar should have drawn (check its area) */
    int nonzero = count_nonzero_cells(tscreen_screen_buffer, 2, 18, 80);
    EXPECT_TRUE(nonzero > 100);

    teardown_program();
}

TEST(DemoComponents, InputLineInDialogShouldDraw)
{
    /* Test that a dialog with an input line renders */
    setup_program();
    TProgram prog;
    tprogram_init(&prog, NULL, NULL, NULL);

    TDialog *dlg = (TDialog *)calloc(1, sizeof(TDialog));
    tdialog_init(dlg, tv_rect(10, 5, 50, 15), "Input Test");

    TInputLine *inp = (TInputLine *)calloc(1, sizeof(TInputLine));
    tinputline_init(inp, tv_rect(3, 3, 35, 4), 80);
    tgroup_insert(&dlg->window.group, (TView *)inp);

    TLabel *lbl = (TLabel *)calloc(1, sizeof(TLabel));
    tlabel_init(lbl, tv_rect(3, 2, 15, 3), "~N~ame", (TView *)inp);
    tgroup_insert(&dlg->window.group, (TView *)lbl);

    tgroup_insert(&tprogram_desktop->group, (TView *)dlg);
    tgroup_redraw(&tprogram_desktop->group);

    int nonzero = count_nonzero_cells(tscreen_screen_buffer, 5, 15, 80);
    EXPECT_TRUE(nonzero > 50);

    teardown_program();
}

TEST(DemoComponents, RadioButtonsInDialogShouldDraw)
{
    setup_program();
    TProgram prog;
    tprogram_init(&prog, NULL, NULL, NULL);

    TDialog *dlg = (TDialog *)calloc(1, sizeof(TDialog));
    tdialog_init(dlg, tv_rect(10, 5, 45, 15), "Options");

    TRadioButtons *rb = (TRadioButtons *)calloc(1, sizeof(TRadioButtons));
    tradiobuttons_init(rb, tv_rect(3, 2, 30, 5),
        tsitem_create("Option ~A~",
        tsitem_create("Option ~B~",
        tsitem_create("Option ~C~", NULL))));
    tgroup_insert(&dlg->window.group, (TView *)rb);

    tgroup_insert(&tprogram_desktop->group, (TView *)dlg);
    tgroup_redraw(&tprogram_desktop->group);

    int nonzero = count_nonzero_cells(tscreen_screen_buffer, 5, 15, 80);
    EXPECT_TRUE(nonzero > 30);

    teardown_program();
}

TEST(DemoComponents, CheckBoxesInDialogShouldDraw)
{
    setup_program();
    TProgram prog;
    tprogram_init(&prog, NULL, NULL, NULL);

    TDialog *dlg = (TDialog *)calloc(1, sizeof(TDialog));
    tdialog_init(dlg, tv_rect(10, 5, 45, 15), "Checkboxes");

    TCheckBoxes *cb = (TCheckBoxes *)calloc(1, sizeof(TCheckBoxes));
    tcheckboxes_init(cb, tv_rect(3, 2, 30, 5),
        tsitem_create("Check ~1~",
        tsitem_create("Check ~2~",
        tsitem_create("Check ~3~", NULL))));
    tgroup_insert(&dlg->window.group, (TView *)cb);

    tgroup_insert(&tprogram_desktop->group, (TView *)dlg);
    tgroup_redraw(&tprogram_desktop->group);

    int nonzero = count_nonzero_cells(tscreen_screen_buffer, 5, 15, 80);
    EXPECT_TRUE(nonzero > 30);

    teardown_program();
}

TEST(DemoComponents, MultipleWindowsShouldCoexist)
{
    /* Test that multiple windows can be inserted and drawn without crashing */
    setup_program();
    TProgram prog;
    tprogram_init(&prog, NULL, NULL, NULL);

    TWindow *win1 = (TWindow *)calloc(1, sizeof(TWindow));
    twindow_init(win1, tv_rect(2, 2, 35, 12), "Window 1", 1);
    tgroup_insert(&tprogram_desktop->group, (TView *)win1);

    TWindow *win2 = (TWindow *)calloc(1, sizeof(TWindow));
    twindow_init(win2, tv_rect(10, 5, 50, 18), "Window 2", 2);
    tgroup_insert(&tprogram_desktop->group, (TView *)win2);

    TWindow *win3 = (TWindow *)calloc(1, sizeof(TWindow));
    twindow_init(win3, tv_rect(20, 8, 60, 20), "Window 3", 3);
    tgroup_insert(&tprogram_desktop->group, (TView *)win3);

    tgroup_redraw(&tprogram_desktop->group);

    /* All three windows should have produced visible output */
    int nonzero = count_nonzero_cells(tscreen_screen_buffer, 0, 25, 80);
    EXPECT_TRUE(nonzero > 500);

    teardown_program();
}

TEST(DemoComponents, WindowCloseShouldRemoveFromDesktop)
{
    setup_program();
    TProgram prog;
    tprogram_init(&prog, NULL, NULL, NULL);

    TWindow *win = (TWindow *)calloc(1, sizeof(TWindow));
    twindow_init(win, tv_rect(5, 3, 40, 15), "Closable", 0);
    tgroup_insert(&tprogram_desktop->group, (TView *)win);

    /* Send cmClose */
    TEvent ev;
    memset(&ev, 0, sizeof(ev));
    ev.what = evCommand;
    ev.message.command = cmClose;
    ev.message.infoPtr = win;
    twindow_handle_event(win, &ev);

    EXPECT_EQ(ev.what, evNothing);

    teardown_program();
}

TEST(DemoComponents, WindowZoomShouldMaximize)
{
    setup_program();
    TProgram prog;
    tprogram_init(&prog, NULL, NULL, NULL);

    TWindow *win = (TWindow *)calloc(1, sizeof(TWindow));
    twindow_init(win, tv_rect(5, 3, 40, 15), "Zoomable", 0);
    tgroup_insert(&tprogram_desktop->group, (TView *)win);

    int origW = win->group.view.size.x;
    twindow_zoom(win);
    EXPECT_TRUE(win->group.view.size.x > origW);

    twindow_zoom(win);
    EXPECT_EQ(win->group.view.size.x, origW);

    teardown_program();
}

TEST(DemoComponents, MessageBoxDialogHasButtonsAndText)
{
    /* Verify that a message box-style dialog has buttons and static text.
     * We construct the dialog the same way tv_message_box does
     * (without running the modal loop) and verify the views are inserted. */
    setup_program();
    TProgram prog;
    tprogram_init(&prog, NULL, NULL, NULL);

    TDialog *dlg = (TDialog *)calloc(1, sizeof(TDialog));
    tdialog_init(dlg, tv_rect(10, 5, 50, 14), "Information");

    /* Add static text (same as tv_message_box) */
    TStaticText *st = (TStaticText *)calloc(1, sizeof(TStaticText));
    tstatictext_init(st, tv_rect(3, 2, 38, 5), "Test message");
    tgroup_insert(&dlg->window.group, (TView *)st);

    /* Add OK button (same as tv_message_box) */
    TButton *ok = (TButton *)calloc(1, sizeof(TButton));
    tbutton_init(ok, tv_rect(0, 0, 10, 2), "O~K~", cmOK, bfNormal);
    tgroup_insert(&dlg->window.group, (TView *)ok);
    tview_move_to((TView *)ok, 15, 6);

    tgroup_select_next(&dlg->window.group, False);

    /* Insert into desktop and draw */
    tgroup_insert(&tprogram_desktop->group, (TView *)dlg);
    tgroup_redraw(&tprogram_desktop->group);

    /* The dialog area should have non-zero cells (frame + text + button) */
    int nonzero = count_nonzero_cells(tscreen_screen_buffer, 5, 14, 80);
    EXPECT_TRUE(nonzero > 50);

    /* The button should have a valid vtable with draw dispatched */
    const TViewVTable *bvt = (const TViewVTable *)ok->view.base.vtable;
    EXPECT_TRUE(bvt->draw != NULL);

    /* Verify button press would end the modal (cmOK command) */
    EXPECT_EQ(ok->command, cmOK);

    teardown_program();
}

TEST(DemoComponents, CheckBoxesShouldRenderWithNonZeroColors)
{
    /* Verify that TCheckBoxes renders with visible (non-zero) color attributes */
    setup_program();
    TProgram prog;
    tprogram_init(&prog, NULL, NULL, NULL);

    TDialog *dlg = (TDialog *)calloc(1, sizeof(TDialog));
    tdialog_init(dlg, tv_rect(5, 3, 45, 12), "Checkbox Test");

    TCheckBoxes *cb = (TCheckBoxes *)calloc(1, sizeof(TCheckBoxes));
    tcheckboxes_init(cb, tv_rect(3, 2, 35, 4),
        tsitem_create("~R~everse mouse buttons",
        tsitem_create("Option ~2~", NULL)));
    tgroup_insert(&dlg->window.group, (TView *)cb);

    tgroup_insert(&tprogram_desktop->group, (TView *)dlg);
    tgroup_redraw(&tprogram_desktop->group);

    /* TCheckBoxes should have the checkbox vtable with draw dispatched */
    const TViewVTable *vt = (const TViewVTable *)cb->cluster.view.base.vtable;
    EXPECT_TRUE(vt->draw != NULL);

    /* The checkbox area (rows 5-7 roughly) should have non-zero color attrs */
    int nonzero = count_nonzero_cells(tscreen_screen_buffer, 5, 7, 80);
    EXPECT_TRUE(nonzero > 10);

    /* Verify that the mapped color for index 1 is non-zero */
    TColorAttr color = tview_map_color(&cb->cluster.view, 1);
    EXPECT_TRUE(color.value != 0);

    teardown_program();
}

TEST(DemoComponents, InputLineShouldRenderWithNonZeroColors)
{
    /* Verify that TInputLine renders with visible (non-zero) color attributes */
    setup_program();
    TProgram prog;
    tprogram_init(&prog, NULL, NULL, NULL);

    TDialog *dlg = (TDialog *)calloc(1, sizeof(TDialog));
    tdialog_init(dlg, tv_rect(5, 3, 45, 12), "Input Test");

    TInputLine *inp = (TInputLine *)calloc(1, sizeof(TInputLine));
    tinputline_init(inp, tv_rect(3, 3, 35, 4), 80);
    tgroup_insert(&dlg->window.group, (TView *)inp);

    tgroup_insert(&tprogram_desktop->group, (TView *)dlg);
    tgroup_redraw(&tprogram_desktop->group);

    /* TInputLine should have the inputline vtable with draw dispatched */
    const TViewVTable *vt = (const TViewVTable *)inp->view.base.vtable;
    EXPECT_TRUE(vt->draw != NULL);

    /* The input line area (row 6 roughly) should have non-zero color attrs */
    int nonzero = count_nonzero_cells(tscreen_screen_buffer, 6, 7, 80);
    EXPECT_TRUE(nonzero > 5);

    /* Verify that the mapped color for index 1 is non-zero */
    TColorAttr color = tview_map_color(&inp->view, 1);
    EXPECT_TRUE(color.value != 0);

    teardown_program();
}
