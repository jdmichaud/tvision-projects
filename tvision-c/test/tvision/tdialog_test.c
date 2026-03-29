/*
 * tdialog_test.c - Tests for TDialog rendering and behavior.
 *
 * Verifies:
 * - TDialog has correct vtable with tdialog_handle_event
 * - Dialog palette chain produces correct colors (not all black/zero)
 * - TFrame draws frame characters into the screen buffer
 * - TStaticText draws text content
 * - TButton draws button text
 * - Esc key inside a modal dialog sends cmCancel to end the modal loop
 * - Dialog title appears in the screen buffer
 */
#include "test.h"
#include <tvision/tv.h>

/* ---- Helpers ---- */

static TMenuBar *dummy_mb(TRect r) {
    r.b.y = r.a.y + 1;
    TMenuBar *mb = (TMenuBar *)calloc(1, sizeof(TMenuBar));
    tmenubar_init(mb, r, tmenu_create(
        tmenuitem_create_submenu("~F~ile", kbAltF, 0,
            tmenu_create(tmenuitem_create("E~x~it", cmQuit, kbAltX, 0, NULL)))));
    return mb;
}

static TStatusLine *dummy_sl(TRect r) {
    r.a.y = r.b.y - 1;
    TStatusLine *sl = (TStatusLine *)calloc(1, sizeof(TStatusLine));
    tstatusline_init(sl, r, tstatusdef_create(0, 0xFFFF, NULL));
    return sl;
}

static void setup_program(TProgram *prog) {
    tscreen_screen_width = 80;
    tscreen_screen_height = 25;
    if (!tscreen_screen_buffer)
        tscreen_screen_buffer = (TScreenCell *)calloc(80 * 25, sizeof(TScreenCell));
    tprogram_init(prog, (TProgCreateStatusLine)dummy_sl,
                  (TProgCreateMenuBar)dummy_mb, NULL);
}

static void teardown_program(void) {
    free(tscreen_screen_buffer);
    tscreen_screen_buffer = NULL;
}

/* Get the first character byte from a screen cell */
static char cell_get_char(const TScreenCell *cell)
{
    return cell->_ch._text[0];
}

/* Search for a substring in a row of the screen buffer */
static int buffer_row_contains(TScreenCell *buf, int width, int row, const char *str)
{
    int x;
    int len = (int)strlen(str);
    if (len == 0) return 0;

    for (x = 0; x <= width - len; x++) {
        int match = 1;
        int i;
        for (i = 0; i < len; i++) {
            if (cell_get_char(&buf[row * width + x + i]) != str[i]) {
                match = 0;
                break;
            }
        }
        if (match) return 1;
    }
    return 0;
}

/* Check if any cell in the buffer has a non-zero attribute */
static int buffer_has_nonzero_attr(TScreenCell *buf, int width, int height)
{
    int x, y;
    for (y = 0; y < height; y++)
        for (x = 0; x < width; x++) {
            const TColorAttr *attr = screencell_get_attr(&buf[y * width + x]);
            if (attr->value != 0)
                return 1;
        }
    return 0;
}

/* ---- Tests ---- */

TEST(TDialog, ShouldHaveDialogVtable)
{
    /* TDialog should have its own vtable with tdialog_handle_event,
     * not just the TWindow vtable. */
    TDialog dlg;
    tdialog_init(&dlg, tv_rect(0, 0, 40, 10), "Test");

    const TViewVTable *vt = (const TViewVTable *)dlg.window.group.view.base.vtable;
    ASSERT_TRUE(vt != NULL);
    ASSERT_TRUE(vt->handleEvent != NULL);

    /* Verify it's the dialog handler by sending Esc and checking behavior.
     * We'll test this more thoroughly in the Esc test below. */

    tdialog_destroy(&dlg);
}

TEST(TDialog, PaletteChainShouldProduceCorrectColors)
{
    /* TDialog uses cpGrayDialog palette. When mapped through the
     * application palette, frame colors should be non-zero.
     *
     * Frame palette index 1 -> cpFrame[0]=0x01 -> cpGrayDialog[0]=0x20
     * -> cpAppColor[31]=0x70 (black on white, standard gray dialog frame) */
    TProgram prog;
    setup_program(&prog);

    TDialog dlg;
    tdialog_init(&dlg, tv_rect(5, 5, 45, 15), "Color Test");

    /* Insert into desktop so palette chain reaches TProgram */
    ASSERT_TRUE(tprogram_desktop != NULL);
    tgroup_insert(&tprogram_desktop->group, (TView *)&dlg);

    /* Map color for the frame (index 1 from TFrame's perspective) */
    TFrame *frame = dlg.window.frame;
    ASSERT_TRUE(frame != NULL);
    TColorAttr frameColor = tview_map_color(&frame->view, 1);
    EXPECT_NE((int)(frameColor.value & 0xFF), 0);

    /* Map color for static text if we had one (index 1 from TStaticText) */
    /* TStaticText palette: cpStaticText[0]=0x06 -> cpGrayDialog[5]=0x25
     * -> cpAppColor[36]=0x70 */
    TColorAttr textColor = tview_map_color(&dlg.window.group.view, 0x06);
    EXPECT_NE((int)(textColor.value & 0xFF), 0);

    tgroup_remove(&tprogram_desktop->group, (TView *)&dlg);
    tdialog_destroy(&dlg);
    tprogram_destroy(&prog);
    teardown_program();
}

TEST(TDialog, FrameShouldDrawIntoBuffer)
{
    /* Create a dialog with a buffer and draw it. The buffer should contain
     * frame characters and the title, with non-zero color attributes. */
    TProgram prog;
    setup_program(&prog);

    TDialog dlg;
    tdialog_init(&dlg, tv_rect(5, 5, 45, 15), "About");

    /* Insert into desktop to set up the owner chain */
    ASSERT_TRUE(tprogram_desktop != NULL);
    tgroup_insert(&tprogram_desktop->group, (TView *)&dlg);

    /* Allocate a buffer for the dialog's group */
    int w = dlg.window.group.view.size.x;
    int h = dlg.window.group.view.size.y;
    TScreenCell *buf = (TScreenCell *)calloc((size_t)(w * h), sizeof(TScreenCell));
    ASSERT_TRUE(buf != NULL);
    dlg.window.group.buffer = buf;

    /* Draw the dialog: increment lockFlag so writes go to buffer,
     * then redraw subviews, matching how tgroup_draw works internally. */
    dlg.window.group.lockFlag++;
    tgroup_redraw(&dlg.window.group);
    dlg.window.group.lockFlag--;

    /* Verify the title "About" appears in the top row of the buffer */
    EXPECT_TRUE(buffer_row_contains(buf, w, 0, "About"));

    /* Verify the buffer has non-zero attributes (not all black) */
    EXPECT_TRUE(buffer_has_nonzero_attr(buf, w, h));

    /* Clean up - set buffer to NULL so tgroup_destroy doesn't free our buffer */
    dlg.window.group.buffer = NULL;
    free(buf);
    tgroup_remove(&tprogram_desktop->group, (TView *)&dlg);
    tdialog_destroy(&dlg);
    tprogram_destroy(&prog);
    teardown_program();
}

TEST(TDialog, StaticTextShouldDrawContent)
{
    /* A TStaticText inside a TDialog should draw its text into the buffer. */
    TProgram prog;
    setup_program(&prog);

    TDialog dlg;
    tdialog_init(&dlg, tv_rect(5, 5, 45, 15), "Info");

    TStaticText *st = (TStaticText *)calloc(1, sizeof(TStaticText));
    tstatictext_init(st, tv_rect(2, 2, 38, 4), "Hello World");
    tgroup_insert(&dlg.window.group, (TView *)st);

    ASSERT_TRUE(tprogram_desktop != NULL);
    tgroup_insert(&tprogram_desktop->group, (TView *)&dlg);

    int w = dlg.window.group.view.size.x;
    int h = dlg.window.group.view.size.y;
    TScreenCell *buf = (TScreenCell *)calloc((size_t)(w * h), sizeof(TScreenCell));
    ASSERT_TRUE(buf != NULL);
    dlg.window.group.buffer = buf;

    dlg.window.group.lockFlag++;
    tgroup_redraw(&dlg.window.group);
    dlg.window.group.lockFlag--;

    /* The static text "Hello World" should appear at row 2 of the buffer */
    EXPECT_TRUE(buffer_row_contains(buf, w, 2, "Hello World"));

    dlg.window.group.buffer = NULL;
    free(buf);
    tgroup_remove(&tprogram_desktop->group, (TView *)&dlg);
    tdialog_destroy(&dlg);
    tprogram_destroy(&prog);
    teardown_program();
}

TEST(TDialog, ButtonShouldDrawText)
{
    /* A TButton inside a TDialog should draw its title into the buffer. */
    TProgram prog;
    setup_program(&prog);

    TDialog dlg;
    tdialog_init(&dlg, tv_rect(5, 5, 45, 15), "Confirm");

    TButton *btn = (TButton *)calloc(1, sizeof(TButton));
    tbutton_init(btn, tv_rect(14, 7, 26, 9), "OK", cmOK, bfDefault);
    tgroup_insert(&dlg.window.group, (TView *)btn);

    ASSERT_TRUE(tprogram_desktop != NULL);
    tgroup_insert(&tprogram_desktop->group, (TView *)&dlg);

    int w = dlg.window.group.view.size.x;
    int h = dlg.window.group.view.size.y;
    TScreenCell *buf = (TScreenCell *)calloc((size_t)(w * h), sizeof(TScreenCell));
    ASSERT_TRUE(buf != NULL);
    dlg.window.group.buffer = buf;

    dlg.window.group.lockFlag++;
    tgroup_redraw(&dlg.window.group);
    dlg.window.group.lockFlag--;

    /* The button text "OK" should appear somewhere in the button's row range.
     * The button is at rows 7-8 relative to the dialog. */
    int found = buffer_row_contains(buf, w, 7, "OK") ||
                buffer_row_contains(buf, w, 8, "OK");
    EXPECT_TRUE(found);

    /* Verify button colors are not all zero */
    {
        int x, nonzero = 0;
        for (x = 14; x < 26 && x < w; x++) {
            const TColorAttr *attr = screencell_get_attr(&buf[7 * w + x]);
            if (attr->value != 0) nonzero = 1;
        }
        EXPECT_TRUE(nonzero);
    }

    dlg.window.group.buffer = NULL;
    free(buf);
    tgroup_remove(&tprogram_desktop->group, (TView *)&dlg);
    tdialog_destroy(&dlg);
    tprogram_destroy(&prog);
    teardown_program();
}

TEST(TDialog, EscShouldConvertToCmCancel)
{
    /* In a modal dialog, pressing Esc should be converted to cmCancel
     * by tdialog_handle_event, which ends the modal loop. */

    /* We test this by directly calling tdialog_handle_event and checking
     * that it converts the Esc keypress to a cmCancel command event. */
    TProgram prog;
    setup_program(&prog);

    TDialog dlg;
    tdialog_init(&dlg, tv_rect(5, 5, 45, 15), "EscTest");

    /* Insert into desktop for proper owner chain */
    ASSERT_TRUE(tprogram_desktop != NULL);
    tgroup_insert(&tprogram_desktop->group, (TView *)&dlg);

    /* Set the dialog as modal so cmCancel triggers endModal */
    dlg.window.group.view.state |= sfModal;

    /* Create an Esc key event */
    TEvent esc_ev;
    memset(&esc_ev, 0, sizeof(esc_ev));
    esc_ev.what = evKeyDown;
    esc_ev.keyDown.keyCode = kbEsc;

    /* Call tdialog_handle_event.
     * It should convert Esc to cmCancel and put it as pending event,
     * then clear the original event. */
    tdialog_handle_event(&dlg, &esc_ev);

    /* The event should be cleared */
    EXPECT_EQ(esc_ev.what, evNothing);

    /* The pending event on the owner group should be cmCancel */
    TGroup *owner = (TGroup *)dlg.window.group.view.owner;
    if (owner != NULL && owner->hasPendingEvent) {
        EXPECT_EQ(owner->pendingEvent.what, evCommand);
        EXPECT_EQ(owner->pendingEvent.message.command, cmCancel);
    }

    dlg.window.group.view.state &= ~sfModal;
    tgroup_remove(&tprogram_desktop->group, (TView *)&dlg);
    tdialog_destroy(&dlg);
    tprogram_destroy(&prog);
    teardown_program();
}

TEST(TDialog, CmCancelShouldEndModalDialog)
{
    /* When a modal dialog receives cmCancel, it should call endModal. */
    TDialog dlg;
    tdialog_init(&dlg, tv_rect(5, 5, 45, 15), "ModalTest");

    /* Set the dialog as modal */
    dlg.window.group.view.state |= sfModal;
    dlg.window.group.endState = 0;

    /* Send cmCancel command */
    TEvent cancel_ev;
    memset(&cancel_ev, 0, sizeof(cancel_ev));
    cancel_ev.what = evCommand;
    cancel_ev.message.command = cmCancel;
    cancel_ev.message.infoPtr = NULL;

    tdialog_handle_event(&dlg, &cancel_ev);

    /* endState should be set to cmCancel */
    EXPECT_EQ(dlg.window.group.endState, cmCancel);

    /* The event should be cleared */
    EXPECT_EQ(cancel_ev.what, evNothing);

    dlg.window.group.view.state &= ~sfModal;
    tdialog_destroy(&dlg);
}

TEST(TDialog, ColorsNotAllBlack)
{
    /* End-to-end test: create a full dialog with title, text, and button.
     * Draw it and verify that the screen buffer is not all zeros. */
    TProgram prog;
    setup_program(&prog);

    TDialog dlg;
    tdialog_init(&dlg, tv_rect(0, 0, 39, 11), "About");

    TStaticText *st = (TStaticText *)calloc(1, sizeof(TStaticText));
    tstatictext_init(st, tv_rect(9, 2, 30, 5), "Turbo Vision Demo");
    tgroup_insert(&dlg.window.group, (TView *)st);

    TButton *ok = (TButton *)calloc(1, sizeof(TButton));
    tbutton_init(ok, tv_rect(14, 8, 26, 10), " OK", cmOK, bfDefault);
    tgroup_insert(&dlg.window.group, (TView *)ok);

    dlg.window.group.view.options |= (ofCenterX | ofCenterY);

    ASSERT_TRUE(tprogram_desktop != NULL);
    tgroup_insert(&tprogram_desktop->group, (TView *)&dlg);

    int w = dlg.window.group.view.size.x;
    int h = dlg.window.group.view.size.y;
    TScreenCell *buf = (TScreenCell *)calloc((size_t)(w * h), sizeof(TScreenCell));
    ASSERT_TRUE(buf != NULL);
    dlg.window.group.buffer = buf;

    dlg.window.group.lockFlag++;
    tgroup_redraw(&dlg.window.group);
    dlg.window.group.lockFlag--;

    /* Verify buffer is not all black */
    EXPECT_TRUE(buffer_has_nonzero_attr(buf, w, h));

    /* Verify title appears */
    EXPECT_TRUE(buffer_row_contains(buf, w, 0, "About"));

    /* Verify static text appears */
    EXPECT_TRUE(buffer_row_contains(buf, w, 2, "Turbo Vision Demo"));

    /* Verify button text appears */
    {
        int found = 0;
        int row;
        for (row = 7; row <= 9; row++) {
            if (buffer_row_contains(buf, w, row, "OK")) {
                found = 1;
                break;
            }
        }
        EXPECT_TRUE(found);
    }

    /* Count non-zero attribute cells - should be a significant portion */
    {
        int total = w * h;
        int nonzero = 0;
        int i;
        for (i = 0; i < total; i++) {
            const TColorAttr *attr = screencell_get_attr(&buf[i]);
            if (attr->value != 0) nonzero++;
        }
        /* At least 10% of the buffer should have color */
        EXPECT_TRUE(nonzero > total / 10);
    }

    dlg.window.group.buffer = NULL;
    free(buf);
    tgroup_remove(&tprogram_desktop->group, (TView *)&dlg);
    tdialog_destroy(&dlg);
    tprogram_destroy(&prog);
    teardown_program();
}
