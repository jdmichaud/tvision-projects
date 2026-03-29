#include "test.h"
#include <tvision/internal/utf8.h>

TEST(Utf8, ShouldConvertUtf16StringToUtf8)
{
    /* Test case 1: empty input */
    {
        char buf[1];
        size_t len = tv_utf16_to_utf8(NULL, 0, buf);
        EXPECT_EQ(len, 0);
    }

    /* Test case 2: "abcd" */
    {
        const uint16_t input[] = { 'a', 'b', 'c', 'd' };
        char buf[16];
        size_t len = tv_utf16_to_utf8(input, 4, buf);
        TStringView result = tv_svn(buf, len);
        EXPECT_SV_EQ(result, tv_sv("abcd"));
    }

    /* Test case 3: "o" + U+1F495 (surrogate pair) + "W"
     * U+1F495 = 0xD83D 0xDC95 in UTF-16
     * In UTF-8: o = 0x6F, U+1F495 = F0 9F 92 95, W = 0x57
     */
    {
        const uint16_t input[] = { 'o', 0xD83D, 0xDC95, 'W' };
        char buf[16];
        size_t len = tv_utf16_to_utf8(input, 4, buf);
        /* Expected: "o" + 4-byte UTF-8 for U+1F495 + "W" = 6 bytes */
        EXPECT_EQ(len, 6);
        /* Verify the UTF-8 encoding byte by byte */
        EXPECT_EQ((uint8_t)buf[0], 'o');
        EXPECT_EQ((uint8_t)buf[1], 0xF0);
        EXPECT_EQ((uint8_t)buf[2], 0x9F);
        EXPECT_EQ((uint8_t)buf[3], 0x92);
        EXPECT_EQ((uint8_t)buf[4], 0x95);
        EXPECT_EQ((uint8_t)buf[5], 'W');
    }
}

TEST(Utf8, ShouldEncodeAndDecodeSingleCodepoints)
{
    /* ASCII */
    {
        char buf[4];
        size_t n = tv_utf8_encode(0x41, buf);  /* 'A' */
        EXPECT_EQ(n, 1);
        EXPECT_EQ(buf[0], 'A');

        uint32_t cp;
        size_t consumed = tv_utf8_decode(buf, n, &cp);
        EXPECT_EQ(consumed, 1);
        EXPECT_EQ(cp, 0x41);
    }

    /* 2-byte: U+00E9 (e-acute) */
    {
        char buf[4];
        size_t n = tv_utf8_encode(0xE9, buf);
        EXPECT_EQ(n, 2);

        uint32_t cp;
        size_t consumed = tv_utf8_decode(buf, n, &cp);
        EXPECT_EQ(consumed, 2);
        EXPECT_EQ(cp, 0xE9);
    }

    /* 3-byte: U+4E16 (CJK character) */
    {
        char buf[4];
        size_t n = tv_utf8_encode(0x4E16, buf);
        EXPECT_EQ(n, 3);

        uint32_t cp;
        size_t consumed = tv_utf8_decode(buf, n, &cp);
        EXPECT_EQ(consumed, 3);
        EXPECT_EQ(cp, 0x4E16);
    }

    /* 4-byte: U+1F600 (emoji) */
    {
        char buf[4];
        size_t n = tv_utf8_encode(0x1F600, buf);
        EXPECT_EQ(n, 4);

        uint32_t cp;
        size_t consumed = tv_utf8_decode(buf, n, &cp);
        EXPECT_EQ(consumed, 4);
        EXPECT_EQ(cp, 0x1F600);
    }
}

TEST(Utf8, ShouldConvertUtf16PairToUtf8)
{
    /* BMP character: 'A' (no trail) */
    {
        uint16_t u16[2] = { 0x0041, 0 };
        char buf[4];
        size_t n = tv_utf16_pair_to_utf8(u16, buf);
        EXPECT_EQ(n, 1);
        EXPECT_EQ(buf[0], 'A');
    }

    /* Surrogate pair: U+1F495 */
    {
        uint16_t u16[2] = { 0xD83D, 0xDC95 };
        char buf[4];
        size_t n = tv_utf16_pair_to_utf8(u16, buf);
        EXPECT_EQ(n, 4);
        EXPECT_EQ((uint8_t)buf[0], 0xF0);
        EXPECT_EQ((uint8_t)buf[1], 0x9F);
        EXPECT_EQ((uint8_t)buf[2], 0x92);
        EXPECT_EQ((uint8_t)buf[3], 0x95);
    }
}
