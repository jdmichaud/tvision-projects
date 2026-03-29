/*
 * utf8.c - UTF-8 / UTF-16 / UTF-32 conversion utilities.
 */

#include <tvision/internal/utf8.h>
#include <string.h>

size_t tv_utf8_encode(uint32_t cp, char *output)
{
    if (cp <= 0x7F)
    {
        output[0] = (char)cp;
        return 1;
    }
    else if (cp <= 0x7FF)
    {
        output[0] = (char)(0xC0 | (cp >> 6));
        output[1] = (char)(0x80 | (cp & 0x3F));
        return 2;
    }
    else if (cp <= 0xFFFF)
    {
        output[0] = (char)(0xE0 | (cp >> 12));
        output[1] = (char)(0x80 | ((cp >> 6) & 0x3F));
        output[2] = (char)(0x80 | (cp & 0x3F));
        return 3;
    }
    else
    {
        output[0] = (char)(0xF0 | (cp >> 18));
        output[1] = (char)(0x80 | ((cp >> 12) & 0x3F));
        output[2] = (char)(0x80 | ((cp >> 6) & 0x3F));
        output[3] = (char)(0x80 | (cp & 0x3F));
        return 4;
    }
}

size_t tv_utf8_decode(const char *text, size_t length, uint32_t *cp)
{
    if (length == 0)
    {
        *cp = 0;
        return 0;
    }

    uint8_t first = (uint8_t)text[0];

    if (first <= 0x7F)
    {
        *cp = first;
        return 1;
    }
    else if ((first & 0xE0) == 0xC0 && length >= 2)
    {
        *cp = ((uint32_t)(first & 0x1F) << 6)
            | ((uint32_t)((uint8_t)text[1] & 0x3F));
        return 2;
    }
    else if ((first & 0xF0) == 0xE0 && length >= 3)
    {
        *cp = ((uint32_t)(first & 0x0F) << 12)
            | ((uint32_t)((uint8_t)text[1] & 0x3F) << 6)
            | ((uint32_t)((uint8_t)text[2] & 0x3F));
        return 3;
    }
    else if ((first & 0xF8) == 0xF0 && length >= 4)
    {
        *cp = ((uint32_t)(first & 0x07) << 18)
            | ((uint32_t)((uint8_t)text[1] & 0x3F) << 12)
            | ((uint32_t)((uint8_t)text[2] & 0x3F) << 6)
            | ((uint32_t)((uint8_t)text[3] & 0x3F));
        return 4;
    }

    /* Invalid or incomplete sequence: consume 1 byte, return replacement char */
    *cp = 0xFFFD;
    return 1;
}

size_t tv_utf16_pair_to_utf8(const uint16_t u16[2], char *output)
{
    uint32_t cp;
    if (u16[1] == 0)
        cp = u16[0];
    else
        cp = ((uint32_t)(u16[0] - 0xD800) << 10) | (uint32_t)(u16[1] - 0xDC00) | 0x10000;
    return tv_utf8_encode(cp, output);
}

size_t tv_utf16_to_utf8(const uint16_t *input, size_t inputLen, char *output)
{
    size_t j = 0;
    size_t i;
    for (i = 0; i < inputLen; ++i)
    {
        uint16_t lead = input[i];
        uint16_t trail = 0;
        if (i + 1 < inputLen)
        {
            uint16_t next = input[i + 1];
            if (0xD800 <= lead && lead <= 0xDBFF &&
                0xDC00 <= next && next <= 0xDFFF)
            {
                /* Surrogate pair */
                trail = next;
                ++i;
            }
        }

        uint16_t u16[2];
        u16[0] = lead;
        u16[1] = trail;
        j += tv_utf16_pair_to_utf8(u16, &output[j]);
    }
    return j;
}
