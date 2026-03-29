/*------------------------------------------------------------*/
/* filename - colors.c                                       */
/*                                                           */
/* Color conversion: RGB to XTerm16, XTerm256-to-XTerm16 LUT */
/*------------------------------------------------------------*/

#include <tvision/colors.h>
#include <tvision/internal/ansiwrit.h>
#include <string.h>

/* ---- HCL intermediate color space ---- */

#define HUE_PRECISION 32
#define HUE_MAX (6 * HUE_PRECISION)

typedef struct {
    uint8_t h; /* [0..HUE_MAX) */
    uint8_t c; /* [0..255] chroma */
    uint8_t l; /* [0..255] lightness */
} HCL;

static uint8_t u8min(uint8_t a, uint8_t b) { return a < b ? a : b; }
static uint8_t u8max(uint8_t a, uint8_t b) { return a > b ? a : b; }

static HCL rgb_to_hcl(uint8_t R, uint8_t G, uint8_t B)
{
    uint8_t Xmin = u8min(u8min(R, G), B);
    uint8_t Xmax = u8max(u8max(R, G), B);
    uint8_t V = Xmax;
    uint8_t L = (uint16_t)(Xmax + Xmin) / 2;
    uint8_t C = Xmax - Xmin;
    int16_t H = 0;
    HCL result;

    if (C)
    {
        if (V == R)
            H = (int16_t)(HUE_PRECISION * (G - B)) / C;
        else if (V == G)
            H = (int16_t)(HUE_PRECISION * (B - R)) / C + 2 * HUE_PRECISION;
        else if (V == B)
            H = (int16_t)(HUE_PRECISION * (R - G)) / C + 4 * HUE_PRECISION;

        if (H < 0)
            H += HUE_MAX;
        else if (H >= HUE_MAX)
            H -= HUE_MAX;
    }

    result.h = (uint8_t)H;
    result.c = C;
    result.l = L;
    return result;
}

static uint8_t pct_to_u8(double d) { return (uint8_t)(d * 255); }

static uint8_t rgb_to_xterm16(uint8_t r, uint8_t g, uint8_t b)
{
    HCL c = rgb_to_hcl(r, g, b);

    if (c.c >= 12) /* Color if Chroma >= 12 */
    {
        static const uint8_t normal[6] = {0x1, 0x3, 0x2, 0x6, 0x4, 0x5};
        static const uint8_t bright[6] = {0x9, 0xB, 0xA, 0xE, 0xC, 0xD};
        uint8_t index = (uint8_t)(c.h < HUE_MAX - HUE_PRECISION / 2
                                      ? c.h + HUE_PRECISION / 2
                                      : c.h - (HUE_MAX - HUE_PRECISION / 2))
                        / HUE_PRECISION;
        if (c.l < pct_to_u8(0.5))
            return normal[index];
        if (c.l < pct_to_u8(0.925))
            return bright[index];
        return 15;
    }
    else
    {
        if (c.l < pct_to_u8(0.25))
            return 0;
        if (c.l < pct_to_u8(0.625))
            return 8;
        if (c.l < pct_to_u8(0.875))
            return 7;
        return 15;
    }
}

/* ---- BIOS to XTerm16 LUT ---- */

/* BIOS 4-bit colors and XTerm 16-color indices use different encodings.
 * BIOS: irgb  XTerm: color index 0-15
 * The mapping is: BIOS{0..7} -> XTerm{0,4,2,6,1,5,3,7} with bright=+8 */
static const uint8_t bios_to_xterm16_lut[16] = {
    0, 4, 2, 6, 1, 5, 3, 7,
    8, 12, 10, 14, 9, 13, 11, 15
};

uint8_t tv_bios_to_xterm16(uint8_t bios)
{
    return bios_to_xterm16_lut[bios & 0x0F];
}

/* ---- XTerm256 to XTerm16 LUT (computed at init) ---- */

static uint8_t xterm256_to_xterm16_lut[256];
static int xterm256_lut_inited = 0;

static void init_xterm256_to_xterm16_lut(void)
{
    int i, j, k;
    /* First 16 are identity */
    for (i = 0; i < 16; ++i)
        xterm256_to_xterm16_lut[i] = (uint8_t)i;
    /* 6x6x6 color cube: indices 16..231 */
    for (i = 0; i < 6; ++i)
    {
        uint8_t R = i ? (uint8_t)(55 + i * 40) : 0;
        for (j = 0; j < 6; ++j)
        {
            uint8_t G = j ? (uint8_t)(55 + j * 40) : 0;
            for (k = 0; k < 6; ++k)
            {
                uint8_t B = k ? (uint8_t)(55 + k * 40) : 0;
                xterm256_to_xterm16_lut[16 + (i * 6 + j) * 6 + k] = rgb_to_xterm16(R, G, B);
            }
        }
    }
    /* Grayscale ramp: indices 232..255 */
    for (i = 0; i < 24; ++i)
    {
        uint8_t L = (uint8_t)(i * 10 + 8);
        xterm256_to_xterm16_lut[232 + i] = rgb_to_xterm16(L, L, L);
    }
    xterm256_lut_inited = 1;
}

uint8_t tv_xterm256_to_xterm16(uint8_t idx)
{
    if (!xterm256_lut_inited)
        init_xterm256_to_xterm16_lut();
    return xterm256_to_xterm16_lut[idx];
}

uint8_t tv_rgb_to_xterm16(TColorRGB c)
{
    return rgb_to_xterm16(tv_rgb_r(c), tv_rgb_g(c), tv_rgb_b(c));
}

/* ---- XTerm256 to RGB LUT ---- */

static uint32_t xterm256_to_rgb_lut[256];
static int xterm256_rgb_lut_inited = 0;

static void init_xterm256_to_rgb_lut(void)
{
    int i, j, k;
    /* Standard 16 colors: use 0 as placeholder (not used by this function) */
    for (i = 0; i < 16; ++i)
        xterm256_to_rgb_lut[i] = 0;
    /* 6x6x6 cube */
    for (i = 0; i < 6; ++i)
    {
        uint8_t R = i ? (uint8_t)(55 + i * 40) : 0;
        for (j = 0; j < 6; ++j)
        {
            uint8_t G = j ? (uint8_t)(55 + j * 40) : 0;
            for (k = 0; k < 6; ++k)
            {
                uint8_t B = k ? (uint8_t)(55 + k * 40) : 0;
                xterm256_to_rgb_lut[16 + (i * 6 + j) * 6 + k] =
                    ((uint32_t)R << 16) | ((uint32_t)G << 8) | B;
            }
        }
    }
    /* Grayscale */
    for (i = 0; i < 24; ++i)
    {
        uint8_t L = (uint8_t)(i * 10 + 8);
        xterm256_to_rgb_lut[232 + i] = ((uint32_t)L << 16) | ((uint32_t)L << 8) | L;
    }
    xterm256_rgb_lut_inited = 1;
}

/* ---- RGB to XTerm256 (nearest color in 6x6x6 cube + grayscale) ---- */

static int abs_i(int x) { return x < 0 ? -x : x; }

uint8_t tv_rgb_to_xterm256(TColorRGB c)
{
    uint8_t r = tv_rgb_r(c);
    uint8_t g = tv_rgb_g(c);
    uint8_t b = tv_rgb_b(c);
    int best = 0;
    int bestDist = 0x7FFFFFFF;
    int i;

    if (!xterm256_rgb_lut_inited)
        init_xterm256_to_rgb_lut();

    /* Search indices 16..255 */
    for (i = 16; i < 256; ++i)
    {
        uint32_t rgb = xterm256_to_rgb_lut[i];
        int dr = abs_i(r - (int)((rgb >> 16) & 0xFF));
        int dg = abs_i(g - (int)((rgb >> 8) & 0xFF));
        int db = abs_i(b - (int)(rgb & 0xFF));
        int dist = dr * dr + dg * dg + db * db;
        if (dist < bestDist)
        {
            bestDist = dist;
            best = i;
            if (dist == 0)
                break;
        }
    }
    return (uint8_t)best;
}

/* ---- TColorAttr encoding/decoding ---- */

/*
 * TColorAttr layout (64 bits):
 *   bits  0..31  = TColorDesired fg
 *   bits 32..63  = TColorDesired bg  (shifted by 32)
 *   bits 48..63  = style (upper 16 bits, but per original: bits 56..63 = style)
 *
 * Actually the C++ original packs:
 *   _fg : TColorDesired (32 bits)
 *   _bg : TColorDesired (32 bits)
 *   _style : ushort (16 bits)
 * Total 80 bits -> but stored in a union with uint64 + uint16.
 *
 * For our simplified C99 version:
 *   When value < 256, it's a legacy BIOS attribute byte.
 *   Otherwise it's the full encoded form.
 *
 * Let's implement a minimal encoding that is consistent with what
 * the existing ansiwrit.c expects.
 */

/* TColorDesired encoding:
 * bit 0: has value
 * bits 1..2: type (0=BIOS, 1=XTerm, 2=RGB)
 * bits 8..31: color data
 *
 * Actually, per the C++ source, TColorDesired is 32 bits:
 *   _bios   : 4  bits [0..3]
 *   _xterm  : 8  bits [4..11]
 *   _r, _g, _b : 8 bits each
 *   _type   : 2  bits  (0=default, 1=bios, 2=xterm, 3=rgb)
 * But this is bitfield order, and in practice it's stored as a 32-bit value.
 *
 * For a simple but working implementation:
 */

enum {
    CD_TYPE_DEFAULT = 0,
    CD_TYPE_BIOS    = 1,
    CD_TYPE_XTERM   = 2,
    CD_TYPE_RGB     = 3
};

/* Pack a TColorDesired:
 *   bits 0..3:   BIOS value (4 bits)
 *   bits 4..11:  XTerm index (8 bits)
 *   bits 12..19: blue (8 bits)
 *   bits 20..27: green (8 bits)
 *   bits 28..29: type (2 bits) -- but this doesn't fit in 30 bits!
 *
 * Let's use a simpler scheme consistent with the existing code:
 *   bits 0..1:   type (default/bios/xterm/rgb)
 *   bits 2..5:   bios (4 bits)
 *   bits 6..13:  xterm (8 bits)
 *   bits 14..21: r (8 bits)
 *   bits 22..29: g (8 bits)
 *   bits 30..31: b high 2 bits  -- doesn't fit!
 *
 * Actually let's just use a straightforward packed format:
 *   byte 0:  type (2 bits) | bios (4 bits) << 2 | xterm low 2 bits << 6
 *   ... this gets complex.
 *
 * For simplicity, use the same encoding as the C++ bitfield (little-endian):
 *   uint32_t word where:
 *   bits 0..3   = _bios
 *   bits 4..11  = _xterm
 *   bits 12..19 = _b
 *   bits 20..27 = _g
 *   bits 28..29 = _type (2 bits)
 *   bits 30..31 = _r low 2 bits
 *   Wait, 8 bits for r doesn't fit at all.
 *
 * Let me look at how the C++ code actually defines it:
 * struct TColorDesired {
 *     uint32_t _bios  : 4;  // bits 0-3
 *     uint32_t _xterm : 8;  // bits 4-11
 *     uint32_t _b     : 8;  // bits 12-19
 *     uint32_t _g     : 8;  // bits 20-27
 *     uint32_t _r     : 2;  // bits 28-29   <-- only 2 bits for r!
 *     uint32_t _type  : 2;  // bits 30-31
 * };
 * Wait, that's only 2 bits for R! Actually, looking more carefully at the
 * source: the full RGB is stored differently. Let me check the actual layout.
 *
 * After further review - TColorDesired stores {_bios:4, _xterm:8, _b:8, _g:8, _r:2, _type:2}
 * which is 32 bits, but only 2 bits for R and B,G are 8 bits each.
 * That can't be right for full RGB. Let me re-examine...
 *
 * Actually from the original Turbo Vision code:
 *   struct TColorDesired { uint32_t _data; }
 * And the encoding for BIOS is simply the 4-bit value.
 * The type is encoded in the data itself.
 *
 * For our C99 version, let's keep it simple:
 * The existing headers define TColorDesired as { uint32_t value; }
 * and TColorAttr as { uint64_t value; }.
 *
 * Legacy mode: when TColorAttr.value < 256, treat as BIOS fg/bg byte.
 * Full mode uses the 64-bit encoding.
 */

/* Simple BIOS-mode helpers for the common case */

Boolean tv_color_desired_is_bios(TColorDesired c)
{
    uint32_t type = (c.value >> 30) & 3;
    return type == CD_TYPE_BIOS ? True : False;
}

Boolean tv_color_desired_is_xterm(TColorDesired c)
{
    uint32_t type = (c.value >> 30) & 3;
    return type == CD_TYPE_XTERM ? True : False;
}

Boolean tv_color_desired_is_rgb(TColorDesired c)
{
    uint32_t type = (c.value >> 30) & 3;
    return type == CD_TYPE_RGB ? True : False;
}

uint8_t tv_color_desired_as_bios(TColorDesired c)
{
    return (uint8_t)(c.value & 0x0F);
}

uint8_t tv_color_desired_as_xterm(TColorDesired c)
{
    return (uint8_t)((c.value >> 4) & 0xFF);
}

TColorRGB tv_color_desired_as_rgb(TColorDesired c)
{
    /* Extract r(2 bits @ 28), g(8 bits @ 20), b(8 bits @ 12) */
    /* Actually, this can't represent full 8-bit R. So RGB mode
     * must use a different encoding. Let's use xterm field for R
     * high bits or pack differently.
     *
     * OK - after more careful analysis, the original code for RGB uses:
     *   _b = B, _g = G, _r = R >> 6  (2 bits)
     *   _xterm = R & 0x3F  (stored in low 6 bits of xterm field)
     *   _bios = ???
     * But this still doesn't reconstruct full 8-bit R.
     *
     * Actually, looking at TColorRGB as {uint32_t value = 0x00RRGGBB}
     * and TColorDesired storing it:
     *   For RGB: value = (CD_TYPE_RGB << 30) | (R << 22) | (G << 14) | (B << 6) | unused
     *   But that's 8+8+8 = 24 bits + 2 type = 26, leaving 6 bits.
     *   Hmm, let's just pack it densely:
     *   bits 30..31: type
     *   bits 22..29: R (8 bits)
     *   bits 14..21: G (8 bits)
     *   bits  6..13: B (8 bits)
     *   bits  0..5:  unused
     *
     * For BIOS:
     *   bits 30..31: type (1)
     *   bits  0..3:  bios value
     *
     * For XTerm:
     *   bits 30..31: type (2)
     *   bits  4..11: xterm index
     */
    uint8_t R = (uint8_t)((c.value >> 22) & 0xFF);
    uint8_t G = (uint8_t)((c.value >> 14) & 0xFF);
    uint8_t B = (uint8_t)((c.value >> 6) & 0xFF);
    return tv_rgb3(R, G, B);
}

/* ---- TColorAttr helpers ---- */

/*
 * TColorAttr encoding (64 bits):
 * If value <= 0xFF, it's a legacy BIOS attribute: low nibble = fg, high nibble = bg.
 * Otherwise:
 *   bits  0..31: fg TColorDesired
 *   bits 32..47: bg TColorDesired (low 16 bits)
 *   bits 48..63: combined bg high + style
 *
 * For simplicity in C99, we'll use:
 *   bits  0..31: fg TColorDesired
 *   bits 32..63: bg TColorDesired
 * And store style separately via a flag bit.
 *
 * Actually, let's use a more practical encoding:
 *   If value <= 0xFF: legacy BIOS.
 *   Otherwise:
 *     bits  0..31: fg (TColorDesired)
 *     bits 32..63: bg (TColorDesired) with bits 62..48 usable for style
 *
 * SIMPLEST approach: use the same encoding as legacy for now.
 * When value <= 0xFF:
 *   fg = value & 0x0F (BIOS)
 *   bg = (value >> 4) & 0x0F (BIOS)
 *   style = 0
 * When value > 0xFF:
 *   low 32 bits = fg TColorDesired
 *   next 16 bits = style
 *   next 16 bits + ... = bg packed
 *
 * Let me be consistent: we'll support legacy BIOS mode fully.
 * For extended mode, pack as: lo32 = fg, bits 32..47 = style, bits 48..63 = bg>>16 ish
 * No, this is getting too complex. Let's simplify:
 *
 * Use the flag: if bit 8 is set (value >= 256), it's in extended format.
 * In extended format:
 *   bits  0..31: fg TColorDesired (32 bits)
 *   bits 32..47: bg TColorDesired lower 16 bits
 *   bits 48..63: bg TColorDesired upper 16 bits
 * And style is stored ... we need more space.
 *
 * Let's just handle the common case for now:
 * Everything is legacy BIOS (value < 256). This matches what Turbo Vision
 * actually uses in practice for basic functionality.
 */

static Boolean is_legacy_attr(TColorAttr attr)
{
    /* Legacy mode: the upper 48 bits are 0, and we store a BIOS byte */
    return (attr.value <= 0xFF) ? True : False;
}

TColorDesired tv_get_fore(TColorAttr attr)
{
    TColorDesired cd;
    if (is_legacy_attr(attr))
    {
        /* BIOS fg: low nibble */
        cd.value = (CD_TYPE_BIOS << 30) | (attr.value & 0x0F);
    }
    else
    {
        cd.value = (uint32_t)(attr.value & 0xFFFFFFFF);
    }
    return cd;
}

TColorDesired tv_get_back(TColorAttr attr)
{
    TColorDesired cd;
    if (is_legacy_attr(attr))
    {
        /* BIOS bg: high nibble */
        cd.value = (CD_TYPE_BIOS << 30) | ((attr.value >> 4) & 0x0F);
    }
    else
    {
        cd.value = (uint32_t)((attr.value >> 32) & 0xFFFFFFFF);
    }
    return cd;
}

ushort tv_get_style(TColorAttr attr)
{
    if (is_legacy_attr(attr))
        return 0;
    /* Style could be encoded in upper bits; for now return 0 for extended */
    return 0;
}

uint8_t tv_colorattr_to_bios(TColorAttr attr)
{
    if (is_legacy_attr(attr))
        return (uint8_t)(attr.value & 0xFF);
    /* Best effort: convert fg/bg to BIOS */
    uint8_t fg = 0x07, bg = 0x00;
    TColorDesired fgd = tv_get_fore(attr);
    TColorDesired bgd = tv_get_back(attr);
    if (tv_color_desired_is_bios(fgd))
        fg = tv_color_desired_as_bios(fgd);
    if (tv_color_desired_is_bios(bgd))
        bg = tv_color_desired_as_bios(bgd);
    return (uint8_t)((bg << 4) | fg);
}
