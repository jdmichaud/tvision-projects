/*
 * ttext.c - Multibyte string manipulation and codepage translation.
 *
 * Ported from the C++ Turbo Vision ttext.cpp and codepage.cpp.
 */

#include <tvision/ttext.h>
#include <tvision/internal/utf8.h>
#include <string.h>

/* -----------------------------------------------------------------------
 * Default platform char ops (identity width=1, no toLower)
 * ----------------------------------------------------------------------- */

static int default_char_width(uint32_t ch)
{
    (void)ch;
    return 1;
}

static uint32_t default_char_to_lower(uint32_t ch)
{
    return ch;
}

PlatformCharOps tv_platform_char_ops = {
    default_char_width,
    default_char_to_lower
};

/* -----------------------------------------------------------------------
 * CP437 to UTF-8 translation table
 * ----------------------------------------------------------------------- */

const char cp437toUtf8[256][4] =
{
    "\0", "\xE2\x98\xBA", "\xE2\x98\xBB", "\xE2\x99\xA5",
    "\xE2\x99\xA6", "\xE2\x99\xA3", "\xE2\x99\xA0", "\xE2\x80\xA2",
    "\xE2\x97\x98", "\xE2\x97\x8B", "\xE2\x97\x99", "\xE2\x99\x82",
    "\xE2\x99\x80", "\xE2\x99\xAA", "\xE2\x99\xAB", "\xE2\x98\xBC",
    /* 0x10 */
    "\xE2\x96\xBA", "\xE2\x97\x84", "\xE2\x86\x95", "\xE2\x80\xBC",
    "\xC2\xB6",     "\xC2\xA7",     "\xE2\x96\xAC", "\xE2\x86\xA8",
    "\xE2\x86\x91", "\xE2\x86\x93", "\xE2\x86\x92", "\xE2\x86\x90",
    "\xE2\x88\x9F", "\xE2\x86\x94", "\xE2\x96\xB2", "\xE2\x96\xBC",
    /* 0x20-0x7E: printable ASCII */
    " ", "!", "\"", "#", "$", "%", "&", "'", "(", ")", "*", "+", ",", "-", ".", "/",
    "0", "1", "2", "3", "4", "5", "6", "7", "8", "9", ":", ";", "<", "=", ">", "?",
    "@", "A", "B", "C", "D", "E", "F", "G", "H", "I", "J", "K", "L", "M", "N", "O",
    "P", "Q", "R", "S", "T", "U", "V", "W", "X", "Y", "Z", "[", "\\", "]", "^", "_",
    "`", "a", "b", "c", "d", "e", "f", "g", "h", "i", "j", "k", "l", "m", "n", "o",
    "p", "q", "r", "s", "t", "u", "v", "w", "x", "y", "z", "{", "|", "}", "~",
    /* 0x7F */
    "\xE2\x8C\x82",
    /* 0x80 */
    "\xC3\x87", "\xC3\xBC", "\xC3\xA9", "\xC3\xA2",
    "\xC3\xA4", "\xC3\xA0", "\xC3\xA5", "\xC3\xA7",
    "\xC3\xAA", "\xC3\xAB", "\xC3\xA8", "\xC3\xAF",
    "\xC3\xAE", "\xC3\xAC", "\xC3\x84", "\xC3\x85",
    /* 0x90 */
    "\xC3\x89", "\xC3\xA6", "\xC3\x86", "\xC3\xB4",
    "\xC3\xB6", "\xC3\xB2", "\xC3\xBB", "\xC3\xB9",
    "\xC3\xBF", "\xC3\x96", "\xC3\x9C", "\xC2\xA2",
    "\xC2\xA3", "\xC2\xA5", "\xE2\x82\xA7", "\xC6\x92",
    /* 0xA0 */
    "\xC3\xA1", "\xC3\xAD", "\xC3\xB3", "\xC3\xBA",
    "\xC3\xB1", "\xC3\x91", "\xC2\xAA", "\xC2\xBA",
    "\xC2\xBF", "\xE2\x8C\x90", "\xC2\xAC", "\xC2\xBD",
    "\xC2\xBC", "\xC2\xA1", "\xC2\xAB", "\xC2\xBB",
    /* 0xB0 */
    "\xE2\x96\x91", "\xE2\x96\x92", "\xE2\x96\x93", "\xE2\x94\x82",
    "\xE2\x94\xA4", "\xE2\x95\xA1", "\xE2\x95\xA2", "\xE2\x95\x96",
    "\xE2\x95\x95", "\xE2\x95\xA3", "\xE2\x95\x91", "\xE2\x95\x97",
    "\xE2\x95\x9D", "\xE2\x95\x9C", "\xE2\x95\x9B", "\xE2\x94\x90",
    /* 0xC0 */
    "\xE2\x94\x94", "\xE2\x94\xB4", "\xE2\x94\xAC", "\xE2\x94\x9C",
    "\xE2\x94\x80", "\xE2\x94\xBC", "\xE2\x95\x9E", "\xE2\x95\x9F",
    "\xE2\x95\x9A", "\xE2\x95\x94", "\xE2\x95\xA9", "\xE2\x95\xA6",
    "\xE2\x95\xA0", "\xE2\x95\x90", "\xE2\x95\xAC", "\xE2\x95\xA7",
    /* 0xD0 */
    "\xE2\x95\xA8", "\xE2\x95\xA4", "\xE2\x95\xA5", "\xE2\x95\x99",
    "\xE2\x95\x98", "\xE2\x95\x92", "\xE2\x95\x93", "\xE2\x95\xAB",
    "\xE2\x95\xAA", "\xE2\x94\x98", "\xE2\x94\x8C", "\xE2\x96\x88",
    "\xE2\x96\x84", "\xE2\x96\x8C", "\xE2\x96\x90", "\xE2\x96\x80",
    /* 0xE0 */
    "\xCE\xB1", "\xC3\x9F", "\xCE\x93", "\xCF\x80",
    "\xCE\xA3", "\xCF\x83", "\xC2\xB5", "\xCF\x84",
    "\xCE\xA6", "\xCE\x98", "\xCE\xA9", "\xCE\xB4",
    "\xE2\x88\x9E", "\xCF\x86", "\xCE\xB5", "\xE2\x88\xA9",
    /* 0xF0 */
    "\xE2\x89\xA1", "\xC2\xB1", "\xE2\x89\xA5", "\xE2\x89\xA4",
    "\xE2\x8C\xA0", "\xE2\x8C\xA1", "\xC3\xB7", "\xE2\x89\x88",
    "\xC2\xB0", "\xE2\x88\x99", "\xC2\xB7", "\xE2\x88\x9A",
    "\xE2\x81\xBF", "\xC2\xB2", "\xE2\x96\xA0", " "
};

/* -----------------------------------------------------------------------
 * Reverse lookup table (UTF-8 packed as uint32_t -> codepage byte)
 * ----------------------------------------------------------------------- */

/* Simple hash map for UTF-8 to codepage reverse lookup */
#define CP_MAP_SIZE 512

typedef struct CpMapEntry {
    uint32_t key;
    char value;
    Boolean occupied;
} CpMapEntry;

static CpMapEntry cp_reverse_map[CP_MAP_SIZE];
static const char (*current_cp_to_utf8)[256][4] = &cp437toUtf8;
static char custom_translation[256][4];

/* Pack a UTF-8 string (up to 4 bytes) into a uint32_t for fast lookup */
static uint32_t string_as_uint32(const char *s, size_t len)
{
    uint32_t res = 0;
    size_t i;
    size_t n = len < 4 ? len : 4;
    for (i = 0; i < n; ++i)
        res |= (uint32_t)(uint8_t)s[i] << (8 * i);
    return res;
}

static uint32_t cp_map_hash(uint32_t key)
{
    /* Simple hash - multiply and shift */
    return (key * 2654435761u) % CP_MAP_SIZE;
}

static void cp_map_clear(void)
{
    memset(cp_reverse_map, 0, sizeof(cp_reverse_map));
}

static void cp_map_insert(uint32_t key, char value)
{
    uint32_t idx = cp_map_hash(key);
    uint32_t i;
    for (i = 0; i < CP_MAP_SIZE; ++i)
    {
        uint32_t pos = (idx + i) % CP_MAP_SIZE;
        if (!cp_reverse_map[pos].occupied || cp_reverse_map[pos].key == key)
        {
            cp_reverse_map[pos].key = key;
            cp_reverse_map[pos].value = value;
            cp_reverse_map[pos].occupied = True;
            return;
        }
    }
}

static Boolean cp_map_find(uint32_t key, char *value)
{
    uint32_t idx = cp_map_hash(key);
    uint32_t i;
    for (i = 0; i < CP_MAP_SIZE; ++i)
    {
        uint32_t pos = (idx + i) % CP_MAP_SIZE;
        if (!cp_reverse_map[pos].occupied)
            return False;
        if (cp_reverse_map[pos].key == key)
        {
            *value = cp_reverse_map[pos].value;
            return True;
        }
    }
    return False;
}

/* Count UTF-8 bytes for a leading byte */
static size_t utf8_bytes_left(uint8_t first_byte)
{
    if ((first_byte & 0xE0) == 0xC0) return 1;
    if ((first_byte & 0xF0) == 0xE0) return 2;
    if ((first_byte & 0xF8) == 0xF0) return 3;
    return 0;
}

static void init_utf8_to_cp(const char toUtf8[256][4])
{
    size_t i;
    cp_map_clear();
    for (i = 0; i < 256; ++i)
    {
        const char *ch = toUtf8[i];
        size_t length = 1 + utf8_bytes_left((uint8_t)ch[0]);
        uint32_t key = string_as_uint32(ch, length);
        cp_map_insert(key, (char)i);
    }
}

static Boolean cp_map_initialized = False;

static void ensure_cp_map(void)
{
    if (!cp_map_initialized)
    {
        init_utf8_to_cp(cp437toUtf8);
        cp_map_initialized = True;
    }
}

/* -----------------------------------------------------------------------
 * Code page translation API
 * ----------------------------------------------------------------------- */

/* CpTranslator::toUtf8 equivalent */
static const char *cp_to_utf8_entry(unsigned char c)
{
    return (*current_cp_to_utf8)[c];
}

/* Pack a codepage char's UTF-8 representation into uint32_t */
static uint32_t cp_to_packed_utf8(unsigned char c)
{
    uint32_t asInt;
    memcpy(&asInt, (*current_cp_to_utf8)[c], sizeof(asInt));
    return asInt;
}

/* CpTranslator::fromUtf8 equivalent */
static char cp_from_utf8(TStringView s)
{
    char value;
    uint32_t key;
    ensure_cp_map();
    key = string_as_uint32(s.str, s.len);
    if (cp_map_find(key, &value))
        return value;
    return '\0';
}

void ttext_set_codepage_translation(const char (*table)[256][4])
{
    ensure_cp_map();
    if (table)
    {
        memcpy(custom_translation, table, sizeof(custom_translation));
        current_cp_to_utf8 = (const char (*)[256][4])&custom_translation;
        init_utf8_to_cp(custom_translation);
    }
    else
    {
        current_cp_to_utf8 = &cp437toUtf8;
        init_utf8_to_cp(cp437toUtf8);
    }
}

char ttext_to_codepage(TStringView text)
{
    size_t length;
    ensure_cp_map();
    length = ttext_next(text);
    /* ASCII characters must not be converted, let them through. */
    if (length == 1 && (uchar)text.str[0] <= 0x7F)
        return text.str[0];
    return cp_from_utf8(tv_svn(text.str, length));
}

TStringView ttext_from_codepage(char ch)
{
    const char *s = cp_to_utf8_entry((unsigned char)ch);
    size_t length = 1 + (s[1] != 0) + (s[2] != 0) + (s[3] != 0);
    return tv_svn(s, length);
}

/* -----------------------------------------------------------------------
 * UTF-8 DFA decoder (Bjoern Hoehrmann)
 * ----------------------------------------------------------------------- */

enum { UTF8_ACCEPT = 0, UTF8_REJECT = 12 };

static const uint8_t utf8d[] =
{
    /* The first part maps bytes to character classes */
     0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,  0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,
     0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,  0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,
     0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,  0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,
     0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,  0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,
     1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,  9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,9,
     7,7,7,7,7,7,7,7,7,7,7,7,7,7,7,7,  7,7,7,7,7,7,7,7,7,7,7,7,7,7,7,7,
     8,8,2,2,2,2,2,2,2,2,2,2,2,2,2,2,  2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,
    10,3,3,3,3,3,3,3,3,3,3,3,3,4,3,3, 11,6,6,6,5,8,8,8,8,8,8,8,8,8,8,8,

    /* The second part is a transition table */
     0,12,24,36,60,96,84,12,12,12,48,72, 12,12,12,12,12,12,12,12,12,12,12,12,
    12, 0,12,12,12,12,12, 0,12, 0,12,12, 12,24,12,12,12,12,12,24,12,24,12,12,
    12,12,12,12,12,12,12,24,12,12,12,12, 12,24,12,12,12,12,12,12,12,24,12,12,
    12,12,12,12,12,12,12,36,12,36,12,12, 12,36,12,12,12,12,12,36,12,36,12,12,
    12,36,12,12,12,12,12,12,12,12,12,12,
};

static uint32_t decode_utf8_full(uint32_t *state, uint32_t *codep, uint8_t byte)
{
    uint32_t type = utf8d[byte];
    *codep = (*state != UTF8_ACCEPT) ?
        (byte & 0x3Fu) | (*codep << 6) :
        (0xFFu >> type) & (byte);
    *state = utf8d[256 + *state + type];
    return *state;
}

static uint32_t decode_utf8_state(uint32_t *state, uint8_t byte)
{
    uint32_t type = utf8d[byte];
    *state = utf8d[256 + *state + type];
    return *state;
}

/* mbtowc: returns byte count of first UTF-8 character, or -1 on error */
static int ttext_mbtowc(uint32_t *wc, const char *text, size_t len)
{
    uint32_t state = 0;
    uint32_t codep = 0;
    size_t i;
    for (i = 0; i < len; ++i)
    {
        switch (decode_utf8_full(&state, &codep, (uint8_t)text[i]))
        {
            case UTF8_ACCEPT:
                *wc = codep;
                return (int)(i + 1);
            case UTF8_REJECT:
                return -1;
            default:
                break;
        }
    }
    return -1;
}

/* mblen: returns byte count of first UTF-8 character, or -1 on error */
static int ttext_mblen(const char *text, size_t len)
{
    uint32_t state = 0;
    size_t i;
    for (i = 0; i < len; ++i)
    {
        switch (decode_utf8_state(&state, (uint8_t)text[i]))
        {
            case UTF8_ACCEPT:
                return (int)(i + 1);
            case UTF8_REJECT:
                return -1;
            default:
                break;
        }
    }
    return -1;
}

/* mbstat: returns {length, width} of first character */
typedef struct { int length; int width; } mbstat_r;

static mbstat_r ttext_mbstat(const char *text, size_t len)
{
    uint32_t wc;
    mbstat_r result;
    int length = ttext_mbtowc(&wc, text, len);
    int width = 1;
    if (length > 1)
        width = tv_platform_char_ops.charWidth(wc);
    result.length = length;
    result.width = width;
    return result;
}

/* -----------------------------------------------------------------------
 * TText width/measurement functions
 * ----------------------------------------------------------------------- */

size_t ttext_next(TStringView text)
{
    if (text.len > 0)
    {
        int len = ttext_mblen(text.str, text.len);
        return len > 1 ? (size_t)len : 1;
    }
    return 0;
}

/* Internal: returns {length, width} of next character */
typedef struct { size_t length; size_t width; } Lw;

static Lw next_impl_utf8(TStringView text)
{
    Lw result = {0, 0};
    if (text.len > 0)
    {
        mbstat_r mb = ttext_mbstat(text.str, text.len);
        if (mb.length <= 1)
        {
            result.length = 1;
            result.width = 1;
        }
        else
        {
            result.length = (size_t)mb.length;
            if (mb.width != 0)
                result.width = (size_t)(mb.width > 1 ? mb.width : 1);
            else
                result.width = 0;
        }
    }
    return result;
}

static Lw next_impl_utf32(const uint32_t *text, size_t count)
{
    Lw result = {0, 0};
    if (count > 0)
    {
        int width = tv_platform_char_ops.charWidth(text[0]);
        result.length = 1;
        if (width != 0)
            result.width = (size_t)(width > 1 ? width : 1);
        else
            result.width = 0;
    }
    return result;
}

Boolean ttext_next_index(TStringView text, size_t *index)
{
    size_t len = ttext_next(tv_svn(text.str + *index, text.len - *index));
    *index += len;
    return len != 0;
}

Boolean ttext_next_index_width(TStringView text, size_t *index, size_t *width)
{
    Lw result = next_impl_utf8(tv_svn(text.str + *index, text.len - *index));
    *index += result.length;
    *width += result.width;
    return result.length != 0;
}

size_t ttext_width(TStringView text)
{
    size_t i = 0, w = 0;
    while (ttext_next_index_width(text, &i, &w))
        ;
    return w;
}

TTextMetrics ttext_measure(TStringView text)
{
    TTextMetrics metrics;
    size_t i = 0;
    memset(&metrics, 0, sizeof(metrics));
    while (1)
    {
        size_t w = 0;
        if (!ttext_next_index_width(text, &i, &w))
            break;
        metrics.width += (uint)w;
        metrics.characterCount += 1;
        metrics.graphemeCount += (w > 0) ? 1 : 0;
    }
    return metrics;
}

size_t ttext_prev(TStringView text, size_t index)
{
    if (index > 0)
    {
        size_t lead = index < 4 ? index : 4;
        size_t i;
        for (i = 1; i <= lead; ++i)
        {
            int len = ttext_mblen(text.str + index - i, i);
            if (len > 0)
                return (size_t)len == i ? i : 1;
        }
        return 1;
    }
    return 0;
}

Boolean ttext_equals_ignore_case(TStringView a, TStringView b)
{
    size_t ai = 0, bi = 0;
    while (ai < a.len && bi < b.len)
    {
        uint32_t wcA = 0;
        int lenA;
        uint32_t wcB = 0;
        int lenB;

        lenA = ttext_mbtowc(&wcA, a.str + ai, a.len - ai);
        if (lenA == -1)
        {
            /* Conversion failed, treat as extended ASCII */
            const char *cp_utf8 = cp_to_utf8_entry((unsigned char)a.str[ai]);
            ttext_mbtowc(&wcA, cp_utf8, 4);
            lenA = 1;
        }

        lenB = ttext_mbtowc(&wcB, b.str + bi, b.len - bi);
        if (lenB == -1)
        {
            const char *cp_utf8 = cp_to_utf8_entry((unsigned char)b.str[bi]);
            ttext_mbtowc(&wcB, cp_utf8, 4);
            lenB = 1;
        }

        if (tv_platform_char_ops.charToLower(wcA) !=
            tv_platform_char_ops.charToLower(wcB))
            break;

        ai += (size_t)lenA;
        bi += (size_t)lenB;
    }

    return (ai >= a.len && bi >= b.len) ? True : False;
}

/* -----------------------------------------------------------------------
 * Scroll
 * ----------------------------------------------------------------------- */

static Lw scroll_impl_utf8(TStringView text, int count, Boolean includeIncomplete)
{
    Lw result = {0, 0};
    if (count > 0)
    {
        size_t i = 0, w = 0;
        while (1)
        {
            size_t i2 = i, w2 = w;
            if (!ttext_next_index_width(text, &i, &w) || w == (size_t)count)
                break;
            if (w > (size_t)count)
            {
                if (!includeIncomplete)
                {
                    i = i2;
                    w = w2;
                }
                break;
            }
        }
        result.length = i;
        result.width = w;
    }
    return result;
}

/* UTF-32 variant of next_index_width */
static Boolean next_index_width_utf32(const uint32_t *text, size_t count,
                                      size_t *index, size_t *width)
{
    Lw result = next_impl_utf32(text + *index, count - *index);
    *index += result.length;
    *width += result.width;
    return result.length != 0;
}

static Lw scroll_impl_utf32(const uint32_t *text, size_t count_,
                             int count, Boolean includeIncomplete)
{
    Lw result = {0, 0};
    if (count > 0)
    {
        size_t i = 0, w = 0;
        while (1)
        {
            size_t i2 = i, w2 = w;
            if (!next_index_width_utf32(text, count_, &i, &w) || w == (size_t)count)
                break;
            if (w > (size_t)count)
            {
                if (!includeIncomplete)
                {
                    i = i2;
                    w = w2;
                }
                break;
            }
        }
        result.length = i;
        result.width = w;
    }
    return result;
}

size_t ttext_scroll(TStringView text, int count, Boolean includeIncomplete)
{
    size_t length = 0, width = 0;
    ttext_scroll_ex(text, count, includeIncomplete, &length, &width);
    return length;
}

void ttext_scroll_ex(TStringView text, int count, Boolean includeIncomplete,
                     size_t *length, size_t *width)
{
    Lw result = scroll_impl_utf8(text, count, includeIncomplete);
    *length = result.length;
    *width = result.width;
}

/* -----------------------------------------------------------------------
 * Zero-width joiner check
 * ----------------------------------------------------------------------- */

static Boolean is_zero_width_joiner(const char *mbc, size_t len)
{
    /* U+200D ZERO WIDTH JOINER: 0xE2 0x80 0x8D */
    return (len == 3 &&
            (uint8_t)mbc[0] == 0xE2 &&
            (uint8_t)mbc[1] == 0x80 &&
            (uint8_t)mbc[2] == 0x8D) ? True : False;
}

/* -----------------------------------------------------------------------
 * drawOne implementation
 * ----------------------------------------------------------------------- */

static Lw draw_one_impl_utf8(TScreenCell *cells, size_t cellCount,
                              size_t i, const char *text, size_t textLen, size_t j)
{
    Lw result = {0, 0};
    if (j < textLen)
    {
        mbstat_r mb = ttext_mbstat(text + j, textLen - j);
        if (mb.length <= 1)
        {
            if (i < cellCount)
            {
                /* Convert control characters via codepage */
                if (text[j] < ' ' || (uint8_t)text[j] >= 0x7F)
                    tcellchar_move_multibyte_u32(&cells[i]._ch,
                        cp_to_packed_utf8((unsigned char)text[j]), False);
                else
                    tcellchar_move_char(&cells[i]._ch, text[j]);
                result.length = 1;
                result.width = 1;
            }
        }
        else
        {
            if (mb.width < 0)
            {
                if (i < cellCount)
                {
                    /* Replacement character: U+FFFD -> 0xEF 0xBF 0xBD */
                    tcellchar_move_multibyte_sv(&cells[i]._ch,
                        tv_svn("\xEF\xBF\xBD", 3), False);
                    result.length = (size_t)mb.length;
                    result.width = 1;
                }
            }
            else if (mb.width == 0)
            {
                TStringView zwc = tv_svn(text + j, (size_t)mb.length);
                /* Append to the previous cell, if present */
                if (i > 0 && !is_zero_width_joiner(zwc.str, zwc.len))
                {
                    size_t k = i;
                    while (k > 0 && tcellchar_is_wide_char_trail(&cells[k - 1]._ch))
                        --k;
                    if (k > 0)
                        k--;
                    tcellchar_append_zero_width(&cells[k]._ch, zwc);
                }
                result.length = (size_t)mb.length;
                result.width = 0;
            }
            else
            {
                if (i < cellCount)
                {
                    Boolean wide = mb.width > 1 ? True : False;
                    Boolean drawTrail;
                    tcellchar_move_multibyte_sv(&cells[i]._ch,
                        tv_svn(text + j, (size_t)mb.length), wide);
                    drawTrail = (wide && i + 1 < cellCount) ? True : False;
                    if (drawTrail)
                        tcellchar_move_wide_char_trail(&cells[i + 1]._ch);
                    result.length = (size_t)mb.length;
                    result.width = 1 + (drawTrail ? 1 : 0);
                }
            }
        }
    }
    return result;
}

static Lw draw_one_impl_utf32(TScreenCell *cells, size_t cellCount,
                               size_t i, const uint32_t *text, size_t textLen, size_t j)
{
    Lw result = {0, 0};
    if (j < textLen)
    {
        char utf8[4];
        size_t length;
        int width;
        TStringView textU8;

        memset(utf8, 0, sizeof(utf8));
        length = tv_utf8_encode(text[j], utf8);
        textU8 = tv_svn(utf8, length);
        width = tv_platform_char_ops.charWidth(text[j]);

        if (width < 0)
        {
            if (i < cellCount)
            {
                tcellchar_move_multibyte_sv(&cells[i]._ch,
                    tv_svn("\xEF\xBF\xBD", 3), False);
                result.length = 1;
                result.width = 1;
            }
        }
        else if (text[j] != 0 && width == 0)
        {
            /* Append to the previous cell, if present */
            if (i > 0 && !is_zero_width_joiner(textU8.str, textU8.len))
            {
                size_t k = i;
                while (k > 0 && tcellchar_is_wide_char_trail(&cells[k - 1]._ch))
                    --k;
                if (k > 0)
                    k--;
                tcellchar_append_zero_width(&cells[k]._ch, textU8);
            }
            result.length = 1;
            result.width = 0;
        }
        else
        {
            if (i < cellCount)
            {
                Boolean wide = width > 1 ? True : False;
                Boolean drawTrail;
                tcellchar_move_multibyte_sv(&cells[i]._ch, textU8, wide);
                drawTrail = (wide && i + 1 < cellCount) ? True : False;
                if (drawTrail)
                    tcellchar_move_wide_char_trail(&cells[i + 1]._ch);
                result.length = 1;
                result.width = 1 + (drawTrail ? 1 : 0);
            }
        }
    }
    return result;
}

/* -----------------------------------------------------------------------
 * Draw functions
 * ----------------------------------------------------------------------- */

void ttext_draw_char(TScreenCell *cells, size_t cellCount, char c)
{
    size_t i;
    for (i = 0; i < cellCount; ++i)
        screencell_set_char(&cells[i], c);
}

void ttext_draw_char_attr(TScreenCell *cells, size_t cellCount, char c, TColorAttr attr)
{
    TScreenCell aCell;
    memset(&aCell, 0, sizeof(aCell));
    screencell_set_cell(&aCell, c, attr);
    {
        size_t i;
        for (i = 0; i < cellCount; ++i)
            cells[i] = aCell;
    }
}

/* Internal draw_one that optionally sets attr */
static Boolean draw_one_utf8_internal(TScreenCell *cells, size_t cellCount,
                                      size_t *i, const char *text, size_t textLen,
                                      size_t *j, Boolean setAttr, TColorAttr attr)
{
    Lw result = draw_one_impl_utf8(cells, cellCount, *i, text, textLen, *j);
    if (result.width && setAttr)
    {
        screencell_set_attr(&cells[*i], attr);
        if (result.width > 1)
            screencell_set_attr(&cells[*i + 1], attr);
    }
    *i += result.width;
    *j += result.length;
    return result.length != 0;
}

static Boolean draw_one_utf32_internal(TScreenCell *cells, size_t cellCount,
                                       size_t *i, const uint32_t *text, size_t textLen,
                                       size_t *j, Boolean setAttr, TColorAttr attr)
{
    Lw result = draw_one_impl_utf32(cells, cellCount, *i, text, textLen, *j);
    if (result.width && setAttr)
    {
        screencell_set_attr(&cells[*i], attr);
        if (result.width > 1)
            screencell_set_attr(&cells[*i + 1], attr);
    }
    *i += result.width;
    *j += result.length;
    return result.length != 0;
}

Boolean ttext_draw_one(TScreenCell *cells, size_t cellCount,
                       size_t *i, TStringView text, size_t *j)
{
    TColorAttr dummy;
    memset(&dummy, 0, sizeof(dummy));
    return draw_one_utf8_internal(cells, cellCount, i, text.str, text.len, j,
                                  False, dummy);
}

Boolean ttext_draw_one_attr(TScreenCell *cells, size_t cellCount,
                            size_t *i, TStringView text, size_t *j,
                            TColorAttr attr)
{
    return draw_one_utf8_internal(cells, cellCount, i, text.str, text.len, j,
                                  True, attr);
}

size_t ttext_draw_str(TScreenCell *cells, size_t cellCount,
                      size_t indent, TStringView text, int textIndent)
{
    size_t i = indent, j = 0;
    TColorAttr dummy;
    memset(&dummy, 0, sizeof(dummy));

    if (textIndent > 0)
    {
        size_t leadWidth = 0;
        ttext_scroll_ex(text, textIndent, True, &j, &leadWidth);
        if (leadWidth > (size_t)textIndent && i < cellCount)
        {
            screencell_set_char(&cells[i], ' ');
            i++;
        }
    }
    while (draw_one_utf8_internal(cells, cellCount, &i, text.str, text.len,
                                   &j, False, dummy))
        ;
    return i - indent;
}

size_t ttext_draw_str_attr(TScreenCell *cells, size_t cellCount,
                           size_t indent, TStringView text, int textIndent,
                           TColorAttr attr)
{
    size_t i = indent, j = 0;

    if (textIndent > 0)
    {
        size_t leadWidth = 0;
        ttext_scroll_ex(text, textIndent, True, &j, &leadWidth);
        if (leadWidth > (size_t)textIndent && i < cellCount)
        {
            screencell_set_char(&cells[i], ' ');
            screencell_set_attr(&cells[i], attr);
            i++;
        }
    }
    while (draw_one_utf8_internal(cells, cellCount, &i, text.str, text.len,
                                   &j, True, attr))
        ;
    return i - indent;
}

size_t ttext_draw_str_utf32(TScreenCell *cells, size_t cellCount,
                            size_t indent, const uint32_t *text, size_t count,
                            int textIndent)
{
    size_t i = indent, j = 0;
    TColorAttr dummy;
    memset(&dummy, 0, sizeof(dummy));

    if (textIndent > 0)
    {
        Lw scroll = scroll_impl_utf32(text, count, textIndent, True);
        j = scroll.length;
        if (scroll.width > (size_t)textIndent && i < cellCount)
        {
            screencell_set_char(&cells[i], ' ');
            i++;
        }
    }
    while (draw_one_utf32_internal(cells, cellCount, &i, text, count,
                                    &j, False, dummy))
        ;
    return i - indent;
}

size_t ttext_draw_str_utf32_attr(TScreenCell *cells, size_t cellCount,
                                 size_t indent, const uint32_t *text, size_t count,
                                 int textIndent, TColorAttr attr)
{
    size_t i = indent, j = 0;

    if (textIndent > 0)
    {
        Lw scroll = scroll_impl_utf32(text, count, textIndent, True);
        j = scroll.length;
        if (scroll.width > (size_t)textIndent && i < cellCount)
        {
            screencell_set_char(&cells[i], ' ');
            screencell_set_attr(&cells[i], attr);
            i++;
        }
    }
    while (draw_one_utf32_internal(cells, cellCount, &i, text, count,
                                    &j, True, attr))
        ;
    return i - indent;
}
