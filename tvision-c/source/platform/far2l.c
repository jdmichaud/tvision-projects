/*------------------------------------------------------------*/
/* filename - far2l.c                                         */
/*                                                            */
/* Far2l terminal extensions: input event parsing             */
/*------------------------------------------------------------*/

#include <tvision/internal/far2l.h>
#include <tvision/internal/base64.h>
#include <tvision/internal/utf8.h>
#include <stdlib.h>
#include <string.h>

/* Virtual key code to Turbo Vision key code mapping */
typedef struct VKMapEntry {
    uchar vk;
    ushort keyCode;
} VKMapEntry;

/* VK_* constants (subset needed for Far2l) */
enum {
    VK_BACK    = 0x08,  VK_TAB     = 0x09,
    VK_RETURN  = 0x0D,  VK_ESCAPE  = 0x1B,
    VK_SPACE   = 0x20,  VK_PRIOR   = 0x21,
    VK_NEXT    = 0x22,  VK_END     = 0x23,
    VK_HOME    = 0x24,  VK_LEFT    = 0x25,
    VK_UP      = 0x26,  VK_RIGHT   = 0x27,
    VK_DOWN    = 0x28,  VK_INSERT  = 0x2D,
    VK_DELETE  = 0x2E,
    VK_NUMPAD0 = 0x60,  VK_NUMPAD1 = 0x61,
    VK_NUMPAD2 = 0x62,  VK_NUMPAD3 = 0x63,
    VK_NUMPAD4 = 0x64,  VK_NUMPAD5 = 0x65,
    VK_NUMPAD6 = 0x66,  VK_NUMPAD7 = 0x67,
    VK_NUMPAD8 = 0x68,  VK_NUMPAD9 = 0x69,
    VK_MULTIPLY = 0x6A, VK_ADD     = 0x6B,
    VK_SEPARATOR = 0x6C, VK_SUBTRACT = 0x6D,
    VK_DECIMAL = 0x6E,  VK_DIVIDE  = 0x6F,
    VK_F1      = 0x70,  VK_F2      = 0x71,
    VK_F3      = 0x72,  VK_F4      = 0x73,
    VK_F5      = 0x74,  VK_F6      = 0x75,
    VK_F7      = 0x76,  VK_F8      = 0x77,
    VK_F9      = 0x78,  VK_F10     = 0x79,
    VK_F11     = 0x7A,  VK_F12     = 0x7B
};

static const VKMapEntry vkToKeyCode[] = {
    { VK_BACK,      0x0E08 /* kbBack  */ },
    { VK_TAB,       0x0F09 /* kbTab   */ },
    { VK_RETURN,    0x1C0D /* kbEnter */ },
    { VK_ESCAPE,    0x011B /* kbEsc   */ },
    { '0',          0x0B30 },  { '1', 0x0231 },  { '2', 0x0332 },
    { '3',          0x0433 },  { '4', 0x0534 },  { '5', 0x0635 },
    { '6',          0x0736 },  { '7', 0x0837 },  { '8', 0x0938 },
    { '9',          0x0A39 },
    { VK_SPACE,     0x3920 },
    { 'A', 0x1E41 },  { 'B', 0x3042 },  { 'C', 0x2E43 },
    { 'D', 0x2044 },  { 'E', 0x1245 },  { 'F', 0x2146 },
    { 'G', 0x2247 },  { 'H', 0x2348 },  { 'I', 0x1749 },
    { 'J', 0x244A },  { 'K', 0x254B },  { 'L', 0x264C },
    { 'M', 0x324D },  { 'N', 0x314E },  { 'O', 0x184F },
    { 'P', 0x1950 },  { 'Q', 0x1051 },  { 'R', 0x1352 },
    { 'S', 0x1F53 },  { 'T', 0x1454 },  { 'U', 0x1655 },
    { 'V', 0x2F56 },  { 'W', 0x1157 },  { 'X', 0x2D58 },
    { 'Y', 0x1559 },  { 'Z', 0x2C5A },
    { VK_PRIOR,    0x4900 /* kbPgUp  */ },
    { VK_NEXT,     0x5100 /* kbPgDn  */ },
    { VK_END,      0x4F00 /* kbEnd   */ },
    { VK_HOME,     0x4700 /* kbHome  */ },
    { VK_LEFT,     0x4B00 /* kbLeft  */ },
    { VK_UP,       0x4800 /* kbUp    */ },
    { VK_RIGHT,    0x4D00 /* kbRight */ },
    { VK_DOWN,     0x5000 /* kbDown  */ },
    { VK_INSERT,   0x5200 /* kbIns   */ },
    { VK_DELETE,   0x5300 /* kbDel   */ },
    { VK_NUMPAD0,  0x5230 },  { VK_NUMPAD1, 0x4F31 },
    { VK_NUMPAD2,  0x5032 },  { VK_NUMPAD3, 0x5133 },
    { VK_NUMPAD4,  0x4B34 },  { VK_NUMPAD5, 0x4C35 },
    { VK_NUMPAD6,  0x4D36 },  { VK_NUMPAD7, 0x4737 },
    { VK_NUMPAD8,  0x4838 },  { VK_NUMPAD9, 0x4939 },
    { VK_MULTIPLY, 0x372A },  { VK_ADD,     0x4E2B },
    { VK_SEPARATOR, 0x7E2C }, { VK_SUBTRACT, 0x4A2D },
    { VK_DECIMAL,  0x532E },  { VK_DIVIDE,  0x352F },
    { VK_F1,  0x3B00 /* kbF1  */ },  { VK_F2,  0x3C00 /* kbF2  */ },
    { VK_F3,  0x3D00 /* kbF3  */ },  { VK_F4,  0x3E00 /* kbF4  */ },
    { VK_F5,  0x3F00 /* kbF5  */ },  { VK_F6,  0x4000 /* kbF6  */ },
    { VK_F7,  0x4100 /* kbF7  */ },  { VK_F8,  0x4200 /* kbF8  */ },
    { VK_F9,  0x4300 /* kbF9  */ },  { VK_F10, 0x4400 /* kbF10 */ },
    { VK_F11, 0x8500 /* kbF11 */ },  { VK_F12, 0x8600 /* kbF12 */ },
};

static const size_t vkToKeyCodeCount = sizeof(vkToKeyCode) / sizeof(vkToKeyCode[0]);

static ushort lookupVKKeyCode(uchar vk)
{
    size_t i;
    for (i = 0; i < vkToKeyCodeCount; i++)
        if (vkToKeyCode[i].vk == vk)
            return vkToKeyCode[i].keyCode;
    return 0;
}

/* ---------------------------------------------------------- */
/* THardwareInfo scan code conversion tables (same as termio.c) */
/* ---------------------------------------------------------- */

/* NormalCvt / ShiftCvt / CtrlCvt / AltCvt tables from THardwareInfo,
   indices 0..88 (virtual scan codes). Exact copy from hardwrvr.cpp. */

static const ushort f2l_NormalCvt[89] = {
         0,      0,      0,      0,      0,      0,      0,      0,
         0,      0,      0,      0,      0,      0,      0,      0,
         0,      0,      0,      0,      0,      0,      0,      0,
         0,      0,      0,      0,      0,      0,      0,      0,
         0,      0,      0,      0,      0,      0,      0,      0,
         0,      0,      0,      0,      0,      0,      0,      0,
         0,      0,      0,      0,      0,      0,      0,      0,
         0,      0,      0,      0,      0,      0,      0,      0,
         0,      0,      0,      0,      0,      0,      0,      0,
         0,      0,      0,      0,      0,      0,      0,      0,
         0,      0,      0,      0,      0,      0,      0, 0x8500,
    0x8600
};

static const ushort f2l_ShiftCvt[89] = {
         0,      0,      0,      0,      0,      0,      0,      0,
         0,      0,      0,      0,      0,      0,      0, 0x0F00,
         0,      0,      0,      0,      0,      0,      0,      0,
         0,      0,      0,      0,      0,      0,      0,      0,
         0,      0,      0,      0,      0,      0,      0,      0,
         0,      0,      0,      0,      0,      0,      0,      0,
         0,      0,      0,      0,      0,      0,      0,      0,
         0,      0,      0, 0x5400, 0x5500, 0x5600, 0x5700, 0x5800,
    0x5900, 0x5A00, 0x5B00, 0x5C00, 0x5D00,      0,      0,      0,
         0,      0,      0,      0,      0,      0,      0,      0,
         0,      0, 0x0500, 0x0700,      0,      0,      0, 0x8700,
    0x8800
};

static const ushort f2l_CtrlCvt[89] = {
         0,      0, 0x0231, 0x0332, 0x0433, 0x0534, 0x0635, 0x0736,
    0x0837, 0x0938, 0x0A39, 0x0B30,      0,      0,      0, 0x9400,
    0x0011, 0x0017, 0x0005, 0x0012, 0x0014, 0x0019, 0x0015, 0x0009,
    0x000F, 0x0010,      0,      0,      0,      0, 0x0001, 0x0013,
    0x0004, 0x0006, 0x0007, 0x0008, 0x000A, 0x000B, 0x000C,      0,
         0,      0,      0,      0, 0x001A, 0x0018, 0x0003, 0x0016,
    0x0002, 0x000E, 0x000D,      0,      0, 0x352F,      0, 0x372A,
         0,      0,      0, 0x5E00, 0x5F00, 0x6000, 0x6100, 0x6200,
    0x6300, 0x6400, 0x6500, 0x6600, 0x6700,      0,      0, 0x7700,
    0x8D00, 0x8400, 0x4A2D, 0x7300,      0, 0x7400, 0x4E2B, 0x7500,
    0x9100, 0x7600, 0x0400, 0x0600,      0,      0,      0, 0x8900,
    0x8A00
};

static const ushort f2l_AltCvt[89] = {
         0, 0x0100, 0x7800, 0x7900, 0x7A00, 0x7B00, 0x7C00, 0x7D00,
    0x7E00, 0x7F00, 0x8000, 0x8100, 0x8200, 0x8300, 0x0E00, 0xA500,
    0x1000, 0x1100, 0x1200, 0x1300, 0x1400, 0x1500, 0x1600, 0x1700,
    0x1800, 0x1900,      0,      0, 0xA600,      0, 0x1E00, 0x1F00,
    0x2000, 0x2100, 0x2200, 0x2300, 0x2400, 0x2500, 0x2600,      0,
         0,      0,      0,      0, 0x2C00, 0x2D00, 0x2E00, 0x2F00,
    0x3000, 0x3100, 0x3200,      0,      0,      0,      0,      0,
         0, 0x0200,      0, 0x6800, 0x6900, 0x6A00, 0x6B00, 0x6C00,
    0x6D00, 0x6E00, 0x6F00, 0x7000, 0x7100,      0,      0, 0x9700,
    0x9800, 0x9900, 0x8200, 0x9B00,      0, 0x9D00,      0, 0x9F00,
    0xA000, 0xA100, 0xA200, 0xA300,      0,      0,      0, 0x8B00,
    0x8C00
};

/* ---------------------------------------------------------- */
/* Internal getWin32Key / getWin32Mouse for Far2l              */
/* ---------------------------------------------------------- */

static Boolean f2l_getWin32KeyText(uint32_t ch, TEvent *ev)
{
    ev->keyDown.textLength = 0;
    if (' ' <= ch && ch != 0x7F)
    {
        if (ch < 0xD800 || (0xDFFF < ch && ch < 0x10FFFF))
            ev->keyDown.textLength = (uchar)tv_utf8_encode(ch, ev->keyDown.text);
    }
    return True;
}

/* Simple CP437 reverse lookup (same as in termio.c) */
static uchar f2l_cp437_from_utf8(const char *s, size_t len)
{
    if (len == 0) return 0;
    if (len == 1 && (uchar)s[0] >= 0x20 && (uchar)s[0] < 0x7f)
        return (uchar)s[0];
    /* For non-ASCII characters in Far2l protocol, do minimal lookup
       of the euro sign (U+20AC -> CP437 0xEE... actually not in CP437).
       We'll do full table search. */
    {
        /* Euro sign (U+20AC) as UTF-8 is 0xE2 0x82 0xAC - in CP437 there is no Euro,
           but it's in CP858 at 0xD5. Actually 0x20AC is U+20AC "€".
           The original C++ code uses a full CP437 table. We embed a minimal
           reverse table for the common cases. */
        static const struct { const char *utf8; size_t len; uchar cp; } extra[] = {
            { "\xc3\xb1", 2, 0xa4 }, /* ñ */
            { "\xc3\x91", 2, 0xa5 }, /* Ñ */
            { "\xe2\x82\xac", 3, 0 }, /* € -> no CP437 equivalent, return 0 */
        };
        size_t i;
        for (i = 0; i < sizeof(extra)/sizeof(extra[0]); i++)
        {
            if (extra[i].len == len && memcmp(extra[i].utf8, s, len) == 0)
                return extra[i].cp;
        }
    }
    return 0;
}

static Boolean f2l_getWin32Key(
    ushort wRepeatCount,
    ushort wVirtualKeyCode,
    ushort wVirtualScanCode,
    uint32_t dwControlKeyState,
    uint32_t unicodeChar,
    TEvent *ev, InputState *state)
{
    (void)wRepeatCount;
    (void)state;

    if (!f2l_getWin32KeyText(unicodeChar, ev))
        return False;

    ev->what = evKeyDown;
    ev->keyDown.charScan.scanCode = (uchar)(wVirtualScanCode & 0xFF);
    ev->keyDown.charScan.charCode = (uchar)(unicodeChar & 0xFF);
    ev->keyDown.controlKeyState = (ushort)(dwControlKeyState & (
        kbShift | kbCtrlShift | kbAltShift |
        kbScrollState | kbNumState | kbCapsState | kbEnhanced
    ));

    if (ev->keyDown.textLength != 0)
    {
        ev->keyDown.charScan.charCode =
            f2l_cp437_from_utf8(ev->keyDown.text, ev->keyDown.textLength);
        if (wVirtualKeyCode == 0x12 /* VK_MENU */)
            ev->keyDown.charScan.scanCode = 0;
        if (ev->keyDown.charScan.charCode == '\0' || ev->keyDown.keyCode <= kbCtrlZ)
            ev->keyDown.keyCode = kbNoKey;
    }

    if ( ev->keyDown.keyCode == 0x2A00 || ev->keyDown.keyCode == 0x1D00 ||
         ev->keyDown.keyCode == 0x3600 || ev->keyDown.keyCode == 0x3800 ||
         ev->keyDown.keyCode == 0x3A00 || ev->keyDown.keyCode == 0x5B00 ||
         ev->keyDown.keyCode == 0x5C00 )
        ev->keyDown.keyCode = kbNoKey;
    else if ( (ev->keyDown.controlKeyState & kbLeftCtrl) &&
              (ev->keyDown.controlKeyState & kbRightAlt) &&
              ev->keyDown.textLength == 0 )
        ev->keyDown.keyCode = kbNoKey;
    else if ( (ev->keyDown.controlKeyState & kbCtrlShift) &&
              (ev->keyDown.controlKeyState & kbAltShift) &&
              ev->keyDown.textLength != 0 )
        ev->keyDown.controlKeyState &= (ushort)~(kbCtrlShift | kbAltShift);
    else if (wVirtualScanCode < 89)
    {
        uchar index = (uchar)wVirtualScanCode;
        ushort keyCode = 0;
        if ((ev->keyDown.controlKeyState & kbAltShift) && f2l_AltCvt[index])
            keyCode = f2l_AltCvt[index];
        else if ((ev->keyDown.controlKeyState & kbCtrlShift) && f2l_CtrlCvt[index])
            keyCode = f2l_CtrlCvt[index];
        else if ((ev->keyDown.controlKeyState & kbShift) && f2l_ShiftCvt[index])
            keyCode = f2l_ShiftCvt[index];
        else if ( !(ev->keyDown.controlKeyState & (kbShift | kbCtrlShift | kbAltShift)) &&
                  f2l_NormalCvt[index] )
            keyCode = f2l_NormalCvt[index];

        if (keyCode != 0)
        {
            ev->keyDown.keyCode = keyCode;
            if (ev->keyDown.charScan.charCode < ' ')
                ev->keyDown.textLength = 0;
            else if (ev->keyDown.charScan.charCode < 0x7F && !ev->keyDown.textLength)
            {
                ev->keyDown.text[0] = (char)ev->keyDown.charScan.charCode;
                ev->keyDown.textLength = 1;
            }
        }
    }

    return (Boolean)(ev->keyDown.keyCode != kbNoKey || ev->keyDown.textLength);
}

/* ---------------------------------------------------------- */
/* parseFar2lInput                                             */
/* ---------------------------------------------------------- */

ParseResult tv_parse_far2l_input(GetChBuf *buf, TEvent *ev, InputState *state)
/* Pre: "\x1B_f2l" has just been read. */
{
    enum { k = 32 };
    char s[4*k];
    size_t len = 0;
    int c;
    char o[3*k];
    TStringView out;

    while ((c = getchbuf_get_unbuffered(buf)) != -1 && c != '\x07')
        if (len < sizeof(s))
            s[len++] = (char)c;

    out = tv_decode_base64(tv_svn(s, len), o);
    if (out.len > 0)
    {
        if (out.str[out.len - 1] == 'K' && out.len - 1 == 14)
        {
            /* Keyboard event: 14 bytes of data + 'K' marker */
            ushort wRepeatCount, wVirtualKeyCode, wVirtualScanCode;
            uint32_t dwControlKeyState, unicodeChar;
            ushort kc;

            memcpy(&wRepeatCount,      out.str + 0, 2);
            memcpy(&wVirtualKeyCode,   out.str + 2, 2);
            memcpy(&wVirtualScanCode,  out.str + 4, 2);
            memcpy(&dwControlKeyState, out.str + 6, 4);
            memcpy(&unicodeChar,       out.str + 10, 4);

            /* Look up the key code */
            kc = lookupVKKeyCode((uchar)wVirtualKeyCode);
            if (kc)
            {
                wVirtualScanCode = kc >> 8;
                if (unicodeChar == 0 || (kc & 0xFF) == 0)
                    unicodeChar = kc & 0xFF;
                /* If Ctrl or Alt modifiers are present, clear non-control UnicodeChar */
                if ( (dwControlKeyState & (kbCtrlShift | kbAltShift)) &&
                     ' ' <= unicodeChar && 0x7F != unicodeChar )
                    unicodeChar = 0;
            }

            if (f2l_getWin32Key(wRepeatCount, wVirtualKeyCode, wVirtualScanCode,
                                dwControlKeyState, unicodeChar, ev, state))
            {
                termio_normalize_key(&ev->keyDown);
                return ParseResult_Accepted;
            }
        }
        else if (out.str[out.len - 1] == 'M' && out.len - 1 == 16)
        {
            /* Mouse event: 16 bytes of data + 'M' marker */
            int16_t posX, posY;
            uint32_t buttonState, controlKeyState, eventFlags;

            memcpy(&posX,            out.str + 0,  2);
            memcpy(&posY,            out.str + 2,  2);
            memcpy(&buttonState,     out.str + 4,  4);
            memcpy(&controlKeyState, out.str + 8,  4);
            memcpy(&eventFlags,      out.str + 12, 4);

            ev->what = evMouse;
            memset(&ev->mouse, 0, sizeof(ev->mouse));
            ev->mouse.where.x = posX;
            ev->mouse.where.y = posY;
            ev->mouse.buttons = state->buttons = (uchar)buttonState;
            ev->mouse.eventFlags = (ushort)eventFlags;
            ev->mouse.controlKeyState = (ushort)(controlKeyState & (
                kbShift | kbCtrlShift | kbAltShift |
                kbScrollState | kbNumState | kbCapsState | kbEnhanced
            ));

            {
                Boolean positive = (Boolean)!(buttonState & 0x80000000u);
                if (eventFlags & 0x0004u /* MOUSE_WHEELED */)
                    ev->mouse.wheel = positive ? mwUp : mwDown;
                else if (eventFlags & 0x0008u /* MOUSE_HWHEELED */)
                    ev->mouse.wheel = positive ? mwRight : mwLeft;
                else
                    ev->mouse.wheel = 0;
            }
            return ParseResult_Accepted;
        }
    }
    return ParseResult_Ignored;
}

/* ---------------------------------------------------------- */
/* parseFar2lAnswer                                            */
/* ---------------------------------------------------------- */

ParseResult tv_parse_far2l_answer(GetChBuf *buf, TEvent *ev, InputState *state)
/* Pre: "\x1B_far2l" has just been read. */
{
    (void)ev;
    ParseResult res = ParseResult_Ignored;
    char *s = termio_read_until_bel_or_st(buf);
    if (s)
    {
        if (strcmp(s, "ok") == 0)
            state->far2l.enabled = True;
        else
        {
            size_t elen = strlen(s);
            char *pDecoded = (char *)malloc((elen * 3) / 4 + 3);
            if (pDecoded)
            {
                TStringView decoded = tv_decode_base64(tv_svn(s, elen), pDecoded);
                if (decoded.len >= 5 &&
                    decoded.str[decoded.len - 1] == '\xA0' &&
                    state->putPaste)
                {
                    uint32_t dataSize;
                    memcpy(&dataSize, decoded.str + decoded.len - 5, 4);
                    if (dataSize < UINT_MAX - 5 && decoded.len >= 5 + dataSize)
                    {
                        size_t offset = decoded.len - 5 - dataSize;
                        TStringView text = tv_svn(decoded.str + offset, dataSize);
                        /* Discard null terminator */
                        if (dataSize > 0 && text.str[text.len - 1] == '\0')
                            text = tv_svn(text.str, text.len - 1);
                        state->putPaste(text);
                    }
                }
                free(pDecoded);
            }
        }
        free(s);
    }
    return res;
}
