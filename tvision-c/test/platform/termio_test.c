/*------------------------------------------------------------*/
/* filename - termio_test.c                                   */
/*                                                            */
/* Tests for terminal I/O: key normalization and event parse  */
/*------------------------------------------------------------*/

#include "test.h"
#include <tvision/internal/termio.h>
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

static int str_input_get(InputGetter *self)
{
    StrInputGetter *sig = (StrInputGetter *)self;
    if (sig->pos < sig->len)
        return (uchar)sig->str[sig->pos++];
    return -1;
}

static void str_input_unget(InputGetter *self, int ch)
{
    StrInputGetter *sig = (StrInputGetter *)self;
    (void)ch;
    if (sig->pos > 0)
        --sig->pos;
}

static void str_input_init(StrInputGetter *sig, const char *s, size_t len)
{
    sig->base.get = str_input_get;
    sig->base.unget = str_input_unget;
    sig->str = s;
    sig->len = len;
    sig->pos = 0;
}

static void str_input_init_cstr(StrInputGetter *sig, const char *s)
{
    str_input_init(sig, s, strlen(s));
}

/* ---------------------------------------------------------- */
/* Helper: create a KeyDown TEvent                            */
/* ---------------------------------------------------------- */

static TEvent make_key_ev(ushort keyCode, ushort controlKeyState, const char *text)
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

/* Helper: create a KeyDown TEvent with arbitrary-length text */
static TEvent make_key_ev_n(ushort keyCode, ushort controlKeyState,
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

static TEvent make_mouse_ev(int x, int y, ushort eventFlags,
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
/* Comparison helpers                                         */
/* ---------------------------------------------------------- */

static Boolean events_equal(const TEvent *a, const TEvent *b)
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

static void print_event(const TEvent *ev, char *buf, size_t bufsz)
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

#define EXPECT_EVENT_EQ(actual, expected) do { \
    if (!events_equal(&(actual), &(expected))) { \
        char _abuf[256], _ebuf[256]; \
        print_event(&(actual), _abuf, sizeof(_abuf)); \
        print_event(&(expected), _ebuf, sizeof(_ebuf)); \
        fprintf(stderr, "  FAIL: %s:%d: events differ:\n" \
                "    actual:   %s\n" \
                "    expected: %s\n", \
                __FILE__, __LINE__, _abuf, _ebuf); \
        _current_test_failed = 1; \
    } \
} while (0)

/* ---------------------------------------------------------- */
/* ShouldNormalizeKeys                                        */
/* ---------------------------------------------------------- */

TEST(TermIO, ShouldNormalizeKeys)
{
    struct { TEvent input; TEvent expected; } testCases[] = {
        { make_key_ev('a', 0x0000, "a"),
          make_key_ev('a', 0x0000, "a") },
        { make_key_ev('a', kbShift, "a"),
          make_key_ev('a', kbShift, "a") },
        { make_key_ev('a', kbCtrlShift, "a"),
          make_key_ev(kbCtrlA, kbCtrlShift, "") },
        { make_key_ev('a', kbLeftAlt, "a"),
          make_key_ev(kbAltA, kbLeftAlt, "") },
        { make_key_ev(kbIns, kbShift, ""),
          make_key_ev(kbShiftIns, kbShift, "") },
        { make_key_ev(kbBack, kbLeftCtrl | kbLeftAlt, ""),
          make_key_ev(kbAltBack, kbLeftCtrl | kbLeftAlt, "") },
        { make_key_ev(kbCtrlBack, kbRightCtrl, ""),
          make_key_ev(kbCtrlBack, kbRightCtrl, "") },
        { make_key_ev(kbCtrlBack, 0x0000, ""),
          make_key_ev(kbCtrlBack, kbLeftCtrl, "") },
        { make_key_ev(kbIns, kbLeftCtrl | kbEnhanced, ""),
          make_key_ev(kbCtrlIns, kbLeftCtrl | kbEnhanced, "") },
        { make_key_ev(kbCtrlDel, kbLeftAlt, ""),
          make_key_ev(kbAltDel, kbLeftCtrl | kbLeftAlt, "") },
    };

    size_t count = sizeof(testCases) / sizeof(testCases[0]);
    size_t i;
    for (i = 0; i < count; i++)
    {
        TEvent actual = testCases[i].input;
        termio_normalize_key(&actual.keyDown);
        EXPECT_EVENT_EQ(actual, testCases[i].expected);
    }
}

/* ---------------------------------------------------------- */
/* ShouldReadWin32InputModeKeys                               */
/* ---------------------------------------------------------- */

TEST(TermIO, ShouldReadWin32InputModeKeys)
{
    struct {
        const char *input;
        size_t inputLen; /* 0 means use strlen */
        int expectedCount;
        TEvent expected[2];
    } testCases[] = {
        { "\x1B[65;30;65;1;16;1_", 0, 1,
          { make_key_ev(0x1e41, kbShift, "A") } },
        { "\x1B[65;30;65;1;16_", 0, 1,
          { make_key_ev(0x1e41, kbShift, "A") } },
        { "\x1B[16;42;0;0;0;1_", 0, 0, { {0} } },
        { "\x1B[65;30;97;1;0;1_", 0, 1,
          { make_key_ev(0x1e61, 0x0000, "a") } },
        { "\x1B[65;30;97;1_", 0, 1,
          { make_key_ev(0x1e61, 0x0000, "a") } },
        { "\x1B[112;59;0;1;8;1_", 0, 1,
          { make_key_ev(kbCtrlF1, kbLeftCtrl, "") } },
        { "\x1B[112;59;;1;8_", 0, 1,
          { make_key_ev(kbCtrlF1, kbLeftCtrl, "") } },
        { "\x1B[112;59;0;0;8;1_", 0, 0, { {0} } },
        /* SGR mouse event wrapped in win32-input-mode */
        { "\x1B[0;0;27;1;0;1_"
          "\x1B[0;0;91;1;0;1_"
          "\x1B[0;0;60;1;0;1_"
          "\x1B[0;0;48;1;0;1_"
          "\x1B[0;0;59;1;0;1_"
          "\x1B[0;0;53;1;0;1_"
          "\x1B[0;0;50;1;0;1_"
          "\x1B[0;0;59;1;0;1_"
          "\x1B[0;0;49;1;0;1_"
          "\x1B[0;0;50;1;0;1_"
          "\x1B[0;0;77;1;0;1_",
          0, 1,
          { make_mouse_ev(51, 11, 0x0000, 0x0000, mbLeftButton, 0x0000) } },
        /* Paste event wrapped in win32-input-mode */
        { "\x1B[17;29;0;1;8;1_"
          "\x1B[16;42;0;1;24;1_"
          "\x1B[0;0;27;1;0;1_"
          "\x1B[0;0;91;1;0;1_"
          "\x1B[0;0;50;1;0;1_"
          "\x1B[0;0;48;1;0;1_"
          "\x1B[0;0;48;1;0;1_"
          "\x1B[0;0;126;1;0;1_"
          "\x1B[65;30;97;1;0;1_"
          "\x1B[65;30;97;0;0;1_"
          "\x1B[0;0;27;1;0;1_"
          "\x1B[0;0;91;1;0;1_"
          "\x1B[0;0;50;1;0;1_"
          "\x1B[0;0;48;1;0;1_"
          "\x1B[0;0;49;1;0;1_"
          "\x1B[0;0;126;1;0;1_"
          "\x1B[86;47;22;0;24;1_"
          "\x1B[17;29;0;0;16;1_"
          "\x1B[16;42;0;0;0;1_",
          0, 1,
          { make_key_ev(0x1e61, kbPaste, "a") } },
    };

    size_t count = sizeof(testCases) / sizeof(testCases[0]);
    size_t i;
    for (i = 0; i < count; i++)
    {
        const char *input = testCases[i].input;
        size_t inputLen = testCases[i].inputLen ? testCases[i].inputLen : strlen(input);
        StrInputGetter in;
        TEvent collected[16];
        int collectedCount = 0;
        InputState state;

        str_input_init(&in, input, inputLen);
        memset(&state, 0, sizeof(state));

        while (1)
        {
            GetChBuf buf;
            TEvent ev;
            ParseResult result;

            getchbuf_init(&buf, &in.base);
            memset(&ev, 0, sizeof(ev));
            result = termio_parse_event(&buf, &ev, &state);
            if (state.bracketedPaste && ev.what == evKeyDown)
                ev.keyDown.controlKeyState |= kbPaste;

            if (result == ParseResult_Accepted)
            {
                if (collectedCount < 16)
                    collected[collectedCount++] = ev;
            }
            else if (result == ParseResult_Rejected)
                break;
        }

        if (collectedCount != testCases[i].expectedCount)
        {
            fprintf(stderr, "  FAIL: %s:%d: test case %zu: expected %d events, got %d\n",
                    __FILE__, __LINE__, i, testCases[i].expectedCount, collectedCount);
            _current_test_failed = 1;
        }
        else
        {
            int j;
            for (j = 0; j < collectedCount; j++)
            {
                EXPECT_EVENT_EQ(collected[j], testCases[i].expected[j]);
            }
        }
    }
}

/* ---------------------------------------------------------- */
/* ShouldReadKittyKeys                                        */
/* ---------------------------------------------------------- */

TEST(TermIO, ShouldReadKittyKeys)
{
    struct {
        const char *input;
        int expectedCount;
        TEvent expected[2];
    } testCases[] = {
        /* a */
        { "\x1B[97;;97u", 1, { make_key_ev(0x0061, 0x0000, "a") } },
        /* a + Caps */
        { "\x1B[97;65;65u", 1, { make_key_ev(0x0041, 0x0000, "A") } },
        /* a + Shift */
        { "\x1B[97:65;2;65u", 1, { make_key_ev(0x0041, kbShift, "A") } },
        /* a + Shift + Caps */
        { "\x1B[97;66;97u", 1, { make_key_ev(0x0061, kbShift, "a") } },
        /* e + AltGr (ES) -> euro sign */
        { "\x1B[8364::101;;8364u", 1,
          { make_key_ev_n(kbNoKey, 0x0000, "\xe2\x82\xac", 3) } },
        /* e + AltGr + Caps (ES) */
        { "\x1B[8364::101;65;8364u", 1,
          { make_key_ev_n(kbNoKey, 0x0000, "\xe2\x82\xac", 3) } },
        /* ñ (ES) */
        { "\x1B[241::59;;241u", 1,
          { make_key_ev_n(0x00a4, 0x0000, "\xc3\xb1", 2) } },
        /* ñ + Caps (ES) */
        { "\x1B[241::59;65;209u", 1,
          { make_key_ev_n(0x00a5, 0x0000, "\xc3\x91", 2) } },
        /* ñ + Shift (ES) */
        { "\x1B[241:209:59;2;209u", 1,
          { make_key_ev_n(0x00a5, kbShift, "\xc3\x91", 2) } },
        /* ñ + Shift + Caps (ES) */
        { "\x1B[241::59;66;241u", 1,
          { make_key_ev_n(0x00a4, kbShift, "\xc3\xb1", 2) } },
        /* a + Alt */
        { "\x1B[97;3u", 1, { make_key_ev(kbAltA, kbLeftAlt, "") } },
        /* a + Shift + Alt */
        { "\x1B[97:65;4u", 1,
          { make_key_ev(kbAltA, kbShift | kbLeftAlt, "") } },
        /* a + Alt + Caps */
        { "\x1B[97;67u", 1, { make_key_ev(kbAltA, kbLeftAlt, "") } },
        /* a + Shift + Alt + Caps */
        { "\x1B[97;68u", 1, { make_key_ev(kbAltA, kbShift | kbLeftAlt, "") } },
        /* ñ + Alt (ES) */
        { "\x1B[241::59;3u", 1,
          { make_key_ev_n(0x00a4, kbLeftAlt, "\xc3\xb1", 2) } },
        /* ñ + Shift + Alt (ES) */
        { "\x1B[241:209:59;4u", 1,
          { make_key_ev_n(0x00a5, kbShift | kbLeftAlt, "\xc3\x91", 2) } },
        /* ñ + Shift + Ctrl + Alt + Caps (ES) */
        { "\x1B[241::59;72u", 1,
          { make_key_ev_n(0x00a4, kbShift | kbLeftCtrl | kbLeftAlt, "\xc3\xb1", 2) } },
        /* - + Alt (ES) */
        { "\x1B[45::47;3u", 1, { make_key_ev(kbAltMinus, kbLeftAlt, "") } },
        /* 0 + Shift + Alt (ES: 0 + Shift -> =) */
        { "\x1B[48:61;4u", 1, { make_key_ev(kbAltEqual, kbShift | kbLeftAlt, "") } },
        /* c + Ctrl */
        { "\x1B[99;5u", 1, { make_key_ev(kbCtrlC, kbLeftCtrl, "") } },
        /* cyrillic ф (RU) */
        { "\x1B[1092::97;;1092u", 1,
          { make_key_ev_n(0x0000, 0x0000, "\xd1\x84", 2) } },
        /* ф + Caps (RU) */
        { "\x1B[1092::97;65;1060u", 1,
          { make_key_ev_n(0x0000, 0x0000, "\xd0\xa4", 2) } },
        /* ф + Shift (RU) */
        { "\x1B[1092:1060:97;2;1060u", 1,
          { make_key_ev_n(0x0000, kbShift, "\xd0\xa4", 2) } },
        /* ф + Shift + Caps (RU) */
        { "\x1B[1092::97;66;1092u", 1,
          { make_key_ev_n(0x0000, kbShift, "\xd1\x84", 2) } },
        /* ф + Ctrl (RU) */
        { "\x1B[1092::97;5u", 1,
          { make_key_ev_n(kbCtrlA, kbLeftCtrl, "\xd1\x84", 2) } },
        /* ф + Alt (RU) */
        { "\x1B[1092::97;3u", 1,
          { make_key_ev_n(kbAltA, kbLeftAlt, "\xd1\x84", 2) } },
        /* ф + Shift + Alt (RU) */
        { "\x1B[1092:1060:97;4u", 1,
          { make_key_ev_n(kbAltA, kbShift | kbLeftAlt, "\xd0\xa4", 2) } },
        /* Right */
        { "\x1B[C", 1, { make_key_ev(kbRight, 0x0000, "") } },
        /* F2 */
        { "\x1B[Q", 1, { make_key_ev(kbF2, 0x0000, "") } },
        /* F3 */
        { "\x1B[13~", 1, { make_key_ev(kbF3, 0x0000, "") } },
        /* Del */
        { "\x1B[3~", 1, { make_key_ev(kbDel, 0x0000, "") } },
        /* Tab */
        { "\x1B[9u", 1, { make_key_ev(kbTab, 0x0000, "") } },
        /* Enter */
        { "\x1B[13u", 1, { make_key_ev(kbEnter, 0x0000, "") } },
        /* Back */
        { "\x1B[127u", 1, { make_key_ev(kbBack, 0x0000, "") } },
        /* Space + Ctrl */
        { "\x1B[32;5u", 1, { make_key_ev(0x0020, kbLeftCtrl, " ") } },
        /* Enter + Ctrl */
        { "\x1B[13;5u", 1, { make_key_ev(kbCtrlEnter, kbLeftCtrl, "") } },
        /* Left Shift */
        { "\x1B[57441;2u", 0, { {0} } },
        /* Left Ctrl */
        { "\x1B[57442;5u", 0, { {0} } },
        /* Left Alt */
        { "\x1B[57443;3u", 0, { {0} } },
        /* AltGr */
        { "\x1B[57453u", 0, { {0} } },
    };

    size_t count = sizeof(testCases) / sizeof(testCases[0]);
    size_t i;
    for (i = 0; i < count; i++)
    {
        StrInputGetter in;
        TEvent collected[16];
        int collectedCount = 0;
        InputState state;

        str_input_init_cstr(&in, testCases[i].input);
        memset(&state, 0, sizeof(state));

        while (1)
        {
            GetChBuf buf;
            TEvent ev;
            ParseResult result;

            getchbuf_init(&buf, &in.base);
            memset(&ev, 0, sizeof(ev));
            result = termio_parse_event(&buf, &ev, &state);
            if (state.bracketedPaste && ev.what == evKeyDown)
                ev.keyDown.controlKeyState |= kbPaste;

            if (result == ParseResult_Accepted)
            {
                if (collectedCount < 16)
                    collected[collectedCount++] = ev;
            }
            else if (result == ParseResult_Rejected)
                break;
        }

        if (collectedCount != testCases[i].expectedCount)
        {
            fprintf(stderr, "  FAIL: %s:%d: test case %zu (\"%s\"): "
                    "expected %d events, got %d\n",
                    __FILE__, __LINE__, i, testCases[i].input,
                    testCases[i].expectedCount, collectedCount);
            _current_test_failed = 1;
        }
        else
        {
            int j;
            for (j = 0; j < collectedCount; j++)
            {
                EXPECT_EVENT_EQ(collected[j], testCases[i].expected[j]);
            }
        }
    }
}
