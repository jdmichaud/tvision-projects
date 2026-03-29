/*------------------------------------------------------------*/
/* filename - far2l_test.c                                    */
/*                                                            */
/* Tests for Far2l terminal extension input parsing           */
/*------------------------------------------------------------*/

#include "test.h"
#include <tvision/internal/far2l.h>
#include <string.h>

/* ---------------------------------------------------------- */
/* StrInputGetter: reads from a string                        */
/* ---------------------------------------------------------- */

typedef struct StrInputGetter {
    InputGetter base;
    const char *str;
    size_t len;
    size_t pos;
} StrInputGetter;

static int f2l_str_input_get(InputGetter *self)
{
    StrInputGetter *sig = (StrInputGetter *)self;
    if (sig->pos < sig->len)
        return (uchar)sig->str[sig->pos++];
    return -1;
}

static void f2l_str_input_unget(InputGetter *self, int ch)
{
    StrInputGetter *sig = (StrInputGetter *)self;
    (void)ch;
    if (sig->pos > 0)
        --sig->pos;
}

static void f2l_str_input_init(StrInputGetter *sig, const char *s, size_t len)
{
    sig->base.get = f2l_str_input_get;
    sig->base.unget = f2l_str_input_unget;
    sig->str = s;
    sig->len = len;
    sig->pos = 0;
}

/* ---------------------------------------------------------- */
/* Helper: create a KeyDown TEvent                            */
/* ---------------------------------------------------------- */

static TEvent f2l_make_key_ev(ushort keyCode, ushort controlKeyState, const char *text)
{
    TEvent ev;
    size_t tlen;
    memset(&ev, 0, sizeof(ev));
    ev.what = evKeyDown;
    ev.keyDown.keyCode = keyCode;
    ev.keyDown.controlKeyState = controlKeyState;
    tlen = text ? strlen(text) : 0;
    if (tlen > sizeof(ev.keyDown.text))
        tlen = sizeof(ev.keyDown.text);
    if (tlen > 0)
        memcpy(ev.keyDown.text, text, tlen);
    ev.keyDown.textLength = (uchar)tlen;
    return ev;
}

static TEvent f2l_make_key_ev_n(ushort keyCode, ushort controlKeyState,
                                const char *text, size_t textLen)
{
    TEvent ev;
    memset(&ev, 0, sizeof(ev));
    ev.what = evKeyDown;
    ev.keyDown.keyCode = keyCode;
    ev.keyDown.controlKeyState = controlKeyState;
    if (textLen > sizeof(ev.keyDown.text))
        textLen = sizeof(ev.keyDown.text);
    if (textLen > 0)
        memcpy(ev.keyDown.text, text, textLen);
    ev.keyDown.textLength = (uchar)textLen;
    return ev;
}

/* ---------------------------------------------------------- */
/* Helper: create a Mouse TEvent                              */
/* ---------------------------------------------------------- */

static TEvent f2l_make_mouse_ev(int x, int y, ushort eventFlags,
                                ushort controlKeyState, uchar buttons, uchar wheel)
{
    TEvent ev;
    memset(&ev, 0, sizeof(ev));
    ev.what = evMouse;
    ev.mouse.where.x = x;
    ev.mouse.where.y = y;
    ev.mouse.eventFlags = eventFlags;
    ev.mouse.controlKeyState = controlKeyState;
    ev.mouse.buttons = buttons;
    ev.mouse.wheel = wheel;
    return ev;
}

/* ---------------------------------------------------------- */
/* ParseResultEvent                                           */
/* ---------------------------------------------------------- */

typedef struct ParseResultEvent {
    ParseResult parseResult;
    TEvent ev;
} ParseResultEvent;

/* ---------------------------------------------------------- */
/* Comparison helpers                                         */
/* ---------------------------------------------------------- */

static Boolean f2l_events_equal(const TEvent *a, const TEvent *b)
{
    if (a->what != b->what)
        return False;
    if (a->what == evNothing)
        return True;
    if (a->what & evKeyboard)
    {
        TStringView ta = tv_svn(a->keyDown.text, a->keyDown.textLength);
        TStringView tb = tv_svn(b->keyDown.text, b->keyDown.textLength);
        return (Boolean)(
            a->keyDown.keyCode == b->keyDown.keyCode &&
            a->keyDown.controlKeyState == b->keyDown.controlKeyState &&
            tv_sv_eq(ta, tb));
    }
    if (a->what & evMouse)
    {
        return (Boolean)(
            a->mouse.where.x == b->mouse.where.x &&
            a->mouse.where.y == b->mouse.where.y &&
            a->mouse.eventFlags == b->mouse.eventFlags &&
            a->mouse.controlKeyState == b->mouse.controlKeyState &&
            a->mouse.buttons == b->mouse.buttons &&
            a->mouse.wheel == b->mouse.wheel);
    }
    return False;
}

static Boolean f2l_parse_result_events_equal(const ParseResultEvent *a, const ParseResultEvent *b)
{
    if (a->parseResult != b->parseResult)
        return False;
    if (a->parseResult == ParseResult_Ignored)
        return True;
    return f2l_events_equal(&a->ev, &b->ev);
}

static void f2l_print_event(const TEvent *ev, char *buf, size_t bufsz)
{
    if (ev->what & evKeyboard)
    {
        snprintf(buf, bufsz,
            "{evKeyDown, keyCode=0x%04X, ctrlState=0x%04X, text='%.*s'}",
            ev->keyDown.keyCode, ev->keyDown.controlKeyState,
            (int)ev->keyDown.textLength, ev->keyDown.text);
    }
    else if (ev->what & evMouse)
    {
        snprintf(buf, bufsz,
            "{evMouse, pos=(%d,%d), flags=0x%04X, ctrl=0x%04X, buttons=0x%02X, wheel=0x%02X}",
            ev->mouse.where.x, ev->mouse.where.y,
            ev->mouse.eventFlags, ev->mouse.controlKeyState,
            ev->mouse.buttons, ev->mouse.wheel);
    }
    else
        snprintf(buf, bufsz, "{what=0x%04X}", ev->what);
}

static void f2l_print_parse_result(const ParseResultEvent *p, char *buf, size_t bufsz)
{
    switch (p->parseResult)
    {
        case ParseResult_Rejected:
            snprintf(buf, bufsz, "{Rejected}"); break;
        case ParseResult_Ignored:
            snprintf(buf, bufsz, "{Ignored}"); break;
        case ParseResult_Accepted:
        {
            char evbuf[256];
            f2l_print_event(&p->ev, evbuf, sizeof(evbuf));
            snprintf(buf, bufsz, "{Accepted, %s}", evbuf);
            break;
        }
    }
}

#define EXPECT_PARSE_RESULT_EQ(actual, expected) do { \
    if (!f2l_parse_result_events_equal(&(actual), &(expected))) { \
        char _abuf[512], _ebuf[512]; \
        f2l_print_parse_result(&(actual), _abuf, sizeof(_abuf)); \
        f2l_print_parse_result(&(expected), _ebuf, sizeof(_ebuf)); \
        fprintf(stderr, "  FAIL: %s:%d: parse results differ:\n" \
                "    actual:   %s\n" \
                "    expected: %s\n", \
                __FILE__, __LINE__, _abuf, _ebuf); \
        _current_test_failed = 1; \
    } \
} while (0)

/* ---------------------------------------------------------- */
/* ShouldReadFar2lInput                                       */
/* ---------------------------------------------------------- */

/* Extra key codes used by the far2l tests */
enum {
    kbS = 0x1f73,
    kb9 = 0x0a39
};

TEST(Far2l, ShouldReadFar2lInput)
{
    static char longString[1024*1024]; /* initialized to zeros */
    struct {
        const char *input;
        size_t inputLen;
        ParseResultEvent expected;
    } testCases[] = {
        /* Empty input */
        { "", 0,
          { ParseResult_Ignored, {0} } },
        /* BEL only */
        { "\x07", 1,
          { ParseResult_Ignored, {0} } },
        /* Garbage */
        { "\xc3\xa7\xc5\x9b" "df\xc3\xa7" "32r\xc3\xa7\xe2\x82\xac" "v\x07", 0,
          { ParseResult_Ignored, {0} } },
        /* Long string */
        { longString, sizeof(longString),
          { ParseResult_Ignored, {0} } },
        /* Truncated keyboard events */
        { "AQBTAAAAAAAAAHMAAAB=", 0,
          { ParseResult_Ignored, {0} } },
        { "AQBTAAAAAAAAAHMAAABLaa==", 0,
          { ParseResult_Ignored, {0} } },
        { "AQBTAAAAAAAAAHMAAHMAAABL", 0,
          { ParseResult_Ignored, {0} } },
        /* Valid 's' key (VK_S = 0x53, no modifiers, UnicodeChar = 's') */
        { "AQBTAAAAAAAAAHMAAABL", 0,
          { ParseResult_Accepted, {0} } },
        { "AQBTAAAAAAAAAHMAAABL\x07", 0,
          { ParseResult_Accepted, {0} } },
        /* Euro sign key */
        { "AQC+AAAAAAAAAKwgAABL\x07", 0,
          { ParseResult_Accepted, {0} } },
        /* Ctrl+V */
        { "AQBWAAAACAAAAAAAAABL\x07", 0,
          { ParseResult_Accepted, {0} } },
        /* Ctrl+9 */
        { "AQA5AAAACAAAADkAAABL\x07", 0,
          { ParseResult_Accepted, {0} } },
        /* Ctrl+Alt+V (UnicodeChar = 'V') */
        { "AQBWAAAACgAAAFYAAABL\x07", 0,
          { ParseResult_Accepted, {0} } },
        /* Ctrl+Alt+V (UnicodeChar = 0) */
        { "AQBWAAAACgAAAAAAAABL\x07", 0,
          { ParseResult_Accepted, {0} } },
        /* Ctrl + Back */
        { "AQAIAAAACAAAAAgAAABL\x07", 0,
          { ParseResult_Accepted, {0} } },
        /* Del */
        { "AQAuAAAAAAAAAH8AAABL\x07", 0,
          { ParseResult_Accepted, {0} } },
        /* Alt + VK_CLEAR -> Ignored */
        { "AQAMAAAAIgAAAAAAAABL\x07", 0,
          { ParseResult_Ignored, {0} } },
        /* Mouse events */
        { "AAAGAAAAAAAAAAAAAQAAAE0=\x07", 0,
          { ParseResult_Accepted, {0} } },
        { "CQANAAQAAAAAAAAAAAAAAE0=\x07", 0,
          { ParseResult_Accepted, {0} } },
        { "CQANAAAAAAAAAAAAAAAAAE0=\x07", 0,
          { ParseResult_Accepted, {0} } },
        { "AAAAAAAAAAAAAAAAAAAAAE0=\x07", 0,
          { ParseResult_Accepted, {0} } },
    };

    /* Fill in expected events for valid cases */
    testCases[7].expected.ev  = f2l_make_key_ev(kbS, 0x0000, "s");
    testCases[8].expected.ev  = f2l_make_key_ev(kbS, 0x0000, "s");
    testCases[9].expected.ev  = f2l_make_key_ev_n(kbNoKey, 0x0000, "\xe2\x82\xac", 3);
    testCases[10].expected.ev = f2l_make_key_ev(kbCtrlV, kbLeftCtrl, "");
    testCases[11].expected.ev = f2l_make_key_ev(kb9, kbLeftCtrl, "9");
    testCases[12].expected.ev = f2l_make_key_ev(kbAltV, kbLeftCtrl | kbLeftAlt, "");
    testCases[13].expected.ev = f2l_make_key_ev(kbAltV, kbLeftCtrl | kbLeftAlt, "");
    testCases[14].expected.ev = f2l_make_key_ev(kbCtrlBack, kbLeftCtrl, "");
    testCases[15].expected.ev = f2l_make_key_ev(kbDel, 0x0000, "");
    /* Mouse events */
    testCases[17].expected.ev = f2l_make_mouse_ev(0, 6, meMouseMoved, 0, 0, 0);
    testCases[18].expected.ev = f2l_make_mouse_ev(9, 13, 0, 0, mbMiddleButton, 0);
    testCases[19].expected.ev = f2l_make_mouse_ev(9, 13, 0, 0, 0, 0);
    testCases[20].expected.ev = f2l_make_mouse_ev(0, 0, 0, 0, 0, 0);

    {
        size_t count = sizeof(testCases) / sizeof(testCases[0]);
        size_t i;
        for (i = 0; i < count; i++)
        {
            StrInputGetter in;
            GetChBuf buf;
            ParseResultEvent actual;
            InputState state;
            size_t inputLen;

            inputLen = testCases[i].inputLen ? testCases[i].inputLen : strlen(testCases[i].input);
            f2l_str_input_init(&in, testCases[i].input, inputLen);
            getchbuf_init(&buf, &in.base);
            memset(&actual, 0, sizeof(actual));
            memset(&state, 0, sizeof(state));
            actual.parseResult = tv_parse_far2l_input(&buf, &actual.ev, &state);
            EXPECT_PARSE_RESULT_EQ(actual, testCases[i].expected);
        }
    }
}
