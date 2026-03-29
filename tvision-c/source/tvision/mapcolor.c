/*-------------------------------------------------------------------*/
/* filename -   mapcolor.c                                           */
/*                                                                   */
/* function(s)                                                       */
/*          mapColor -- maps a color into a pointer into the current */
/*                      palette.                                     */
/*-------------------------------------------------------------------*/

#include <tvision/tv.h>
#include <string.h>

/*
 * The original C++ mapColor walks the owner chain, consulting each
 * view's palette at each level. In the C99 port, we implement a
 * simplified version: tview_map_color walks up the owner chain to
 * TProgram, which does the final palette lookup.
 *
 * The cpAppColor palette from the original Turbo Vision provides
 * the BIOS attribute bytes for the color scheme.
 */

/* errorAttr: returned when an invalid color index is used */
static const TColorAttr errorAttr = { 0xCFCF };

/* The standard Turbo Vision color palette (cpAppColor) */
static const unsigned char cpAppColor[] = {
    0x71, 0x70, 0x78, 0x74, 0x20, 0x28, 0x24, 0x17,  /*  1- 8  */
    0x1F, 0x1A, 0x31, 0x31, 0x1E, 0x71, 0x1F,         /*  9-15  */
    0x37, 0x3F, 0x3A, 0x13, 0x13, 0x3E, 0x21, 0x3F,   /* 16-23  */
    0x70, 0x7F, 0x7A, 0x13, 0x13, 0x70, 0x7F, 0x7E,   /* 24-31  */
    0x70, 0x7F, 0x7A, 0x13, 0x13, 0x70, 0x70, 0x7F,   /* 32-39  */
    0x7E, 0x20, 0x2B, 0x2F, 0x78, 0x2E, 0x70, 0x30,   /* 40-47  */
    0x3F, 0x3E, 0x1F, 0x2F, 0x1A, 0x20, 0x72, 0x31,   /* 48-55  */
    0x31, 0x30, 0x2F, 0x3E, 0x31, 0x13, 0x38, 0x00,   /* 56-63  */
    0x17, 0x1F, 0x1A, 0x71, 0x71, 0x1E, 0x17, 0x1F,   /* 64-71  */
    0x1E, 0x20, 0x2B, 0x2F, 0x78, 0x2E, 0x10, 0x30,   /* 72-79  */
    0x3F, 0x3E, 0x70, 0x2F, 0x7A, 0x20, 0x12, 0x31,   /* 80-87  */
    0x31, 0x30, 0x2F, 0x3E, 0x31, 0x13, 0x38, 0x00,   /* 88-95  */
    0x37, 0x3F, 0x3A, 0x13, 0x13, 0x3E, 0x30, 0x3F,   /* 96-103 */
    0x3E, 0x20, 0x2B, 0x2F, 0x78, 0x2E, 0x30, 0x70,   /*104-111 */
    0x7F, 0x7E, 0x1F, 0x2F, 0x1A, 0x20, 0x32, 0x31,   /*112-119 */
    0x71, 0x70, 0x2F, 0x7E, 0x71, 0x13, 0x78, 0x00,   /*120-127 */
    0x37, 0x3F, 0x3A, 0x13, 0x13, 0x30, 0x3E, 0x1E    /*128-135 */
};

enum { cpAppColorLen = sizeof(cpAppColor) };

/* The standard menu view palette (cpMenuView) maps menu-level indices
 * into application-level indices. In the original Turbo Vision:
 *   cpMenuView = "\x02\x03\x04\x05\x06\x07"
 * This means:
 *   menu index 1 -> app index 2 (0x70 = normal text)
 *   menu index 2 -> app index 3 (0x78 = disabled text)
 *   menu index 3 -> app index 4 (0x74 = shortcut)
 *   menu index 4 -> app index 5 (0x20 = selected)
 *   menu index 5 -> app index 6 (0x28 = selected disabled)
 *   menu index 6 -> app index 7 (0x24 = selected shortcut)
 *
 * cpStatusLine = "\x02\x03\x04\x05\x06\x07"
 * This maps status line indices to the same app indices.
 *
 * For simplicity, the C99 mapColor function applies the palette
 * mapping all at once. Most views use indices that are already
 * direct offsets into the application palette.
 */

TColorAttr tv_map_color_with_palette(TView *self, uchar index)
{
    (void)self;
    if (index == 0)
        return errorAttr;
    if (index <= cpAppColorLen)
        return tv_colorattr(cpAppColor[index - 1]);
    return tv_colorattr(index);
}

/*
 * tprogram_map_color - palette lookup for TProgram.
 * This is installed as the mapColor function in the TProgram vtable.
 * It directly indexes into the application color palette.
 */
TColorAttr tprogram_map_color(TView *self, uchar index)
{
    (void)self;
    if (index == 0)
        return errorAttr;
    if (index <= cpAppColorLen)
        return tv_colorattr(cpAppColor[index - 1]);
    return tv_colorattr(index);
}
