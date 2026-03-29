/*
 * teditor_test.c - Tests for TEditor
 */
#include "test.h"
#include "test_charops.h"
#include <tvision/tv.h>

/* Event helper functions */
static TEvent keyDownEv(ushort keyCode, ushort controlKeyState)
{
    TEvent ev;
    memset(&ev, 0, sizeof(ev));
    ev.what = evKeyDown;
    ev.keyDown.keyCode = keyCode;
    ev.keyDown.controlKeyState = controlKeyState;
    return ev;
}

static TEvent __attribute__((unused)) messageEv(ushort what, ushort command)
{
    TEvent ev;
    memset(&ev, 0, sizeof(ev));
    ev.what = what;
    ev.message.command = command;
    ev.message.infoPtr = NULL;
    return ev;
}

/* DrawableTestGroup: a TGroup that maps palette indices directly */
typedef struct {
    TGroup group;
} DrawableTestGroup;

static TColorAttr drawable_map_color(TView *self, uchar i)
{
    (void)self;
    return tv_colorattr(i);
}

/* Custom vtable for DrawableTestGroup */
static const TGroupVTable drawable_group_vtable = {
    {
        { (void (*)(TObject *))tgroup_destroy },
        (void (*)(TView *, TEvent *))tgroup_handle_event,
        (void (*)(TView *))tgroup_draw,
        (void (*)(TView *, ushort, Boolean))tgroup_set_state,
        drawable_map_color,
        NULL, /* changeBounds */
        (void (*)(TView *))tgroup_destroy,
        NULL, NULL,
        (void (*)(TView *, TEvent *))tgroup_get_event,
        (void (*)(TView *, TEvent *))tgroup_put_event,
        NULL,
        NULL
    },
    tgroup_get_buffer,
    tgroup_release_buffer
};

static void drawable_group_init(DrawableTestGroup *self, TRect bounds)
{
    tgroup_init(&self->group, bounds);
    self->group.view.base.vtable = (const TObjectVTable *)&drawable_group_vtable;
}

/* ---- Test: ShouldDetectAndConvertLineEndingsWhenInsertingText ---- */
TEST(TEditor, ShouldDetectAndConvertLineEndingsWhenInsertingText)
{
    struct {
        const char *initialText;
        size_t initialLen;
        const char *textToInsert;
        size_t insertLen;
        const char *expectedBuf;
        size_t expectedBufLen;
        int expectedLineEnding;
    } testCases[] = {
        { "a\nb\n", 4, "c\n", 2, "a\nb\nc\n", 6, eolLf },
        { "a\r\nb\r\n", 6, "c\n", 2, "a\r\nb\r\nc\r\n", 9, eolCrLf },
        { "a\nb\n", 4, "c\r\n", 3, "a\nb\nc\n", 6, eolLf },
        { "a\rb\r", 4, "c\n", 2, "a\rb\rc\r", 6, eolCr },
        { "a", 1, "\nb", 2, "a\r\nb", 4, eolCrLf },
    };

    int numCases = (int)(sizeof(testCases) / sizeof(testCases[0]));
    for (int tc = 0; tc < numCases; ++tc) {
        TEditor *editor = (TEditor *)calloc(1, sizeof(TEditor));
        ASSERT_TRUE(editor != NULL);
        teditor_init(editor, tv_rect(0, 0, 0, 0), NULL, NULL, NULL, 256);

        /* Place initial text at the end of the buffer (after the gap) */
        size_t initLen = testCases[tc].initialLen;
        memcpy(&editor->buffer[editor->bufSize - initLen],
               testCases[tc].initialText, initLen);
        teditor_set_buf_len(editor, (uint)initLen);
        teditor_set_cur_ptr(editor, editor->bufLen, 0);

        /* Insert new text */
        teditor_insert_text(editor, testCases[tc].textToInsert,
                            (uint)testCases[tc].insertLen, False);

        /* Since cursor is at end, text is at the start of the buffer */
        EXPECT_EQ((long long)editor->bufLen, (long long)testCases[tc].expectedBufLen);
        EXPECT_EQ(memcmp(editor->buffer, testCases[tc].expectedBuf,
                         testCases[tc].expectedBufLen), 0);
        EXPECT_EQ(editor->lineEndingType, testCases[tc].expectedLineEnding);

        teditor_destroy(editor);
        free(editor);
    }
}

/* ---- Test: ShouldInsertNewLinesProperly ---- */
TEST(TEditor, ShouldInsertNewLinesProperly)
{
    struct {
        TEditorLineEndingType lineEndingType;
        const char *expected;
        size_t expectedLen;
    } testCases[] = {
        { eolCrLf, "\r\n", 2 },
        { eolLf, "\n", 1 },
        { eolCr, "\r", 1 },
    };

    int numCases = (int)(sizeof(testCases) / sizeof(testCases[0]));
    for (int tc = 0; tc < numCases; ++tc) {
        TEditor *editor = (TEditor *)calloc(1, sizeof(TEditor));
        ASSERT_TRUE(editor != NULL);
        teditor_init(editor, tv_rect(0, 0, 0, 0), NULL, NULL, NULL, 256);

        editor->lineEndingType = testCases[tc].lineEndingType;
        teditor_new_line(editor);

        EXPECT_EQ((long long)editor->bufLen, (long long)testCases[tc].expectedLen);
        EXPECT_EQ(memcmp(editor->buffer, testCases[tc].expected,
                         testCases[tc].expectedLen), 0);

        teditor_destroy(editor);
        free(editor);
    }
}

/* ---- Test: ShouldDrawTextAndPlaceCursorCorrectly ---- */
TEST(TEditor, ShouldDrawTextAndPlaceCursorCorrectly)
{
    test_charops_init();

    /* Test case 0: Tabulators with horizontal scroll */
    {
        TRect bounds = tv_rect(0, 0, 3, 1);
        const char *text = "\ta";
        size_t textLen = 2;
        TPoint delta;
        delta.x = 6;
        delta.y = 0;

        TEditor *editor = (TEditor *)calloc(1, sizeof(TEditor));
        ASSERT_TRUE(editor != NULL);
        teditor_init(editor, bounds, NULL, NULL, NULL, 256);

        DrawableTestGroup *group = (DrawableTestGroup *)calloc(1, sizeof(DrawableTestGroup));
        ASSERT_TRUE(group != NULL);
        drawable_group_init(group, bounds);
        tgroup_set_state(&group->group, sfExposed, True);
        tgroup_get_buffer(&group->group);
        tgroup_insert(&group->group, (TView *)editor);

        teditor_insert_text(editor, text, (uint)textLen, False);
        teditor_scroll_to(editor, delta.x, delta.y);

        /* Verify buffer contents */
        ASSERT_TRUE(group->group.buffer != NULL);

        TStringView cell0 = tcellchar_get_text(&group->group.buffer[0]._ch);
        TStringView cell1 = tcellchar_get_text(&group->group.buffer[1]._ch);
        TStringView cell2 = tcellchar_get_text(&group->group.buffer[2]._ch);

        EXPECT_SV_EQ(cell0, tv_svn(" ", 1));
        EXPECT_SV_EQ(cell1, tv_svn(" ", 1));
        EXPECT_SV_EQ(cell2, tv_svn("a", 1));

        /* Check attributes: all should be 6 (normal) */
        EXPECT_EQ((int)(uchar)group->group.buffer[0].attr.value, 6);
        EXPECT_EQ((int)(uchar)group->group.buffer[1].attr.value, 6);
        EXPECT_EQ((int)(uchar)group->group.buffer[2].attr.value, 6);

        /* Check cursor position */
        EXPECT_EQ(editor->curPos.x, 9);
        EXPECT_EQ(editor->curPos.y, 0);

        /* Check delta */
        EXPECT_EQ(editor->delta.x, 6);
        EXPECT_EQ(editor->delta.y, 0);

        tgroup_destroy(&group->group);
        free(group);
    }

    /* Test case 1: Partially visible tabulator drawn properly when selected */
    {
        TRect bounds = tv_rect(0, 0, 3, 1);
        const char *text = "\ta";
        size_t textLen = 2;

        TEditor *editor = (TEditor *)calloc(1, sizeof(TEditor));
        ASSERT_TRUE(editor != NULL);
        teditor_init(editor, bounds, NULL, NULL, NULL, 256);

        DrawableTestGroup *group = (DrawableTestGroup *)calloc(1, sizeof(DrawableTestGroup));
        ASSERT_TRUE(group != NULL);
        drawable_group_init(group, bounds);
        tgroup_set_state(&group->group, sfExposed, True);
        tgroup_get_buffer(&group->group);
        tgroup_insert(&group->group, (TView *)editor);

        teditor_insert_text(editor, text, (uint)textLen, False);

        /* Move left, then shift+left to select */
        TEvent ev;
        ev = keyDownEv(kbLeft, 0x0000);
        teditor_handle_event(editor, &ev);
        ev = keyDownEv(kbLeft, kbShift);
        teditor_handle_event(editor, &ev);

        teditor_scroll_to(editor, 6, 0);

        ASSERT_TRUE(group->group.buffer != NULL);

        TStringView c0 = tcellchar_get_text(&group->group.buffer[0]._ch);
        TStringView c1 = tcellchar_get_text(&group->group.buffer[1]._ch);
        TStringView c2 = tcellchar_get_text(&group->group.buffer[2]._ch);
        EXPECT_SV_EQ(c0, tv_svn(" ", 1));
        EXPECT_SV_EQ(c1, tv_svn(" ", 1));
        EXPECT_SV_EQ(c2, tv_svn("a", 1));

        /* Attributes: tab is selected (7), 'a' is normal (6) */
        EXPECT_EQ((int)(uchar)group->group.buffer[0].attr.value, 7);
        EXPECT_EQ((int)(uchar)group->group.buffer[1].attr.value, 7);
        EXPECT_EQ((int)(uchar)group->group.buffer[2].attr.value, 6);

        EXPECT_EQ(editor->curPos.x, 0);
        EXPECT_EQ(editor->curPos.y, 0);

        tgroup_destroy(&group->group);
        free(group);
    }

    /* Test case 2: Selected line break drawn properly */
    {
        TRect bounds = tv_rect(0, 0, 3, 2);
        const char *text = "ab\ncd";
        size_t textLen = 5;

        TEditor *editor = (TEditor *)calloc(1, sizeof(TEditor));
        ASSERT_TRUE(editor != NULL);
        teditor_init(editor, bounds, NULL, NULL, NULL, 256);

        DrawableTestGroup *group = (DrawableTestGroup *)calloc(1, sizeof(DrawableTestGroup));
        ASSERT_TRUE(group != NULL);
        drawable_group_init(group, bounds);
        tgroup_set_state(&group->group, sfExposed, True);
        tgroup_get_buffer(&group->group);
        tgroup_insert(&group->group, (TView *)editor);

        teditor_insert_text(editor, text, (uint)textLen, False);

        /* Simulate key events: Left, Shift+Left x3 to select backwards */
        TEvent ev;
        ev = keyDownEv(kbLeft, 0x0000);
        teditor_handle_event(editor, &ev);
        ev = keyDownEv(kbLeft, kbShift);
        teditor_handle_event(editor, &ev);
        ev = keyDownEv(kbLeft, kbShift);
        teditor_handle_event(editor, &ev);
        ev = keyDownEv(kbLeft, kbShift);
        teditor_handle_event(editor, &ev);

        teditor_scroll_to(editor, 0, 0);

        /* Verify buffer contents */
        ASSERT_TRUE(group->group.buffer != NULL);

        /* Row 0: a b ' ' */
        TStringView r0c0 = tcellchar_get_text(&group->group.buffer[0]._ch);
        TStringView r0c1 = tcellchar_get_text(&group->group.buffer[1]._ch);
        TStringView r0c2 = tcellchar_get_text(&group->group.buffer[2]._ch);
        EXPECT_SV_EQ(r0c0, tv_svn("a", 1));
        EXPECT_SV_EQ(r0c1, tv_svn("b", 1));
        EXPECT_SV_EQ(r0c2, tv_svn(" ", 1));

        /* Row 1: c d ' ' */
        TStringView r1c0 = tcellchar_get_text(&group->group.buffer[3]._ch);
        TStringView r1c1 = tcellchar_get_text(&group->group.buffer[4]._ch);
        TStringView r1c2 = tcellchar_get_text(&group->group.buffer[5]._ch);
        EXPECT_SV_EQ(r1c0, tv_svn("c", 1));
        EXPECT_SV_EQ(r1c1, tv_svn("d", 1));
        EXPECT_SV_EQ(r1c2, tv_svn(" ", 1));

        /* Check attributes: row 0: {6, 7, 7}, row 1: {7, 6, 6} */
        EXPECT_EQ((int)(uchar)group->group.buffer[0].attr.value, 6);
        EXPECT_EQ((int)(uchar)group->group.buffer[1].attr.value, 7);
        EXPECT_EQ((int)(uchar)group->group.buffer[2].attr.value, 7);
        EXPECT_EQ((int)(uchar)group->group.buffer[3].attr.value, 7);
        EXPECT_EQ((int)(uchar)group->group.buffer[4].attr.value, 6);
        EXPECT_EQ((int)(uchar)group->group.buffer[5].attr.value, 6);

        /* Cursor position */
        EXPECT_EQ(editor->curPos.x, 1);
        EXPECT_EQ(editor->curPos.y, 0);

        tgroup_destroy(&group->group);
        free(group);
    }

    /* Test case 3: Double-width character (emoji) */
    {
        TRect bounds = tv_rect(0, 0, 3, 1);
        /* Smiling face with smiling eyes (U+1F60A) + 'a' */
        const char *text = SMILING_FACE_WITH_SMILING_EYES_UTF8 "a";
        size_t textLen = 5; /* 4 bytes for emoji + 1 for 'a' */

        TEditor *editor = (TEditor *)calloc(1, sizeof(TEditor));
        ASSERT_TRUE(editor != NULL);
        teditor_init(editor, bounds, NULL, NULL, NULL, 256);

        DrawableTestGroup *group = (DrawableTestGroup *)calloc(1, sizeof(DrawableTestGroup));
        ASSERT_TRUE(group != NULL);
        drawable_group_init(group, bounds);
        tgroup_set_state(&group->group, sfExposed, True);
        tgroup_get_buffer(&group->group);
        tgroup_insert(&group->group, (TView *)editor);

        teditor_insert_text(editor, text, (uint)textLen, False);
        teditor_scroll_to(editor, 0, 0);

        ASSERT_TRUE(group->group.buffer != NULL);

        /* Cell 0 should have the emoji, cell 1 should be wide char trail, cell 2 = 'a' */
        TStringView c0 = tcellchar_get_text(&group->group.buffer[0]._ch);
        Boolean c1_trail = tcellchar_is_wide_char_trail(&group->group.buffer[1]._ch);
        TStringView c2 = tcellchar_get_text(&group->group.buffer[2]._ch);

        EXPECT_SV_EQ(c0, tv_svn(SMILING_FACE_WITH_SMILING_EYES_UTF8, 4));
        EXPECT_TRUE(c1_trail);
        EXPECT_SV_EQ(c2, tv_svn("a", 1));

        /* All normal color */
        EXPECT_EQ((int)(uchar)group->group.buffer[0].attr.value, 6);
        EXPECT_EQ((int)(uchar)group->group.buffer[1].attr.value, 6);
        EXPECT_EQ((int)(uchar)group->group.buffer[2].attr.value, 6);

        EXPECT_EQ(editor->curPos.x, 3);
        EXPECT_EQ(editor->curPos.y, 0);

        tgroup_destroy(&group->group);
        free(group);
    }

    /* Test case 4: Combining characters */
    {
        TRect bounds = tv_rect(0, 0, 2, 1);
        /* a + combining zigzag + b + combining zigzag + c + combining zigzag + d + combining zigzag */
        const char *text = "a" COMBINING_ZIGZAG_UTF8 "b" COMBINING_ZIGZAG_UTF8
                           "c" COMBINING_ZIGZAG_UTF8 "d" COMBINING_ZIGZAG_UTF8;
        size_t textLen = 4 + 4 * 2; /* 4 ASCII + 4 * 2-byte combining */

        TEditor *editor = (TEditor *)calloc(1, sizeof(TEditor));
        ASSERT_TRUE(editor != NULL);
        teditor_init(editor, bounds, NULL, NULL, NULL, 256);

        DrawableTestGroup *group = (DrawableTestGroup *)calloc(1, sizeof(DrawableTestGroup));
        ASSERT_TRUE(group != NULL);
        drawable_group_init(group, bounds);
        tgroup_set_state(&group->group, sfExposed, True);
        tgroup_get_buffer(&group->group);
        tgroup_insert(&group->group, (TView *)editor);

        teditor_insert_text(editor, text, (uint)textLen, False);
        teditor_scroll_to(editor, 1, 0);

        ASSERT_TRUE(group->group.buffer != NULL);

        /* With delta.x=1, should show b+zigzag and c+zigzag */
        TStringView c0 = tcellchar_get_text(&group->group.buffer[0]._ch);
        TStringView c1 = tcellchar_get_text(&group->group.buffer[1]._ch);

        EXPECT_SV_EQ(c0, tv_svn("b" COMBINING_ZIGZAG_UTF8, 3));
        EXPECT_SV_EQ(c1, tv_svn("c" COMBINING_ZIGZAG_UTF8, 3));

        EXPECT_EQ((int)(uchar)group->group.buffer[0].attr.value, 6);
        EXPECT_EQ((int)(uchar)group->group.buffer[1].attr.value, 6);

        EXPECT_EQ(editor->curPos.x, 4);
        EXPECT_EQ(editor->curPos.y, 0);
        EXPECT_EQ(editor->delta.x, 1);
        EXPECT_EQ(editor->delta.y, 0);

        tgroup_destroy(&group->group);
        free(group);
    }

    /* Test case 5: Partially visible and selected double-width character */
    {
        TRect bounds = tv_rect(0, 0, 2, 1);
        const char *text = SMILING_FACE_WITH_SMILING_EYES_UTF8 "a";
        size_t textLen = 5;

        TEditor *editor = (TEditor *)calloc(1, sizeof(TEditor));
        ASSERT_TRUE(editor != NULL);
        teditor_init(editor, bounds, NULL, NULL, NULL, 256);

        DrawableTestGroup *group = (DrawableTestGroup *)calloc(1, sizeof(DrawableTestGroup));
        ASSERT_TRUE(group != NULL);
        drawable_group_init(group, bounds);
        tgroup_set_state(&group->group, sfExposed, True);
        tgroup_get_buffer(&group->group);
        tgroup_insert(&group->group, (TView *)editor);

        teditor_insert_text(editor, text, (uint)textLen, False);

        /* Move left, then shift+left to select the emoji */
        TEvent ev;
        ev = keyDownEv(kbLeft, 0x0000);
        teditor_handle_event(editor, &ev);
        ev = keyDownEv(kbLeft, kbShift);
        teditor_handle_event(editor, &ev);

        teditor_scroll_to(editor, 1, 0);

        ASSERT_TRUE(group->group.buffer != NULL);

        /* With delta.x=1, the emoji is partially visible.
         * Cell 0 should be space (hidden part of emoji), cell 1 = 'a' */
        TStringView c0 = tcellchar_get_text(&group->group.buffer[0]._ch);
        TStringView c1 = tcellchar_get_text(&group->group.buffer[1]._ch);
        EXPECT_SV_EQ(c0, tv_svn(" ", 1));
        EXPECT_SV_EQ(c1, tv_svn("a", 1));

        /* Selected part should be attr 7 */
        EXPECT_EQ((int)(uchar)group->group.buffer[0].attr.value, 7);
        EXPECT_EQ((int)(uchar)group->group.buffer[1].attr.value, 6);

        EXPECT_EQ(editor->curPos.x, 0);
        EXPECT_EQ(editor->curPos.y, 0);

        tgroup_destroy(&group->group);
        free(group);
    }
}
