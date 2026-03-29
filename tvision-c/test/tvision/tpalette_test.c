/*
 * tpalette_test.c - Tests for color palette chain.
 *
 * Verifies that mapColor correctly chains through view palettes
 * to produce the right BIOS color attributes, matching the C++ version.
 */
#include "test.h"
#include <tvision/tv.h>
#include <tvision/internal/ansiwrit.h>

/* We need tprogram_init to set up the app palette */
static TStatusLine *dummy_sl(TRect r) {
    r.a.y = r.b.y - 1;
    TStatusLine *sl = (TStatusLine *)calloc(1, sizeof(TStatusLine));
    tstatusline_init(sl, r, tstatusdef_create(0, 0xFFFF, NULL));
    return sl;
}

static TMenuBar *dummy_mb(TRect r) {
    r.b.y = r.a.y + 1;
    TMenuBar *mb = (TMenuBar *)calloc(1, sizeof(TMenuBar));
    tmenubar_init(mb, r, tmenu_create(
        tmenuitem_create_submenu("~F~ile", kbAltF, 0,
            tmenu_create(tmenuitem_create("E~x~it", cmQuit, kbAltX, 0, NULL)))));
    return mb;
}

static void setup_program(TProgram *prog) {
    tscreen_screen_width = 80;
    tscreen_screen_height = 25;
    if (!tscreen_screen_buffer)
        tscreen_screen_buffer = (TScreenCell *)calloc(80 * 25, sizeof(TScreenCell));
    tprogram_init(prog, (TProgCreateStatusLine)dummy_sl,
                  (TProgCreateMenuBar)dummy_mb, NULL);
}

static void teardown_program(void) {
    free(tscreen_screen_buffer);
    tscreen_screen_buffer = NULL;
}

TEST(Palette, MenuBarNormalTextShouldBeBlackOnGray)
{
    /* C++ cpAppColor[1] = 0x70. Menu mapColor(1) -> app index 2 -> 0x70
     * BIOS 0x70: fg=0(black), bg=7(gray) */
    TProgram prog;
    setup_program(&prog);
    TMenuBar *mb = tprogram_menu_bar;
    ASSERT_TRUE(mb != NULL);

    TColorAttr attr = tview_map_color(&mb->menuview.view, 1);
    EXPECT_EQ((int)(attr.value & 0xFF), 0x70);
    teardown_program();
}

TEST(Palette, MenuBarShortcutShouldBeRedOnGray)
{
    /* C++ cpAppColor[3] = 0x74. Menu mapColor(3) -> app index 4 -> 0x74
     * BIOS 0x74: fg=4(red), bg=7(gray) */
    TProgram prog;
    setup_program(&prog);
    TMenuBar *mb = tprogram_menu_bar;
    ASSERT_TRUE(mb != NULL);

    TColorAttr attr = tview_map_color(&mb->menuview.view, 3);
    EXPECT_EQ((int)(attr.value & 0xFF), 0x74);
    teardown_program();
}

TEST(Palette, MenuBarSelectedShouldBeGreenBg)
{
    /* C++ cpAppColor[4] = 0x20. Menu mapColor(4) -> app index 5 -> 0x20
     * BIOS 0x20: fg=0(black), bg=2(green) */
    TProgram prog;
    setup_program(&prog);
    TMenuBar *mb = tprogram_menu_bar;
    ASSERT_TRUE(mb != NULL);

    TColorAttr attr = tview_map_color(&mb->menuview.view, 4);
    EXPECT_EQ((int)(attr.value & 0xFF), 0x20);
    teardown_program();
}

TEST(Palette, GetColorConventionLoHi)
{
    /* C++ getColor(0x0301) = {lo=mapColor(1), hi=mapColor(3)}
     * lo=0x70 (normal text), hi=0x74 (shortcut) */
    TProgram prog;
    setup_program(&prog);
    TMenuBar *mb = tprogram_menu_bar;
    ASSERT_TRUE(mb != NULL);

    TColorAttr lo = tview_map_color(&mb->menuview.view, 1);
    TColorAttr hi = tview_map_color(&mb->menuview.view, 3);
    /* lo is normal text (black on gray), hi is shortcut (red on gray) */
    EXPECT_EQ((int)(lo.value & 0x0F), 0);  /* fg=black */
    EXPECT_EQ((int)(hi.value & 0x0F), 4);  /* fg=red */
    EXPECT_EQ((int)((lo.value >> 4) & 0x0F), 7);  /* bg=gray */
    EXPECT_EQ((int)((hi.value >> 4) & 0x0F), 7);  /* bg=gray */
    teardown_program();
}

TEST(Palette, BiosToXterm16Red)
{
    /* BIOS color 4 = red. Should map to XTerm16 index 1 (red). */
    uint8_t xterm = tv_bios_to_xterm16(4);
    EXPECT_EQ(xterm, 1);
}

TEST(Palette, BiosToXterm16Black)
{
    /* BIOS color 0 = black. Should map to XTerm16 index 0 (black). */
    uint8_t xterm = tv_bios_to_xterm16(0);
    EXPECT_EQ(xterm, 0);
}

TEST(Palette, BiosToXterm16White)
{
    /* BIOS color 7 = gray/white. Should map to XTerm16 index 7. */
    uint8_t xterm = tv_bios_to_xterm16(7);
    EXPECT_EQ(xterm, 7);
}
