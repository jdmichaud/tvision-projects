#ifndef TVISION_UTF8_H
#define TVISION_UTF8_H

#include <tvision/ttypes.h>

/* Convert a single UTF-16 pair (lead + trail, trail=0 for BMP) to UTF-8.
 * Returns number of bytes written. */
size_t tv_utf16_pair_to_utf8(const uint16_t u16[2], char *output);

/* Convert a UTF-16 string to UTF-8.
 * Returns total bytes written. */
size_t tv_utf16_to_utf8(const uint16_t *input, size_t inputLen, char *output);

/* Decode one UTF-8 character from 'text' (up to 'length' bytes).
 * Returns number of bytes consumed, and stores the codepoint in *cp. */
size_t tv_utf8_decode(const char *text, size_t length, uint32_t *cp);

/* Encode one Unicode codepoint to UTF-8.
 * Returns number of bytes written (1-4). */
size_t tv_utf8_encode(uint32_t cp, char *output);

#endif /* TVISION_UTF8_H */
