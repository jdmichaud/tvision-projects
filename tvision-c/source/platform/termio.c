/*------------------------------------------------------------*/
/* filename - termio.c                                        */
/*                                                            */
/* Terminal I/O: key normalization, escape sequence parsing    */
/*------------------------------------------------------------*/

#include <tvision/internal/termio.h>
#include <tvision/internal/far2l.h>
#include <tvision/internal/utf8.h>
#include <tvision/internal/base64.h>
#include <stdlib.h>
#include <string.h>
#include <limits.h>

/* ---------------------------------------------------------- */
/* Forward declarations                                       */
/* ---------------------------------------------------------- */

static ParseResult termio_parse_x10_mouse(GetChBuf *buf, TEvent *ev, InputState *state);
static ParseResult termio_parse_sgr_mouse(GetChBuf *buf, TEvent *ev, InputState *state);
static ParseResult termio_parse_csi_key(const CSIData *csi, TEvent *ev, InputState *state);
static ParseResult termio_parse_ss3_key(GetChBuf *buf, TEvent *ev);
static ParseResult termio_parse_kitty_key(const CSIData *csi, TEvent *ev);
static ParseResult termio_parse_dcs(GetChBuf *buf, InputState *state);
static ParseResult termio_parse_osc(GetChBuf *buf, InputState *state);
static ParseResult termio_parse_cpr(const CSIData *csi, InputState *state);
static ParseResult termio_parse_win32_input_mode_key_or_escape_seq(
    const CSIData *csi, InputGetter *in, TEvent *ev, InputState *state);

/* ---------------------------------------------------------- */
/* CP437 reverse lookup for printableFromUtf8                 */
/* ---------------------------------------------------------- */

static const char cp437_to_utf8[256][4] = {
    "\0", "\xe2\x98\xba", "\xe2\x98\xbb", "\xe2\x99\xa5",
    "\xe2\x99\xa6", "\xe2\x99\xa3", "\xe2\x99\xa0", "\xe2\x80\xa2",
    "\xe2\x97\x98", "\xe2\x97\x8b", "\xe2\x97\x99", "\xe2\x99\x82",
    "\xe2\x99\x80", "\xe2\x99\xaa", "\xe2\x99\xab", "\xe2\x98\xbc",
    "\xe2\x96\xba", "\xe2\x97\x84", "\xe2\x86\x95", "\xe2\x80\xbc",
    "\xc2\xb6", "\xc2\xa7", "\xe2\x96\xac", "\xe2\x86\xa8",
    "\xe2\x86\x91", "\xe2\x86\x93", "\xe2\x86\x92", "\xe2\x86\x90",
    "\xe2\x88\x9f", "\xe2\x86\x94", "\xe2\x96\xb2", "\xe2\x96\xbc",
    " ", "!", "\"", "#", "$", "%", "&", "'",
    "(", ")", "*", "+", ",", "-", ".", "/",
    "0", "1", "2", "3", "4", "5", "6", "7",
    "8", "9", ":", ";", "<", "=", ">", "?",
    "@", "A", "B", "C", "D", "E", "F", "G",
    "H", "I", "J", "K", "L", "M", "N", "O",
    "P", "Q", "R", "S", "T", "U", "V", "W",
    "X", "Y", "Z", "[", "\\", "]", "^", "_",
    "`", "a", "b", "c", "d", "e", "f", "g",
    "h", "i", "j", "k", "l", "m", "n", "o",
    "p", "q", "r", "s", "t", "u", "v", "w",
    "x", "y", "z", "{", "|", "}", "~", "\xe2\x8c\x82",
    "\xc3\x87", "\xc3\xbc", "\xc3\xa9", "\xc3\xa2",
    "\xc3\xa4", "\xc3\xa0", "\xc3\xa5", "\xc3\xa7",
    "\xc3\xaa", "\xc3\xab", "\xc3\xa8", "\xc3\xaf",
    "\xc3\xae", "\xc3\xac", "\xc3\x84", "\xc3\x85",
    "\xc3\x89", "\xc3\xa6", "\xc3\x86", "\xc3\xb4",
    "\xc3\xb6", "\xc3\xb2", "\xc3\xbb", "\xc3\xb9",
    "\xc3\xbf", "\xc3\x96", "\xc3\x9c", "\xc2\xa2",
    "\xc2\xa3", "\xc2\xa5", "\xe2\x82\xa7", "\xc6\x92",
    "\xc3\xa1", "\xc3\xad", "\xc3\xb3", "\xc3\xba",
    "\xc3\xb1", "\xc3\x91", "\xc2\xaa", "\xc2\xba",
    "\xc2\xbf", "\xe2\x8c\x90", "\xc2\xac", "\xc2\xbd",
    "\xc2\xbc", "\xc2\xa1", "\xc2\xab", "\xc2\xbb",
    "\xe2\x96\x91", "\xe2\x96\x92", "\xe2\x96\x93", "\xe2\x94\x82",
    "\xe2\x94\xa4", "\xe2\x95\xa1", "\xe2\x95\xa2", "\xe2\x95\x96",
    "\xe2\x95\x95", "\xe2\x95\xa3", "\xe2\x95\x91", "\xe2\x95\x97",
    "\xe2\x95\x9d", "\xe2\x95\x9c", "\xe2\x95\x9b", "\xe2\x94\x90",
    "\xe2\x94\x94", "\xe2\x94\xb4", "\xe2\x94\xac", "\xe2\x94\x9c",
    "\xe2\x94\x80", "\xe2\x94\xbc", "\xe2\x95\x9e", "\xe2\x95\x9f",
    "\xe2\x95\x9a", "\xe2\x95\x94", "\xe2\x95\xa9", "\xe2\x95\xa6",
    "\xe2\x95\xa0", "\xe2\x95\x90", "\xe2\x95\xac", "\xe2\x95\xa7",
    "\xe2\x95\xa8", "\xe2\x95\xa4", "\xe2\x95\xa5", "\xe2\x95\x99",
    "\xe2\x95\x98", "\xe2\x95\x92", "\xe2\x95\x93", "\xe2\x95\xab",
    "\xe2\x95\xaa", "\xe2\x94\x98", "\xe2\x94\x8c", "\xe2\x96\x88",
    "\xe2\x96\x84", "\xe2\x96\x8c", "\xe2\x96\x90", "\xe2\x96\x80",
    "\xce\xb1", "\xc3\x9f", "\xce\x93", "\xcf\x80",
    "\xce\xa3", "\xcf\x83", "\xc2\xb5", "\xcf\x84",
    "\xce\xa6", "\xce\x98", "\xce\xa9", "\xce\xb4",
    "\xe2\x88\x9e", "\xcf\x86", "\xce\xb5", "\xe2\x88\xa9",
    "\xe2\x89\xa1", "\xc2\xb1", "\xe2\x89\xa5", "\xe2\x89\xa4",
    "\xe2\x8c\xa0", "\xe2\x8c\xa1", "\xc3\xb7", "\xe2\x89\x88",
    "\xc2\xb0", "\xe2\x88\x99", "\xc2\xb7", "\xe2\x88\x9a",
    "\xe2\x81\xbf", "\xc2\xb2", "\xe2\x96\xa0", " "
};

/* Simple reverse lookup: UTF-8 string -> CP437 byte, returns 0 if not found */
static uchar cp437_from_utf8(const char *s, size_t len)
{
    int i;
    if (len == 0) return 0;
    /* ASCII fast path */
    if (len == 1 && (uchar)s[0] >= 0x20 && (uchar)s[0] < 0x7f)
        return (uchar)s[0];
    /* Search the table */
    for (i = 0; i < 256; i++)
    {
        const char *entry = cp437_to_utf8[i];
        size_t elen = strlen(entry);
        if (elen == len && memcmp(entry, s, len) == 0)
            return (uchar)i;
    }
    return 0;
}

static uchar cp437_printable_from_utf8(const char *s, size_t len)
{
    uchar c = cp437_from_utf8(s, len);
    if (c < ' ') return 0;
    return c;
}

/* ---------------------------------------------------------- */
/* GetChBuf implementation                                    */
/* ---------------------------------------------------------- */

void getchbuf_init(GetChBuf *self, InputGetter *in)
{
    self->in = in;
    self->size = 0;
}

int getchbuf_get_unbuffered(GetChBuf *self)
{
    return self->in->get(self->in);
}

int getchbuf_get(GetChBuf *self, Boolean keepErr)
{
    if (self->size < GETCHBUF_MAX_SIZE)
    {
        int k = self->in->get(self->in);
        if (keepErr || k != -1)
            self->keys[self->size++] = k;
        return k;
    }
    return -1;
}

int getchbuf_last(GetChBuf *self, uint i)
{
    if (i < self->size)
        return self->keys[self->size - 1 - i];
    return -1;
}

void getchbuf_unget(GetChBuf *self)
{
    int k;
    if (self->size && (k = self->keys[--self->size]) != -1)
        self->in->unget(self->in, k);
}

void getchbuf_reject(GetChBuf *self)
{
    while (self->size)
        getchbuf_unget(self);
}

Boolean getchbuf_getNum(GetChBuf *self, uint *result)
{
    uint num = 0, digits = 0;
    int k;
    while ((k = getchbuf_get(self, True)) != -1 && '0' <= k && k <= '9')
    {
        num = 10 * num + (uint)(k - '0');
        ++digits;
    }
    if (digits)
    {
        *result = num;
        return True;
    }
    return False;
}

Boolean getchbuf_getInt(GetChBuf *self, int *result)
{
    int num = 0, digits = 0, sign = 1;
    int k = getchbuf_get(self, True);
    if (k == '-')
    {
        sign = -1;
        k = getchbuf_get(self, True);
    }
    while (k != -1 && '0' <= k && k <= '9')
    {
        num = 10 * num + (k - '0');
        ++digits;
        k = getchbuf_get(self, True);
    }
    if (digits)
    {
        *result = sign * num;
        return True;
    }
    return False;
}

Boolean getchbuf_readStr(GetChBuf *self, const char *str)
{
    uint origSize = self->size;
    size_t i = 0;
    size_t slen = strlen(str);
    while (i < slen && getchbuf_get(self, False) == (uchar)str[i])
        ++i;
    if (i == slen)
        return True;
    while (origSize < self->size)
        getchbuf_unget(self);
    return False;
}

/* ---------------------------------------------------------- */
/* CSIData implementation                                     */
/* ---------------------------------------------------------- */

Boolean csidata_read_from(CSIData *self, GetChBuf *buf)
/* Pre: "\x1B[" has just been read. */
{
    uint i;
    self->length = 0;
    self->terminator = 0;
    memset(self->values, 0, sizeof(self->values));
    memset(self->separators, 0, sizeof(self->separators));

    for (i = 0; i < CSI_MAX_LENGTH; ++i)
    {
        if (!getchbuf_getNum(buf, &self->values[i]))
            self->values[i] = UINT_MAX;
        {
            int k = getchbuf_last(buf, 0);
            if (k == -1)
                return False;
            if (k == ';' || k == ':')
                self->separators[i] = (char)k;
            else
            {
                self->terminator = (char)k;
                self->length = i + 1;
                return True;
            }
        }
    }
    return False;
}

uint csidata_get_value(const CSIData *self, uint i, uint defaultVal)
{
    if (i < self->length && self->values[i] != UINT_MAX)
        return self->values[i];
    return defaultVal;
}

char csidata_get_separator(const CSIData *self, uint i)
{
    if (self->length > 0 && i < self->length - 1)
        return self->separators[i];
    return '\0';
}

/* ---------------------------------------------------------- */
/* Modded key code lookup tables                              */
/* ---------------------------------------------------------- */

typedef struct ModdedKeyEntry {
    ushort keyCode;
    ushort shift;
    ushort ctrl;
    ushort alt;
} ModdedKeyEntry;

static const ModdedKeyEntry moddedKeyCodes[] = {
    { 'A',     0,          kbCtrlA,     kbAltA },
    { 'B',     0,          kbCtrlB,     kbAltB },
    { 'C',     0,          kbCtrlC,     kbAltC },
    { 'D',     0,          kbCtrlD,     kbAltD },
    { 'E',     0,          kbCtrlE,     kbAltE },
    { 'F',     0,          kbCtrlF,     kbAltF },
    { 'G',     0,          kbCtrlG,     kbAltG },
    { 'H',     0,          kbCtrlH,     kbAltH },
    { 'I',     0,          kbCtrlI,     kbAltI },
    { 'J',     0,          kbCtrlJ,     kbAltJ },
    { 'K',     0,          kbCtrlK,     kbAltK },
    { 'L',     0,          kbCtrlL,     kbAltL },
    { 'M',     0,          kbCtrlM,     kbAltM },
    { 'N',     0,          kbCtrlN,     kbAltN },
    { 'O',     0,          kbCtrlO,     kbAltO },
    { 'P',     0,          kbCtrlP,     kbAltP },
    { 'Q',     0,          kbCtrlQ,     kbAltQ },
    { 'R',     0,          kbCtrlR,     kbAltR },
    { 'S',     0,          kbCtrlS,     kbAltS },
    { 'T',     0,          kbCtrlT,     kbAltT },
    { 'U',     0,          kbCtrlU,     kbAltU },
    { 'V',     0,          kbCtrlV,     kbAltV },
    { 'W',     0,          kbCtrlW,     kbAltW },
    { 'X',     0,          kbCtrlX,     kbAltX },
    { 'Y',     0,          kbCtrlY,     kbAltY },
    { 'Z',     0,          kbCtrlZ,     kbAltZ },
    { '1',     0,          0,           kbAlt1 },
    { '2',     0,          0,           kbAlt2 },
    { '3',     0,          0,           kbAlt3 },
    { '4',     0,          0,           kbAlt4 },
    { '5',     0,          0,           kbAlt5 },
    { '6',     0,          0,           kbAlt6 },
    { '7',     0,          0,           kbAlt7 },
    { '8',     0,          0,           kbAlt8 },
    { '9',     0,          0,           kbAlt9 },
    { '0',     0,          0,           kbAlt0 },
    { ' ',     0,          0,           kbAltSpace },
    { '-',     0,          0,           kbAltMinus },
    { '=',     0,          0,           kbAltEqual },
    { kbF1,    kbShiftF1,  kbCtrlF1,    kbAltF1 },
    { kbF2,    kbShiftF2,  kbCtrlF2,    kbAltF2 },
    { kbF3,    kbShiftF3,  kbCtrlF3,    kbAltF3 },
    { kbF4,    kbShiftF4,  kbCtrlF4,    kbAltF4 },
    { kbF5,    kbShiftF5,  kbCtrlF5,    kbAltF5 },
    { kbF6,    kbShiftF6,  kbCtrlF6,    kbAltF6 },
    { kbF7,    kbShiftF7,  kbCtrlF7,    kbAltF7 },
    { kbF8,    kbShiftF8,  kbCtrlF8,    kbAltF8 },
    { kbF9,    kbShiftF9,  kbCtrlF9,    kbAltF9 },
    { kbF10,   kbShiftF10, kbCtrlF10,   kbAltF10 },
    { kbF11,   kbShiftF11, kbCtrlF11,   kbAltF11 },
    { kbF12,   kbShiftF12, kbCtrlF12,   kbAltF12 },
    { kbEsc,   0,          0,           kbAltEsc },
    { kbBack,  0,          kbCtrlBack,  kbAltBack },
    { kbTab,   kbShiftTab, kbCtrlTab,   kbAltTab },
    { kbEnter, 0,          kbCtrlEnter, kbAltEnter },
    { kbHome,  0,          kbCtrlHome,  kbAltHome },
    { kbUp,    0,          kbCtrlUp,    kbAltUp },
    { kbPgUp,  0,          kbCtrlPgUp,  kbAltPgUp },
    { kbLeft,  0,          kbCtrlLeft,  kbAltLeft },
    { kbRight, 0,          kbCtrlRight, kbAltRight },
    { kbEnd,   0,          kbCtrlEnd,   kbAltEnd },
    { kbDown,  0,          kbCtrlDown,  kbAltDown },
    { kbPgDn,  0,          kbCtrlPgDn,  kbAltPgDn },
    { kbIns,   kbShiftIns, kbCtrlIns,   kbAltIns },
    { kbDel,   kbShiftDel, kbCtrlDel,   kbAltDel },
};

static const size_t moddedKeyCodesCount =
    sizeof(moddedKeyCodes) / sizeof(moddedKeyCodes[0]);

static ushort getModdedKeyCode(ushort keyCode, ushort tvMods)
{
    /* Modifier precedence: Shift < Ctrl < Alt. */
    int largestMod = (tvMods & kbLeftAlt)  ? 2
                   : (tvMods & kbLeftCtrl) ? 1
                   : 0;
    size_t i;
    for (i = 0; i < moddedKeyCodesCount; i++)
    {
        if (moddedKeyCodes[i].keyCode == keyCode)
        {
            switch (largestMod)
            {
                case 0: return moddedKeyCodes[i].shift;
                case 1: return moddedKeyCodes[i].ctrl;
                case 2: return moddedKeyCodes[i].alt;
            }
        }
    }
    return 0;
}

/* ---------------------------------------------------------- */
/* Key conversion helpers                                     */
/* ---------------------------------------------------------- */

#define XTermModDefault 1u

static KeyDownEvent keyWithXTermMods(ushort keyCode, uint mods)
{
    KeyDownEvent keyDown;
    memset(&keyDown, 0, sizeof(keyDown));

    mods -= XTermModDefault;
    {
        ushort tvMods =
              (kbShift    & (ushort)(-(int)(mods & 1)))
            | (kbLeftAlt  & (ushort)(-(int)((mods >> 1) & 1)))
            | (kbLeftCtrl & (ushort)(-(int)((mods >> 2) & 1)))
            ;
        keyDown.keyCode = keyCode;
        keyDown.controlKeyState = tvMods;
        termio_normalize_key(&keyDown);
    }
    return keyDown;
}

static Boolean isAlpha(uint32_t ascii)
{
    return (Boolean)(' ' <= ascii && ascii < 127);
}

static Boolean isAsciiLetter(uint32_t ch)
{
    return (Boolean)(('A' <= ch && ch <= 'Z') || ('a' <= ch && ch <= 'z'));
}

static Boolean isPrivate(uint32_t codepoint)
{
    return (Boolean)(57344 <= codepoint && codepoint <= 63743);
}

static Boolean keyFromCodepoint(uint value, uint mods, KeyDownEvent *keyDown)
{
    ushort keyCode = 0;
    switch (value)
    {
        case     8: keyCode = kbBack;   break;
        case     9: keyCode = kbTab;    break;
        case    13: keyCode = kbEnter;  break;
        case    27: keyCode = kbEsc;    break;
        case   127: keyCode = kbBack;   break;
        /* Functional keys (Kitty protocol) */
        case 57399: keyCode = '0';      break;
        case 57400: keyCode = '1';      break;
        case 57401: keyCode = '2';      break;
        case 57402: keyCode = '3';      break;
        case 57403: keyCode = '4';      break;
        case 57404: keyCode = '5';      break;
        case 57405: keyCode = '6';      break;
        case 57406: keyCode = '7';      break;
        case 57407: keyCode = '8';      break;
        case 57408: keyCode = '9';      break;
        case 57409: keyCode = '.';      break;
        case 57410: keyCode = '/';      break;
        case 57411: keyCode = '*';      break;
        case 57412: keyCode = '-';      break;
        case 57413: keyCode = '+';      break;
        case 57414: keyCode = kbEnter;  break;
        case 57415: keyCode = '=';      break;
        case 57416: keyCode = ',';      break;
        case 57417: keyCode = kbLeft;   break;
        case 57418: keyCode = kbRight;  break;
        case 57419: keyCode = kbUp;     break;
        case 57420: keyCode = kbDown;   break;
        case 57421: keyCode = kbPgUp;   break;
        case 57422: keyCode = kbPgDn;   break;
        case 57423: keyCode = kbHome;   break;
        case 57424: keyCode = kbEnd;    break;
        case 57425: keyCode = kbIns;    break;
        case 57426: keyCode = kbDel;    break;
        default:
            if (isAlpha(value))
                keyCode = (ushort)value;
    }
    *keyDown = keyWithXTermMods(keyCode, mods);
    if ( isAlpha(keyDown->keyCode) ||
         (keyDown->keyCode == 0 && ' ' <= value && !isPrivate(value)) )
    {
        uint32_t codepoint = keyDown->keyCode == 0 ? value : keyDown->keyCode;
        keyDown->textLength = (uchar)tv_utf8_encode(codepoint, keyDown->text);
        keyDown->charScan.charCode =
            cp437_printable_from_utf8(keyDown->text, keyDown->textLength);
    }
    return (Boolean)(keyDown->keyCode != 0 || keyDown->textLength != 0);
}

static Boolean keyFromLetter(uint letter, uint mod, KeyDownEvent *keyDown)
{
    ushort keyCode = 0;
    switch (letter)
    {
        case 'A': keyCode = kbUp;    break;
        case 'B': keyCode = kbDown;  break;
        case 'C': keyCode = kbRight; break;
        case 'D': keyCode = kbLeft;  break;
        case 'E': keyCode = kbNoKey; break; /* Numpad 5, "KP_Begin" */
        case 'F': keyCode = kbEnd;   break;
        case 'H': keyCode = kbHome;  break;
        case 'P': keyCode = kbF1;    break;
        case 'Q': keyCode = kbF2;    break;
        case 'R': keyCode = kbF3;    break;
        case 'S': keyCode = kbF4;    break;
        case 'Z': keyCode = kbTab;   break;
        /* Keypad in XTerm (SS3) */
        case 'j': keyCode = '*';      break;
        case 'k': keyCode = '+';      break;
        case 'm': keyCode = '-';      break;
        case 'M': keyCode = kbEnter;  break;
        case 'n': keyCode = kbDel;    break;
        case 'o': keyCode = '/';      break;
        case 'p': keyCode = kbIns;    break;
        case 'q': keyCode = kbEnd;    break;
        case 'r': keyCode = kbDown;   break;
        case 's': keyCode = kbPgDn;   break;
        case 't': keyCode = kbLeft;   break;
        case 'u': keyCode = kbNoKey;  break; /* Numpad 5 */
        case 'v': keyCode = kbRight;  break;
        case 'w': keyCode = kbHome;   break;
        case 'x': keyCode = kbUp;     break;
        case 'y': keyCode = kbPgUp;   break;
        default: return False;
    }
    *keyDown = keyWithXTermMods(keyCode, mod);
    if (isAlpha(keyDown->keyCode))
    {
        keyDown->text[0] = (char)keyDown->keyCode;
        keyDown->textLength = 1;
    }
    return True;
}

/* ---------------------------------------------------------- */
/* normalizeKey                                               */
/* ---------------------------------------------------------- */

void termio_normalize_key(KeyDownEvent *keyDown)
{
    TKey tKey = tkey_create(keyDown->keyCode, keyDown->controlKeyState);
    ushort newMods = tKey.mods & (kbShift | kbLeftCtrl | kbLeftAlt);
    if (newMods != 0)
    {
        ushort kc = getModdedKeyCode(tKey.code, newMods);
        if (kc)
        {
            keyDown->keyCode = kc;
            if (keyDown->charScan.charCode < ' ')
                keyDown->textLength = 0;
        }
    }
    /* TKey does not distinguish left/right modifiers, so preserve those
       when available. */
    {
        ushort origMods = keyDown->controlKeyState;
        keyDown->controlKeyState =
            ((origMods | newMods) & ~(kbCtrlShift | kbAltShift))
          | ((origMods & kbCtrlShift ? origMods : newMods) & kbCtrlShift)
          | ((origMods & kbAltShift ? origMods : newMods) & kbAltShift)
            ;
    }
}

/* ---------------------------------------------------------- */
/* readUntilBelOrSt                                           */
/* ---------------------------------------------------------- */

char *termio_read_until_bel_or_st(GetChBuf *buf)
{
    size_t capacity = 1024;
    size_t len = 0;
    char *s = (char *)malloc(capacity);
    if (s)
    {
        int prev = '\0';
        int c;
        while ((c = getchbuf_get_unbuffered(buf)) != -1)
        {
            if (c == '\x07') /* BEL */
                break;
            if (c == '\\' && prev == '\x1B') /* ST */
            {
                len -= (len > 0);
                break;
            }
            if (capacity == len + 1)
            {
                void *tmp = realloc(s, capacity * 2);
                if (tmp)
                {
                    s = (char *)tmp;
                    capacity *= 2;
                }
                else
                {
                    free(s);
                    s = NULL;
                }
            }
            if (s)
                s[len++] = (char)c;
            prev = c;
        }
        if (s)
            s[len] = '\0';
        return s;
    }
    return NULL;
}

/* ---------------------------------------------------------- */
/* parseEvent and parseEscapeSeq                              */
/* ---------------------------------------------------------- */

ParseResult termio_parse_event(GetChBuf *buf, TEvent *ev, InputState *state)
{
    if (getchbuf_get(buf, False) == '\x1B')
        return termio_parse_escape_seq(buf, ev, state);
    return ParseResult_Rejected;
}

ParseResult termio_parse_escape_seq(GetChBuf *buf, TEvent *ev, InputState *state)
/* Pre: "\x1B" has just been read. */
{
    ParseResult res = ParseResult_Rejected;
    int ch = getchbuf_get(buf, False);
    switch (ch)
    {
        case '_':
            if (getchbuf_readStr(buf, "f2l"))
                return tv_parse_far2l_input(buf, ev, state);
            if (getchbuf_readStr(buf, "far2l"))
                return tv_parse_far2l_answer(buf, ev, state);
            break;
        case '[':
        {
            int ch2 = getchbuf_get(buf, False);
            switch (ch2)
            {
                case 'M':
                    return termio_parse_x10_mouse(buf, ev, state) == ParseResult_Accepted
                        ? ParseResult_Accepted : ParseResult_Ignored;
                case '<':
                    return termio_parse_sgr_mouse(buf, ev, state) == ParseResult_Accepted
                        ? ParseResult_Accepted : ParseResult_Ignored;
                default:
                {
                    CSIData csi;
                    getchbuf_unget(buf);
                    if (csidata_read_from(&csi, buf))
                    {
                        switch (csi.terminator)
                        {
                            case 'u':
                                return termio_parse_kitty_key(&csi, ev);
                            case 'R':
                                return termio_parse_cpr(&csi, state);
                            case '_':
                                return termio_parse_win32_input_mode_key_or_escape_seq(
                                    &csi, buf->in, ev, state);
                            default:
                                return termio_parse_csi_key(&csi, ev, state);
                        }
                    }
                    break;
                }
            }
            break;
        }
        case 'O':
            return termio_parse_ss3_key(buf, ev);
        case 'P':
            return termio_parse_dcs(buf, state);
        case ']':
            return termio_parse_osc(buf, state);
        case '\x1B':
            res = termio_parse_escape_seq(buf, ev, state);
            if (res == ParseResult_Accepted && ev->what == evKeyDown)
            {
                ev->keyDown.controlKeyState |= kbLeftAlt;
                termio_normalize_key(&ev->keyDown);
            }
            break;
    }
    return res;
}

/* ---------------------------------------------------------- */
/* Mouse parsing                                              */
/* ---------------------------------------------------------- */

enum { mmAlt = 0x08, mmCtrl = 0x10 };

static ParseResult termio_parse_x10_mouse(GetChBuf *buf, TEvent *ev, InputState *state)
/* Pre: "\x1B[M" has just been read. */
{
    uint butm = (uint)getchbuf_get(buf, False);
    uint mod = butm & (mmAlt | mmCtrl);
    uint but = (butm & ~(mmAlt | mmCtrl)) - 32;
    int col, row;
    int *coords[2];

    if (255 - 32 < but) return ParseResult_Rejected;

    coords[0] = &col;
    coords[1] = &row;
    {
        int ci;
        for (ci = 0; ci < 2; ci++)
        {
            int val = getchbuf_get(buf, False);
            if (val < 0 || 255 < val)
                return ParseResult_Rejected;
            if (val > 32)
                val -= 32;
            else
                val += (256 - 32);
            --val;
            *coords[ci] = val;
        }
    }

    ev->what = evMouse;
    memset(&ev->mouse, 0, sizeof(ev->mouse));
    ev->mouse.where.x = col;
    ev->mouse.where.y = row;
    ev->mouse.controlKeyState =
        (ushort)((-(int)!!(mod & mmAlt)) & kbLeftAlt) |
        (ushort)((-(int)!!(mod & mmCtrl)) & kbLeftCtrl);
    switch (but)
    {
        case 0: case 32:
            state->buttons |= mbLeftButton; break;
        case 1: case 33:
            state->buttons |= mbMiddleButton; break;
        case 2: case 34:
            state->buttons |= mbRightButton; break;
        case 3: state->buttons = 0; break;
        case 64: ev->mouse.wheel = mwUp; break;
        case 65: ev->mouse.wheel = mwDown; break;
    }
    ev->mouse.buttons = state->buttons;
    return ParseResult_Accepted;
}

static ParseResult termio_parse_sgr_mouse(GetChBuf *buf, TEvent *ev, InputState *state)
/* Pre: "\x1B[<" has just been read. */
{
    uint butm;
    uint mod, but;
    int col, row;
    uint type;

    if (!getchbuf_getNum(buf, &butm)) return ParseResult_Rejected;
    mod = butm & (mmAlt | mmCtrl);
    but = butm & ~(mmAlt | mmCtrl);
    if (!getchbuf_getInt(buf, &col) || !getchbuf_getInt(buf, &row))
        return ParseResult_Rejected;
    row = tv_max(row, 1);
    col = tv_max(col, 1);
    --row; --col;
    type = (uint)getchbuf_last(buf, 0);
    if (!(type == 'M' || type == 'm')) return ParseResult_Rejected;

    ev->what = evMouse;
    memset(&ev->mouse, 0, sizeof(ev->mouse));
    ev->mouse.where.x = col;
    ev->mouse.where.y = row;
    ev->mouse.controlKeyState =
        (ushort)((-(int)!!(mod & mmAlt)) & kbLeftAlt) |
        (ushort)((-(int)!!(mod & mmCtrl)) & kbLeftCtrl);

    if (type == 'M')
    {
        switch (but)
        {
            case 0: case 32:
                state->buttons |= mbLeftButton; break;
            case 1: case 33:
                state->buttons |= mbMiddleButton; break;
            case 2: case 34:
                state->buttons |= mbRightButton; break;
            case 64: ev->mouse.wheel = mwUp; break;
            case 65: ev->mouse.wheel = mwDown; break;
        }
    }
    else
    {
        switch (but)
        {
            case 0: state->buttons &= (uchar)~mbLeftButton; break;
            case 1: state->buttons &= (uchar)~mbMiddleButton; break;
            case 2: state->buttons &= (uchar)~mbRightButton; break;
        }
    }
    ev->mouse.buttons = state->buttons;
    return ParseResult_Accepted;
}

/* ---------------------------------------------------------- */
/* CSI key parsing                                            */
/* ---------------------------------------------------------- */

static ParseResult termio_parse_csi_key(const CSIData *csi, TEvent *ev, InputState *state)
{
    uint terminator = (uint)(uchar)csi->terminator;
    if (csi->length == 1 && terminator == '~')
    {
        uint val = csidata_get_value(csi, 0, 1);
        memset(&ev->keyDown, 0, sizeof(ev->keyDown));
        switch (val)
        {
            case 1:  ev->keyDown.keyCode = kbHome; break;
            case 2:  ev->keyDown.keyCode = kbIns;  break;
            case 3:  ev->keyDown.keyCode = kbDel;  break;
            case 4:  ev->keyDown.keyCode = kbEnd;  break;
            case 5:  ev->keyDown.keyCode = kbPgUp; break;
            case 6:  ev->keyDown.keyCode = kbPgDn; break;
            case 11: ev->keyDown.keyCode = kbF1;   break;
            case 12: ev->keyDown.keyCode = kbF2;   break;
            case 13: ev->keyDown.keyCode = kbF3;   break;
            case 14: ev->keyDown.keyCode = kbF4;   break;
            case 15: ev->keyDown.keyCode = kbF5;   break;
            case 17: ev->keyDown.keyCode = kbF6;   break;
            case 18: ev->keyDown.keyCode = kbF7;   break;
            case 19: ev->keyDown.keyCode = kbF8;   break;
            case 20: ev->keyDown.keyCode = kbF9;   break;
            case 21: ev->keyDown.keyCode = kbF10;  break;
            case 23: ev->keyDown.keyCode = kbShiftF1; ev->keyDown.controlKeyState = kbShift; break;
            case 24: ev->keyDown.keyCode = kbShiftF2; ev->keyDown.controlKeyState = kbShift; break;
            case 25: ev->keyDown.keyCode = kbShiftF3; ev->keyDown.controlKeyState = kbShift; break;
            case 26: ev->keyDown.keyCode = kbShiftF4; ev->keyDown.controlKeyState = kbShift; break;
            case 28: ev->keyDown.keyCode = kbShiftF5; ev->keyDown.controlKeyState = kbShift; break;
            case 29: ev->keyDown.keyCode = kbShiftF6; ev->keyDown.controlKeyState = kbShift; break;
            case 31: ev->keyDown.keyCode = kbShiftF7; ev->keyDown.controlKeyState = kbShift; break;
            case 32: ev->keyDown.keyCode = kbShiftF8; ev->keyDown.controlKeyState = kbShift; break;
            case 33: ev->keyDown.keyCode = kbShiftF9; ev->keyDown.controlKeyState = kbShift; break;
            case 34: ev->keyDown.keyCode = kbShiftF10; ev->keyDown.controlKeyState = kbShift; break;
            case 200: state->bracketedPaste = True; return ParseResult_Ignored;
            case 201: state->bracketedPaste = False; return ParseResult_Ignored;
            default: return ParseResult_Rejected;
        }
    }
    else if (csi->length == 1 && csidata_get_value(csi, 0, 1) == 1)
    {
        if (!keyFromLetter(terminator, XTermModDefault, &ev->keyDown))
            return ParseResult_Rejected;
    }
    else if (csi->length == 2 && csidata_get_separator(csi, 0) == ';')
    {
        uint mod = csidata_get_value(csi, 1, 1);
        if (csidata_get_value(csi, 0, 1) == 1)
        {
            if (!keyFromLetter(terminator, mod, &ev->keyDown))
                return ParseResult_Rejected;
        }
        else if (terminator == '~')
        {
            ushort keyCode = 0;
            switch (csidata_get_value(csi, 0, 1))
            {
                case  2: keyCode = kbIns;  break;
                case  3: keyCode = kbDel;  break;
                case  5: keyCode = kbPgUp; break;
                case  6: keyCode = kbPgDn; break;
                case 11: keyCode = kbF1;   break;
                case 12: keyCode = kbF2;   break;
                case 13: keyCode = kbF3;   break;
                case 14: keyCode = kbF4;   break;
                case 15: keyCode = kbF5;   break;
                case 17: keyCode = kbF6;   break;
                case 18: keyCode = kbF7;   break;
                case 19: keyCode = kbF8;   break;
                case 20: keyCode = kbF9;   break;
                case 21: keyCode = kbF10;  break;
                case 23: keyCode = kbF11;  break;
                case 24: keyCode = kbF12;  break;
                case 29: keyCode = kbNoKey; break;
                default: return ParseResult_Rejected;
            }
            ev->keyDown = keyWithXTermMods(keyCode, csidata_get_value(csi, 1, 1));
        }
        else
            return ParseResult_Rejected;
    }
    else if ( csi->length == 3 &&
              csidata_get_value(csi, 0, 1) == 27 &&
              csidata_get_separator(csi, 0) == ';' &&
              csidata_get_separator(csi, 1) == ';' &&
              terminator == '~' )
    {
        /* XTerm's "modifyOtherKeys" mode */
        uint key = csidata_get_value(csi, 2, 1);
        uint mod = csidata_get_value(csi, 1, 1);
        if (!keyFromCodepoint(key, mod, &ev->keyDown))
            return ParseResult_Ignored;
    }
    else
        return ParseResult_Rejected;

    ev->what = evKeyDown;
    return ParseResult_Accepted;
}

/* ---------------------------------------------------------- */
/* SS3 key parsing                                            */
/* ---------------------------------------------------------- */

static ParseResult termio_parse_ss3_key(GetChBuf *buf, TEvent *ev)
/* Pre: "\x1BO" has just been read. */
/* Handles both modified (ESC O <mod> <letter>) and unmodified (ESC O <letter>)
   SS3 sequences.  Unmodified F1-F4 send ESC O P/Q/R/S. */
{
    uint mod;
    uint key;
    if (!getchbuf_getNum(buf, &mod))
    {
        /* No number found -- the character already consumed by getNum is
           the letter itself (e.g. 'P' for F1).  Use default modifier. */
        mod = XTermModDefault;
    }
    key = (uint)getchbuf_last(buf, 0);
    if (!keyFromLetter(key, mod, &ev->keyDown)) return ParseResult_Rejected;
    ev->what = evKeyDown;
    return ParseResult_Accepted;
}

/* ---------------------------------------------------------- */
/* Kitty keyboard protocol parsing                            */
/* ---------------------------------------------------------- */

static ParseResult termio_parse_kitty_key(const CSIData *csi, TEvent *ev)
{
    uint kittyKeyCode = 0;
    uint kittyShiftedKeyCode = 0;
    uint kittyBaseLayoutKey = 0;
    uint kittyModifiers = 1;
    uint kittyEventType = 1;
    uint kittyText = 0;
    uint i = 0;
    uint codepoint;

    if (csi->length < 1 || csi->terminator != 'u')
        return ParseResult_Rejected;

    kittyKeyCode = csidata_get_value(csi, i++, 0);
    if (i < csi->length && csidata_get_separator(csi, i - 1) == ':')
        kittyShiftedKeyCode = csidata_get_value(csi, i++, 0);
    if (i < csi->length && csidata_get_separator(csi, i - 1) == ':')
        kittyBaseLayoutKey = csidata_get_value(csi, i++, 0);
    if (i < csi->length)
        kittyModifiers = csidata_get_value(csi, i++, 1);
    if (i < csi->length && csidata_get_separator(csi, i - 1) == ':')
        kittyEventType = csidata_get_value(csi, i++, 1);
    if (i < csi->length)
        kittyText = csidata_get_value(csi, i++, 0);

    if (kittyEventType != 1)
        return ParseResult_Ignored;

    codepoint = kittyKeyCode;
    if (kittyText != 0)
        codepoint = kittyText;
    else if (kittyShiftedKeyCode != 0)
        codepoint = kittyShiftedKeyCode;

    if (!keyFromCodepoint(codepoint, kittyModifiers, &ev->keyDown))
        return ParseResult_Ignored;

    /* When the unicode-key-code isn't an ASCII letter, but the base-layout-key
       is, and at the same time the Ctrl or Alt modifiers are present,
       initialize the event's keyCode as if it was Ctrl/Alt + A-Z. */
    if ( !isAsciiLetter(kittyKeyCode) && isAsciiLetter(kittyBaseLayoutKey) &&
         (ev->keyDown.controlKeyState & (kbCtrlShift | kbAltShift)) != 0 )
    {
        char upperBaseLayoutKey = (char)(kittyBaseLayoutKey - 'a' + 'A');
        ev->keyDown.keyCode = getModdedKeyCode((ushort)(uchar)upperBaseLayoutKey, ev->keyDown.controlKeyState);
    }

    ev->what = evKeyDown;
    return ParseResult_Accepted;
}

/* ---------------------------------------------------------- */
/* DCS parsing                                                */
/* ---------------------------------------------------------- */

static ParseResult termio_parse_dcs(GetChBuf *buf, InputState *state)
/* Pre: '\x1BP' has just been read. */
{
    char *s = termio_read_until_bel_or_st(buf);
    if (s)
    {
        if (strstr(s, "726561642d636c6970626f617264"))
            state->hasFullOsc52 = True;
        free(s);
    }
    return ParseResult_Ignored;
}

/* ---------------------------------------------------------- */
/* OSC parsing                                                */
/* ---------------------------------------------------------- */

static ParseResult termio_parse_osc(GetChBuf *buf, InputState *state)
/* Pre: '\x1B]' has just been read. */
{
    char *s = termio_read_until_bel_or_st(buf);
    if (s)
    {
        size_t slen = strlen(s);
        if (slen > 3 && memcmp(s, "52;", 3) == 0)
        {
            char *begin = (char *)memchr(s + 3, ';', slen - 3);
            if (begin)
            {
                if (!state->hasFullOsc52)
                    state->hasFullOsc52 = True;
                else if (state->putPaste)
                {
                    size_t offset = (size_t)(begin + 1 - s);
                    TStringView encoded = tv_svn(s + offset, slen - offset);
                    char *pDecoded = (char *)malloc((encoded.len * 3) / 4 + 3);
                    if (pDecoded)
                    {
                        TStringView decoded = tv_decode_base64(encoded, pDecoded);
                        state->putPaste(decoded);
                        free(pDecoded);
                    }
                }
            }
        }
        else if (slen > 3 && memcmp(s, "60;", 3) == 0)
        {
            if (strstr(s + 3, "allowWindowOps"))
                state->hasFullOsc52 = True;
        }
        free(s);
    }
    return ParseResult_Ignored;
}

/* ---------------------------------------------------------- */
/* CPR parsing                                                */
/* ---------------------------------------------------------- */

static ParseResult termio_parse_cpr(const CSIData *csi, InputState *state)
{
    if (csi->length != 2 || csidata_get_separator(csi, 0) != ';')
        return ParseResult_Rejected;
    state->gotDsrResponse = True;
    return ParseResult_Ignored;
}

/* ---------------------------------------------------------- */
/* Win32 input mode key conversion tables                     */
/* ---------------------------------------------------------- */

/* NormalCvt / ShiftCvt / CtrlCvt / AltCvt tables from THardwareInfo,
   indices 0..88 (virtual scan codes). Exact copy from hardwrvr.cpp. */

static const ushort NormalCvt[89] = {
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

static const ushort ShiftCvt[89] = {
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

static const ushort CtrlCvt[89] = {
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

static const ushort AltCvt[89] = {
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
/* Win32 key text and event conversion                        */
/* ---------------------------------------------------------- */

/* A KEY_EVENT_RECORD-like structure for C99 (avoiding windows.h dependency) */
typedef struct Win32KeyEventRecord {
    int     bKeyDown;
    ushort  wRepeatCount;
    ushort  wVirtualKeyCode;
    ushort  wVirtualScanCode;
    uint32_t dwControlKeyState;
    uint32_t unicodeChar;
} Win32KeyEventRecord;

static Boolean getWin32KeyText(const Win32KeyEventRecord *keyEvent, TEvent *ev)
{
    uint32_t ch = keyEvent->unicodeChar;
    ev->keyDown.textLength = 0;

    if (' ' <= ch && ch != 0x7F)
    {
        if (ch < 0xD800 || (0xDFFF < ch && ch < 0x10FFFF))
            ev->keyDown.textLength = (uchar)tv_utf8_encode(ch, ev->keyDown.text);
    }
    return True;
}

static Boolean getWin32Key(const Win32KeyEventRecord *keyEvent, TEvent *ev, InputState *state)
{
    (void)state;
    if (!getWin32KeyText(keyEvent, ev))
        return False;

    ev->what = evKeyDown;
    ev->keyDown.charScan.scanCode = (uchar)(keyEvent->wVirtualScanCode & 0xFF);
    ev->keyDown.charScan.charCode = (uchar)(keyEvent->unicodeChar & 0xFF);
    ev->keyDown.controlKeyState = (ushort)(keyEvent->dwControlKeyState & (
        kbShift | kbCtrlShift | kbAltShift |
        kbScrollState | kbNumState | kbCapsState | kbEnhanced
    ));

    if (ev->keyDown.textLength != 0)
    {
        ev->keyDown.charScan.charCode =
            cp437_from_utf8(ev->keyDown.text, ev->keyDown.textLength);
        if (keyEvent->wVirtualKeyCode == 0x12 /* VK_MENU */)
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
    else if (keyEvent->wVirtualScanCode < 89)
    {
        uchar index = (uchar)keyEvent->wVirtualScanCode;
        ushort keyCode = 0;
        if ((ev->keyDown.controlKeyState & kbAltShift) && AltCvt[index])
            keyCode = AltCvt[index];
        else if ((ev->keyDown.controlKeyState & kbCtrlShift) && CtrlCvt[index])
            keyCode = CtrlCvt[index];
        else if ((ev->keyDown.controlKeyState & kbShift) && ShiftCvt[index])
            keyCode = ShiftCvt[index];
        else if ( !(ev->keyDown.controlKeyState & (kbShift | kbCtrlShift | kbAltShift)) &&
                  NormalCvt[index] )
            keyCode = NormalCvt[index];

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
/* Win32 Input Mode parsing                                   */
/* ---------------------------------------------------------- */

static ParseResult parseWin32InputModeKey(const CSIData *csi, TEvent *ev, InputState *state)
{
    Win32KeyEventRecord kev;
    memset(&kev, 0, sizeof(kev));
    kev.wVirtualKeyCode  = (ushort)csidata_get_value(csi, 0, 0);
    kev.wVirtualScanCode = (ushort)csidata_get_value(csi, 1, 0);
    kev.unicodeChar      = csidata_get_value(csi, 2, 0);
    kev.bKeyDown         = (int)csidata_get_value(csi, 3, 0);
    kev.dwControlKeyState = csidata_get_value(csi, 4, 0);
    kev.wRepeatCount     = (ushort)csidata_get_value(csi, 5, 1);

    if (kev.bKeyDown && getWin32Key(&kev, ev, state))
    {
        termio_normalize_key(&ev->keyDown);
        return ParseResult_Accepted;
    }
    return ParseResult_Ignored;
}

/* Win32InputModeUnwrapper - unwraps ANSI sequences wrapped in
   win32-input-mode events */

typedef struct Win32InputModeUnwrapper {
    InputGetter base;
    InputGetter *in;
    InputState *state;
    ushort ungetSize;
    short ungetBuffer[GETCHBUF_MAX_SIZE];
} Win32InputModeUnwrapper;

static int w32unwrap_get(InputGetter *self)
{
    Win32InputModeUnwrapper *w = (Win32InputModeUnwrapper *)self;
    GetChBuf buf2;
    CSIData csi;
    TEvent ev;

    if (w->ungetSize > 0)
        return w->ungetBuffer[--w->ungetSize];

    getchbuf_init(&buf2, w->in);
    memset(&ev, 0, sizeof(ev));

    if ( getchbuf_get(&buf2, False) == '\x1B' &&
         getchbuf_get(&buf2, False) == '[' &&
         csidata_read_from(&csi, &buf2) && csi.terminator == '_' &&
         parseWin32InputModeKey(&csi, &ev, w->state) == ParseResult_Accepted &&
         ev.keyDown.charScan.scanCode == 0 &&
         ev.keyDown.textLength == 1 )
        return (uchar)ev.keyDown.text[0];

    getchbuf_reject(&buf2);
    return -1;
}

static void w32unwrap_unget(InputGetter *self, int key)
{
    Win32InputModeUnwrapper *w = (Win32InputModeUnwrapper *)self;
    if (w->ungetSize < GETCHBUF_MAX_SIZE)
        w->ungetBuffer[w->ungetSize++] = (short)key;
}

static ParseResult termio_parse_win32_input_mode_key_or_escape_seq(
    const CSIData *csi, InputGetter *in, TEvent *ev, InputState *state)
{
    ParseResult res = parseWin32InputModeKey(csi, ev, state);
    if (res == ParseResult_Accepted && ev->keyDown.keyCode == 0x001B)
    {
        Win32InputModeUnwrapper unwrapper;
        GetChBuf buf2;
        unwrapper.base.get = w32unwrap_get;
        unwrapper.base.unget = w32unwrap_unget;
        unwrapper.in = in;
        unwrapper.state = state;
        unwrapper.ungetSize = 0;
        getchbuf_init(&buf2, &unwrapper.base);
        res = termio_parse_escape_seq(&buf2, ev, state);
        if (res != ParseResult_Accepted)
            res = ParseResult_Ignored;
    }
    return res;
}
