/*
 * tscrollbar_test.c - Tests for TScrollBar rendering and behavior.
 */
#include "test.h"
#include <tvision/tv.h>

/* Helper: create a group with screen buffer, insert a scrollbar, draw it,
 * and check if the screen buffer has non-zero content at the scrollbar position. */
static void setup_group_with_buffer(TGroup *grp, TRect bounds) {
    tgroup_init(grp, bounds);
    grp->view.state = sfVisible | sfSelected | sfFocused | sfModal | sfExposed;
    grp->buffer = (TScreenCell *)calloc(
        (size_t)bounds.b.x * bounds.b.y, sizeof(TScreenCell));
}

TEST(TScrollBar, VerticalScrollBarShouldDraw)
{
    /* Create a vertical scrollbar (width=1, height=10) */
    TGroup grp;
    setup_group_with_buffer(&grp, tv_rect(0, 0, 20, 15));

    TScrollBar *sb = (TScrollBar *)calloc(1, sizeof(TScrollBar));
    tscrollbar_init(sb, tv_rect(19, 0, 20, 10));
    tscrollbar_set_params(sb, 0, 0, 100, 10, 1);
    tgroup_insert(&grp, (TView *)sb);

    /* Force a draw */
    tview_draw_view((TView *)sb);

    /* Check screen buffer at x=19, y=0 (up arrow position) */
    TScreenCell *cell = &grp.buffer[0 * 20 + 19];
    TStringView text = tcellchar_get_text(&cell->_ch);

    /* The scrollbar should have drawn something non-empty */
    EXPECT_TRUE(text.len > 0);
    /* The cell should have a non-zero attribute (color) */
    EXPECT_TRUE(cell->attr.value != 0);

    /* Check middle cells have the track character */
    TScreenCell *mid = &grp.buffer[5 * 20 + 19];
    TStringView midText = tcellchar_get_text(&mid->_ch);
    EXPECT_TRUE(midText.len > 0);
    EXPECT_TRUE(mid->attr.value != 0);

    /* Check last cell (down arrow) */
    TScreenCell *last = &grp.buffer[9 * 20 + 19];
    TStringView lastText = tcellchar_get_text(&last->_ch);
    EXPECT_TRUE(lastText.len > 0);

    free(grp.buffer);
}

TEST(TScrollBar, HorizontalScrollBarShouldDraw)
{
    TGroup grp;
    setup_group_with_buffer(&grp, tv_rect(0, 0, 30, 5));

    TScrollBar *sb = (TScrollBar *)calloc(1, sizeof(TScrollBar));
    tscrollbar_init(sb, tv_rect(0, 4, 30, 5));
    tscrollbar_set_params(sb, 0, 0, 100, 10, 1);
    tgroup_insert(&grp, (TView *)sb);

    tview_draw_view((TView *)sb);

    /* Check first cell (left arrow) */
    TScreenCell *first = &grp.buffer[4 * 30 + 0];
    EXPECT_TRUE(first->attr.value != 0);

    /* Check last cell (right arrow) */
    TScreenCell *last = &grp.buffer[4 * 30 + 29];
    EXPECT_TRUE(last->attr.value != 0);

    /* Check middle (track) */
    TScreenCell *mid = &grp.buffer[4 * 30 + 15];
    EXPECT_TRUE(mid->attr.value != 0);

    free(grp.buffer);
}

TEST(TScrollBar, DrawShouldUseVtable)
{
    /* Verify scrollbar has its own vtable, not the base TView vtable */
    TScrollBar sb;
    tscrollbar_init(&sb, tv_rect(0, 0, 1, 5));

    TView baseView;
    tview_init(&baseView, tv_rect(0, 0, 1, 1));

    const TViewVTable *sbVt = (const TViewVTable *)sb.view.base.vtable;
    const TViewVTable *baseVt = (const TViewVTable *)baseView.base.vtable;

    ASSERT_TRUE(sbVt != NULL);
    ASSERT_TRUE(sbVt->draw != NULL);
    /* Scrollbar vtable should be DIFFERENT from base TView vtable */
    EXPECT_TRUE(sbVt != baseVt);
    EXPECT_TRUE(sbVt->draw != baseVt->draw);
}

TEST(TScrollBar, HandleEventShouldUseVtable)
{
    TScrollBar sb;
    tscrollbar_init(&sb, tv_rect(0, 0, 1, 5));

    TView baseView;
    tview_init(&baseView, tv_rect(0, 0, 1, 1));

    const TViewVTable *sbVt = (const TViewVTable *)sb.view.base.vtable;
    const TViewVTable *baseVt = (const TViewVTable *)baseView.base.vtable;

    ASSERT_TRUE(sbVt != NULL);
    ASSERT_TRUE(sbVt->handleEvent != NULL);
    EXPECT_TRUE(sbVt->handleEvent != baseVt->handleEvent);
}

TEST(TScrollBar, PaletteShouldBeSet)
{
    TScrollBar sb;
    tscrollbar_init(&sb, tv_rect(0, 0, 1, 5));
    EXPECT_TRUE(sb.view.palette != NULL);
    EXPECT_EQ(sb.view.paletteLen, 3);
}
