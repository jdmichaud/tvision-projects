#ifndef TVISION_STRINGS_H
#define TVISION_STRINGS_H

#include <tvision/ttypes.h>

/* string_as_int: pack up to sizeof(uint32_t) bytes of a string into an integer */
static inline uint32_t tv_string_as_u32(TStringView s)
{
    uint32_t res = 0;
    size_t i;
    size_t n = s.len < sizeof(res) ? s.len : sizeof(res);
    for (i = 0; i < n; ++i)
        res |= (uint32_t)(uint8_t)s.str[i] << (8 * i);
    return res;
}

/* fast_utoa: write an unsigned 32-bit integer to a buffer, return pointer past end */
char *tv_fast_utoa(uint32_t value, char *buffer);

/* btoa lookup table element */
typedef struct {
    char chars[3];
    uint8_t digits;
} tv_btoa_lut_elem_t;

extern const tv_btoa_lut_elem_t tv_btoa_lut[256];

/* fast_btoa: write a uint8_t to a buffer using lookup table, return pointer past end */
static inline char *tv_fast_btoa(uint8_t value, char *buffer)
{
    const tv_btoa_lut_elem_t *e = &tv_btoa_lut[value];
    /* The LUT stores 3 chars in order: hundreds, tens, ones.
     * Skip leading zeros by starting at offset (3 - digits). */
    int start = 3 - e->digits;
    memcpy(buffer, e->chars + start, e->digits);
    return buffer + e->digits;
}

/* strnzcpy: copy at most n-1 chars from src to dest, always NUL-terminate */
static inline void tv_strnzcpy(char *dest, const char *src, size_t n)
{
    if (n > 0)
    {
        size_t i;
        for (i = 0; i < n - 1 && src[i]; ++i)
            dest[i] = src[i];
        dest[i] = '\0';
    }
}

#endif /* TVISION_STRINGS_H */
