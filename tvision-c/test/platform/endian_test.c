/*
 * endian_test.c - Tests for struct aliasing behavior and endianness.
 *
 * Ported from endian.test.cpp.
 */

#include "test.h"
#include <tvision/ttypes.h>
#include <tvision/colors.h>
#include <tvision/events.h>
#include <tvision/views.h>

TEST(Endianness, AliasingInKeyDownEventShouldWorkCorrectly)
{
    KeyDownEvent keyDown;
    memset(&keyDown, 0, sizeof(keyDown));
    keyDown.keyCode = 0x1234;
    EXPECT_EQ(keyDown.charScan.charCode, 0x34);
    EXPECT_EQ(keyDown.charScan.scanCode, 0x12);
}

TEST(Endianness, AliasingInMessageEventShouldWorkCorrectly)
{
    MessageEvent message;
    memset(&message, 0, sizeof(message));
    message.infoPtr = (void *)(size_t)0x12345678;

    EXPECT_EQ(message.infoByte, 0x78);
    EXPECT_EQ(message.infoChar, 0x78);
    EXPECT_EQ(message.infoWord, 0x5678);
    EXPECT_EQ(message.infoInt, 0x5678);
    EXPECT_EQ(message.infoLong, 0x12345678);
}

TEST(Endianness, ColorsWithBitFieldsShouldBehaveAsExpected)
{
    TColorRGB rgb = tv_rgb(0x112233);
    EXPECT_EQ(tv_rgb_r(rgb), 0x11);
    EXPECT_EQ(tv_rgb_g(rgb), 0x22);
    EXPECT_EQ(tv_rgb_b(rgb), 0x33);

    {
        TColorBIOS bios = tv_bios(0x3);
        EXPECT_EQ(tv_bios_b(bios), 1);
        EXPECT_EQ(tv_bios_g(bios), 1);
        EXPECT_EQ(tv_bios_r(bios), 0);
        EXPECT_EQ(tv_bios_bright(bios), 0);
    }

    {
        TColorBIOS bios = tv_bios(0xC);
        EXPECT_EQ(tv_bios_b(bios), 0);
        EXPECT_EQ(tv_bios_g(bios), 0);
        EXPECT_EQ(tv_bios_r(bios), 1);
        EXPECT_EQ(tv_bios_bright(bios), 1);
    }
}

TEST(Endianness, TWindowShouldHandleSelectCommand)
{
    short number = 1;
    TWindow window;
    twindow_init(&window, tv_rect(0, 0, 0, 0), NULL, number);

    void *response = tv_message(&window.group.view, evBroadcast, cmSelectWindowNum, (void *)(size_t)number);
    EXPECT_EQ((size_t)response, (size_t)&window);

    twindow_shut_down(&window);
}

TEST(Endianness, TermColorShouldBehaveAsExpected)
{
    {
        TColorRGB rgb = tv_rgb(0x123456);
        TermColor termRgb = tv_termcolor_rgb(rgb);
        EXPECT_EQ(termRgb.type, TermColor_RGB);
        EXPECT_EQ(termRgb.bgr[0], 0x56);
        EXPECT_EQ(termRgb.bgr[1], 0x34);
        EXPECT_EQ(termRgb.bgr[2], 0x12);
    }

    {
        uint8_t idx = 15;
        TermColor termIdx = tv_termcolor_indexed(idx);
        EXPECT_EQ(termIdx.type, TermColor_Indexed);
        EXPECT_EQ(termIdx.bgr[0], idx);
    }

    {
        TermColor termNoColor = tv_termcolor_nocolor();
        EXPECT_EQ(termNoColor.type, TermColor_NoColor);
    }
}
