/*
 * test_charops.c - Test-only implementation of PlatformCharOps that does
 * not depend on the system locale.
 */

#include "test_charops.h"
#include <tvision/ttext.h>

static int mock_char_width(uint32_t ch)
{
    switch (ch)
    {
        case COMBINING_ZIGZAG_UTF32:
        case DEVANAGARI_VIRAMA_UTF32:
        case ZERO_WIDTH_JOINER_UTF32:
        case 0: /* U+0000 */
            return 0;
        case SMILING_FACE_WITH_SMILING_EYES_UTF32:
            return 2;
        default:
            if (ch <= 0x1Fu || (0x7Fu <= ch && ch <= 0x9Fu))
                return -1;
            return 1;
    }
}

static uint32_t mock_char_to_lower(uint32_t ch)
{
    switch (ch)
    {
        case 'F':    return 'f';
        case 0x0424: return 0x0444; /* Cyrillic capital EF -> small ef */
        case 0x042B: return 0x044B; /* Cyrillic capital YERU -> small yeru */
        default:     return ch;
    }
}

void test_charops_init(void)
{
    tv_platform_char_ops.charWidth = mock_char_width;
    tv_platform_char_ops.charToLower = mock_char_to_lower;
}
