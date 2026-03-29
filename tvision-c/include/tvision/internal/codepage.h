#ifndef TVISION_CODEPAGE_H
#define TVISION_CODEPAGE_H

#include <tvision/ttypes.h>

extern const char tv_cp437_to_utf8[256][4];

/* Get the current codepage-to-UTF-8 translation table */
const char (*tv_cp_get_table(void))[4];

/* Set a custom translation table (NULL to reset to CP437) */
void tv_cp_set_translation(const char (*translation)[256][4]);

/* Get the UTF-8 representation of a codepage character */
static inline const char *tv_cp_to_utf8(unsigned char c)
{
    return tv_cp_get_table()[c];
}

/* Get packed UTF-8 representation for a codepage character */
static inline uint32_t tv_cp_to_packed_utf8(unsigned char c)
{
    uint32_t result;
    memcpy(&result, tv_cp_get_table()[c], sizeof(result));
    return result;
}

/* Convert a UTF-8 character back to the active codepage (0 on failure) */
char tv_cp_from_utf8(TStringView s);

/* Convert a UTF-8 char to codepage, returning 0 for control chars */
static inline char tv_cp_printable_from_utf8(TStringView s)
{
    unsigned char c = (unsigned char)tv_cp_from_utf8(s);
    if (c < ' ')
        return '\0';
    return (char)c;
}

#endif /* TVISION_CODEPAGE_H */
