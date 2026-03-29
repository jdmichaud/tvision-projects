#ifndef TVISION_SCRNCELL_H
#define TVISION_SCRNCELL_H

#include <tvision/ttypes.h>
#include <tvision/colors.h>

/*
 * TCellChar - text content of a screen cell.
 * Layout: 15 bytes of text + 1 byte with textLength:4 and flags:4
 * Must be 16 bytes, aligned to uint8_t.
 */
enum { TCellChar_fWide = 0x1, TCellChar_fTrail = 0x2 };

typedef struct TCellChar {
    char _text[15];
    uint8_t _packed; /* low 4 bits = textLength, high 4 bits = flags */
} TCellChar;

static inline uint8_t tcellchar_text_length(const TCellChar *c) {
    return c->_packed & 0x0F;
}

static inline uint8_t tcellchar_flags(const TCellChar *c) {
    return (c->_packed >> 4) & 0x0F;
}

static inline void tcellchar_set_text_length(TCellChar *c, uint8_t len) {
    c->_packed = (c->_packed & 0xF0) | (len & 0x0F);
}

static inline void tcellchar_set_flags(TCellChar *c, uint8_t flags) {
    c->_packed = (c->_packed & 0x0F) | ((flags & 0x0F) << 4);
}

static inline size_t tcellchar_size(const TCellChar *c) {
    uint8_t len = tcellchar_text_length(c);
    return len > 1 ? len : 1;
}

static inline TStringView tcellchar_get_text(const TCellChar *c) {
    return tv_svn(c->_text, tcellchar_size(c));
}

static inline Boolean tcellchar_is_wide(const TCellChar *c) {
    return (tcellchar_flags(c) & TCellChar_fWide) ? True : False;
}

static inline Boolean tcellchar_is_wide_char_trail(const TCellChar *c) {
    return (tcellchar_flags(c) & TCellChar_fTrail) ? True : False;
}

static inline void tcellchar_move_char(TCellChar *c, char ch) {
    memset(c, 0, sizeof(*c));
    c->_text[0] = ch;
    tcellchar_set_text_length(c, 1);
}

static inline void tcellchar_move_wide_char_trail(TCellChar *c) {
    memset(c, 0, sizeof(*c));
    tcellchar_set_flags(c, TCellChar_fTrail);
}

static inline void tcellchar_move_multibyte_sv(TCellChar *c, TStringView mbc, Boolean wide) {
    memset(c, 0, sizeof(*c));
    if (mbc.len > 0 && mbc.len <= (size_t)maxCharSize) {
        if (wide) tcellchar_set_flags(c, TCellChar_fWide);
        switch (mbc.len) {
            case 4: c->_text[3] = mbc.str[3]; /* fallthrough */
            case 3: c->_text[2] = mbc.str[2]; /* fallthrough */
            case 2: c->_text[1] = mbc.str[1]; /* fallthrough */
            case 1: c->_text[0] = mbc.str[0]; break;
        }
        tcellchar_set_text_length(c, (uint8_t)mbc.len);
    }
}

static inline void tcellchar_move_multibyte_u32(TCellChar *c, uint32_t mbc, Boolean wide) {
    memset(c, 0, sizeof(*c));
    memcpy(c->_text, &mbc, sizeof(mbc));
    if (wide) tcellchar_set_flags(c, TCellChar_fWide);
    /* Count bytes (little-endian) */
    uint8_t len = 1;
    if (mbc & 0xFF00) len = 2;
    if (mbc & 0xFF0000) len = 3;
    if (mbc & 0xFF000000) len = 4;
    tcellchar_set_text_length(c, len);
}

static inline void tcellchar_append_zero_width(TCellChar *c, TStringView mbc) {
    size_t sz = tcellchar_size(c);
    if (mbc.len <= sizeof(c->_text) - sz) {
        if (c->_text[0] == '\0')
            c->_text[0] = ' ';
        switch (mbc.len) {
            case 4: c->_text[sz + 3] = mbc.str[3]; /* fallthrough */
            case 3: c->_text[sz + 2] = mbc.str[2]; /* fallthrough */
            case 2: c->_text[sz + 1] = mbc.str[1]; /* fallthrough */
            case 1: c->_text[sz]     = mbc.str[0]; break;
        }
        tcellchar_set_text_length(c, (uint8_t)(sz + mbc.len));
    }
}

/*
 * TScreenCell - one cell of the screen buffer.
 * Must be 24 bytes, aligned to uint64_t.
 */
typedef struct TScreenCell {
    TColorAttr attr;  /* 8 bytes */
    TCellChar _ch;    /* 16 bytes */
} TScreenCell;

static inline const TColorAttr *screencell_get_attr(const TScreenCell *cell) {
    return &cell->attr;
}

static inline void screencell_set_attr(TScreenCell *cell, TColorAttr attr) {
    cell->attr = attr;
}

static inline void screencell_set_char(TScreenCell *cell, char ch) {
    tcellchar_move_char(&cell->_ch, ch);
}

static inline void screencell_set_cell(TScreenCell *cell, char ch, TColorAttr attr) {
    memset(cell, 0, sizeof(*cell));
    screencell_set_char(cell, ch);
    screencell_set_attr(cell, attr);
}

#endif /* TVISION_SCRNCELL_H */
