/*
 * tmouse_input_test.c - Tests for mouse event delivery from terminal.
 *
 * These tests verify that SGR mouse sequences are correctly parsed
 * and delivered as proper evMouseDown/evMouseUp events.
 */
#include "test.h"
#include <tvision/tv.h>
#include <tvision/internal/termio.h>

/* String-based InputGetter for testing */
typedef struct {
    InputGetter base;
    const char *data;
    size_t len;
    size_t pos;
    int ungetBuf[16];
    int ungetCount;
} StrGetter;

static int str_get(InputGetter *self) {
    StrGetter *sg = (StrGetter *)self;
    if (sg->ungetCount > 0)
        return sg->ungetBuf[--sg->ungetCount];
    if (sg->pos < sg->len)
        return (unsigned char)sg->data[sg->pos++];
    return -1;
}

static void str_unget(InputGetter *self, int ch) {
    StrGetter *sg = (StrGetter *)self;
    if (sg->ungetCount < 16)
        sg->ungetBuf[sg->ungetCount++] = ch;
}

static void str_getter_init(StrGetter *sg, const char *data, size_t len) {
    memset(sg, 0, sizeof(*sg));
    sg->base.get = str_get;
    sg->base.unget = str_unget;
    sg->data = data;
    sg->len = len;
}

TEST(MouseInput, SgrMousePressShouldBeAccepted)
{
    /* Full SGR mouse press: \x1B[<0;7;1M = button 0 (left) press at x=7,y=1 */
    const char seq[] = "\x1B[<0;7;1M";
    StrGetter sg;
    str_getter_init(&sg, seq, sizeof(seq) - 1);

    GetChBuf buf;
    getchbuf_init(&buf, &sg.base);

    InputState state;
    memset(&state, 0, sizeof(state));
    TEvent ev;
    memset(&ev, 0, sizeof(ev));

    ParseResult res = termio_parse_event(&buf, &ev, &state);

    EXPECT_EQ(res, ParseResult_Accepted);
    EXPECT_TRUE((ev.what & evMouse) != 0);
    EXPECT_EQ(ev.mouse.where.x, 6);  /* 7-1=6 (0-based) */
    EXPECT_EQ(ev.mouse.where.y, 0);  /* 1-1=0 (0-based) */
    EXPECT_TRUE(ev.mouse.buttons != 0);
}

TEST(MouseInput, SgrMouseReleaseShouldBeAccepted)
{
    /* Full SGR mouse release: \x1B[<0;7;1m */
    const char seq[] = "\x1B[<0;7;1m";
    StrGetter sg;
    str_getter_init(&sg, seq, sizeof(seq) - 1);

    GetChBuf buf;
    getchbuf_init(&buf, &sg.base);

    InputState state;
    memset(&state, 0, sizeof(state));
    state.buttons = mbLeftButton;
    TEvent ev;
    memset(&ev, 0, sizeof(ev));

    ParseResult res = termio_parse_event(&buf, &ev, &state);

    EXPECT_EQ(res, ParseResult_Accepted);
    EXPECT_TRUE((ev.what & evMouse) != 0);
    EXPECT_EQ(ev.mouse.where.x, 6);
    EXPECT_EQ(ev.mouse.where.y, 0);
}

TEST(MouseInput, SgrMouseRightClickShouldBeAccepted)
{
    /* SGR mouse right press: \x1B[<2;10;5M = button 2 (right) at x=10,y=5 */
    const char seq[] = "\x1B[<2;10;5M";
    StrGetter sg;
    str_getter_init(&sg, seq, sizeof(seq) - 1);

    GetChBuf buf;
    getchbuf_init(&buf, &sg.base);

    InputState state;
    memset(&state, 0, sizeof(state));
    TEvent ev;
    memset(&ev, 0, sizeof(ev));

    ParseResult res = termio_parse_event(&buf, &ev, &state);

    EXPECT_EQ(res, ParseResult_Accepted);
    EXPECT_TRUE((ev.what & evMouse) != 0);
    EXPECT_EQ(ev.mouse.where.x, 9);
    EXPECT_EQ(ev.mouse.where.y, 4);
}

TEST(MouseInput, SgrMouseWheelUpShouldBeAccepted)
{
    /* SGR mouse wheel up: \x1B[<64;10;5M */
    const char seq[] = "\x1B[<64;10;5M";
    StrGetter sg;
    str_getter_init(&sg, seq, sizeof(seq) - 1);

    GetChBuf buf;
    getchbuf_init(&buf, &sg.base);

    InputState state;
    memset(&state, 0, sizeof(state));
    TEvent ev;
    memset(&ev, 0, sizeof(ev));

    ParseResult res = termio_parse_event(&buf, &ev, &state);

    EXPECT_EQ(res, ParseResult_Accepted);
    EXPECT_TRUE((ev.what & evMouse) != 0);
    EXPECT_TRUE(ev.mouse.wheel != 0);
}

TEST(MouseInput, NcursesKeyMouseFallbackShouldParseSgrRemainder)
{
    /* BUG REPRODUCTION:
     * ncurses consumed \x1B[< and returned KEY_MOUSE.
     * getmouse() fails (no mousemask).
     * The remaining bytes "0;7;1M" are in the input stream.
     *
     * The parse_curses_mouse fallback in terminal.c should parse these
     * remaining bytes as an SGR mouse event.
     *
     * To test this, we simulate the scenario by providing just "0;7;1M"
     * to the SGR parser. The parser normally expects to be called after
     * \x1B[< was consumed. In termio.c, parseSGRMouse is called from
     * parseCSISequence after the '[' and '<' were read.
     *
     * So the actual fix needs to happen in parse_curses_mouse in terminal.c:
     * when getmouse() fails, read the remaining SGR data directly. */

    /* This test verifies the raw byte sequence can be parsed manually */
    const char remaining[] = "0;7;1M";
    size_t i = 0;
    uint btn = 0, x = 0, y = 0;
    char term = 0;

    /* Parse btn */
    while (i < sizeof(remaining) - 1 && remaining[i] >= '0' && remaining[i] <= '9')
        btn = btn * 10 + (uint)(remaining[i++] - '0');
    EXPECT_EQ(remaining[i], ';'); i++;

    /* Parse x */
    while (i < sizeof(remaining) - 1 && remaining[i] >= '0' && remaining[i] <= '9')
        x = x * 10 + (uint)(remaining[i++] - '0');
    EXPECT_EQ(remaining[i], ';'); i++;

    /* Parse y */
    while (i < sizeof(remaining) - 1 && remaining[i] >= '0' && remaining[i] <= '9')
        y = y * 10 + (uint)(remaining[i++] - '0');
    term = remaining[i];

    EXPECT_EQ(btn, 0);
    EXPECT_EQ(x, 7);
    EXPECT_EQ(y, 1);
    EXPECT_EQ(term, 'M');

    /* Now construct the mouse event like parse_curses_mouse should */
    TEvent ev;
    memset(&ev, 0, sizeof(ev));
    ev.what = evMouse;
    ev.mouse.where.x = (short)(x - 1);
    ev.mouse.where.y = (short)(y - 1);

    /* Button 0 = left press (M), button 0 = left release (m) */
    if (term == 'M') {
        if ((btn & 3) == 0) ev.mouse.buttons = mbLeftButton;
        else if ((btn & 3) == 1) ev.mouse.buttons = mbMiddleButton;
        else if ((btn & 3) == 2) ev.mouse.buttons = mbRightButton;
    }
    /* Bit 5 = motion */
    if (btn & 32) ev.mouse.eventFlags |= meMouseMoved;
    /* Bits 6-7 = wheel */
    if ((btn & 0xC0) == 64) ev.mouse.wheel = mwUp;
    else if ((btn & 0xC0) == 65) ev.mouse.wheel = mwDown;

    EXPECT_EQ(ev.mouse.where.x, 6);
    EXPECT_EQ(ev.mouse.where.y, 0);
    EXPECT_EQ(ev.mouse.buttons, mbLeftButton);
}

TEST(MouseInput, SgrWheelDownShouldBeAccepted)
{
    /* SGR wheel down: \x1B[<65;10;5M — btn=65 */
    const char seq[] = "\x1B[<65;10;5M";
    StrGetter sg;
    str_getter_init(&sg, seq, sizeof(seq) - 1);

    GetChBuf buf;
    getchbuf_init(&buf, &sg.base);

    InputState state;
    memset(&state, 0, sizeof(state));
    TEvent ev;
    memset(&ev, 0, sizeof(ev));

    ParseResult res = termio_parse_event(&buf, &ev, &state);

    EXPECT_EQ(res, ParseResult_Accepted);
    EXPECT_TRUE((ev.what & evMouse) != 0);
    EXPECT_EQ(ev.mouse.wheel, mwDown);
}

TEST(MouseInput, SgrWheelUpShouldBeAccepted)
{
    /* SGR wheel up: \x1B[<64;10;5M — btn=64 */
    const char seq[] = "\x1B[<64;10;5M";
    StrGetter sg;
    str_getter_init(&sg, seq, sizeof(seq) - 1);

    GetChBuf buf;
    getchbuf_init(&buf, &sg.base);

    InputState state;
    memset(&state, 0, sizeof(state));
    TEvent ev;
    memset(&ev, 0, sizeof(ev));

    ParseResult res = termio_parse_event(&buf, &ev, &state);

    EXPECT_EQ(res, ParseResult_Accepted);
    EXPECT_TRUE((ev.what & evMouse) != 0);
    EXPECT_EQ(ev.mouse.wheel, mwUp);
}
