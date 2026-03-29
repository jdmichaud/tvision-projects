#ifndef TVISION_TTEXT_H
#define TVISION_TTEXT_H

#include <tvision/ttypes.h>
#include <tvision/scrncell.h>

/* Platform character operations - function pointers for locale-independent testing */
typedef struct {
    int (*charWidth)(uint32_t ch);
    uint32_t (*charToLower)(uint32_t ch);
} PlatformCharOps;

extern PlatformCharOps tv_platform_char_ops;

/* TTextMetrics */
typedef struct TTextMetrics {
    uint width;
    uint characterCount;
    uint graphemeCount;
} TTextMetrics;

/* TText functions - width/measurement */
size_t ttext_width(TStringView text);
TTextMetrics ttext_measure(TStringView text);
size_t ttext_next(TStringView text);
Boolean ttext_next_index(TStringView text, size_t *index);
Boolean ttext_next_index_width(TStringView text, size_t *index, size_t *width);
size_t ttext_prev(TStringView text, size_t index);

/* Case-insensitive comparison */
Boolean ttext_equals_ignore_case(TStringView a, TStringView b);

/* Code page translation */
char ttext_to_codepage(TStringView text);
TStringView ttext_from_codepage(char ch);
void ttext_set_codepage_translation(const char (*table)[256][4]);

/* Scroll - returns length in bytes of leading substring that is 'count' columns wide */
size_t ttext_scroll(TStringView text, int count, Boolean includeIncomplete);
void ttext_scroll_ex(TStringView text, int count, Boolean includeIncomplete,
                     size_t *length, size_t *width);

/* Draw functions - UTF-8 */
void ttext_draw_char(TScreenCell *cells, size_t cellCount, char c);
void ttext_draw_char_attr(TScreenCell *cells, size_t cellCount, char c, TColorAttr attr);
size_t ttext_draw_str(TScreenCell *cells, size_t cellCount,
                      size_t indent, TStringView text, int textIndent);
size_t ttext_draw_str_attr(TScreenCell *cells, size_t cellCount,
                           size_t indent, TStringView text, int textIndent,
                           TColorAttr attr);

/* Draw functions - UTF-32 */
size_t ttext_draw_str_utf32(TScreenCell *cells, size_t cellCount,
                            size_t indent, const uint32_t *text, size_t count,
                            int textIndent);
size_t ttext_draw_str_utf32_attr(TScreenCell *cells, size_t cellCount,
                                 size_t indent, const uint32_t *text, size_t count,
                                 int textIndent, TColorAttr attr);

/* drawOne - reads a single character from text and writes into cells */
Boolean ttext_draw_one(TScreenCell *cells, size_t cellCount,
                       size_t *i, TStringView text, size_t *j);
Boolean ttext_draw_one_attr(TScreenCell *cells, size_t cellCount,
                            size_t *i, TStringView text, size_t *j,
                            TColorAttr attr);

/* Code page translation table */
extern const char cp437toUtf8[256][4];

#endif /* TVISION_TTEXT_H */
