#ifndef TVISION_COLORS_H
#define TVISION_COLORS_H

#include <tvision/ttypes.h>

/*
 * TColorRGB - 24-bit RGB color
 * Stored as little-endian: b, g, r, unused
 */
typedef struct TColorRGB {
    uint32_t value; /* 0x00RRGGBB */
} TColorRGB;

static inline TColorRGB tv_rgb(uint32_t val) {
    TColorRGB c;
    c.value = val & 0xFFFFFF;
    return c;
}

static inline TColorRGB tv_rgb3(uint8_t r, uint8_t g, uint8_t b) {
    TColorRGB c;
    c.value = ((uint32_t)r << 16) | ((uint32_t)g << 8) | b;
    return c;
}

static inline uint8_t tv_rgb_r(TColorRGB c) { return (c.value >> 16) & 0xFF; }
static inline uint8_t tv_rgb_g(TColorRGB c) { return (c.value >> 8) & 0xFF; }
static inline uint8_t tv_rgb_b(TColorRGB c) { return c.value & 0xFF; }

/*
 * TColorBIOS - 4-bit BIOS color
 * Bit layout: 0bXXXXBRGB (bright, red, green, blue) - little endian bitfield
 */
typedef struct TColorBIOS {
    uint8_t value; /* low 4 bits used */
} TColorBIOS;

static inline TColorBIOS tv_bios(uint8_t val) {
    TColorBIOS c;
    c.value = val & 0x0F;
    return c;
}

/* Access bit fields of BIOS color (little-endian bitfield order: b, g, r, bright) */
static inline uint8_t tv_bios_b(TColorBIOS c)      { return c.value & 1; }
static inline uint8_t tv_bios_g(TColorBIOS c)      { return (c.value >> 1) & 1; }
static inline uint8_t tv_bios_r(TColorBIOS c)      { return (c.value >> 2) & 1; }
static inline uint8_t tv_bios_bright(TColorBIOS c)  { return (c.value >> 3) & 1; }

/*
 * TColorXTerm - 8-bit xterm-256 color index
 */
typedef struct TColorXTerm {
    uint8_t idx;
} TColorXTerm;

static inline TColorXTerm tv_xterm(uint8_t idx) {
    TColorXTerm c;
    c.idx = idx;
    return c;
}

/*
 * TColorDesired - desired color (opaque 32-bit)
 * Encoding matches the C++ version for struct size/alignment tests.
 */
typedef struct TColorDesired {
    uint32_t value;
} TColorDesired;

/*
 * TColorAttr - color attribute pair (opaque 64-bit)
 */
typedef struct TColorAttr {
    uint64_t value;
} TColorAttr;

static inline TColorAttr tv_colorattr(uchar idx) {
    TColorAttr a;
    a.value = idx;
    return a;
}

/*
 * TAttrPair - pair of TColorAttr (128-bit)
 */
typedef struct TAttrPair {
    TColorAttr lo;
    TColorAttr hi;
} TAttrPair;

/*
 * TermColor - internal terminal color representation
 */
typedef struct TermColor {
    uint8_t bgr[3];
    uint8_t type;
} TermColor;

enum {
    TermColor_NoColor = 0,
    TermColor_Indexed = 1,
    TermColor_RGB     = 2
};

static inline TermColor tv_termcolor_nocolor(void) {
    TermColor tc;
    memset(&tc, 0, sizeof(tc));
    tc.type = TermColor_NoColor;
    return tc;
}

static inline TermColor tv_termcolor_indexed(uint8_t idx) {
    TermColor tc;
    memset(&tc, 0, sizeof(tc));
    tc.bgr[0] = idx; /* idx field */
    tc.type = TermColor_Indexed;
    return tc;
}

static inline TermColor tv_termcolor_rgb(TColorRGB rgb) {
    TermColor tc;
    tc.bgr[0] = tv_rgb_b(rgb);
    tc.bgr[1] = tv_rgb_g(rgb);
    tc.bgr[2] = tv_rgb_r(rgb);
    tc.type = TermColor_RGB;
    return tc;
}

#endif /* TVISION_COLORS_H */
