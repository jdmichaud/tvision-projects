/*
 * ttext_test.c - Tests for TText and codepage translation.
 *
 * Ported from ttext.test.cpp.
 */

#include "test.h"
#include "test_charops.h"
#include <tvision/ttext.h>
#include <tvision/internal/utf8.h>
#include <string.h>

TEST(TText, ShouldConvertUtf8ToCodePage)
{
    struct { TStringView input; char expected; } testCases[] = {
        { {NULL, 0},        '\0' },
        { {"\0", 1},        '\0' },
        { {"a", 1},         'a'  },
        /* "○" is U+25CB -> CP437 0x09 (tab position in cp437) */
        { {"\xE2\x97\x8B", 3}, '\t' },
        { {"\t", 1},        '\t' },
        /* "≡" is U+2261 -> CP437 0xF0 */
        { {"\xE2\x89\xA1", 3}, '\xF0' },
        /* "€" is U+20AC -> not in CP437, returns 0 */
        { {"\xE2\x82\xAC", 3}, '\0' },
    };
    size_t count = sizeof(testCases) / sizeof(testCases[0]);
    size_t i;
    for (i = 0; i < count; i++)
    {
        char actual = ttext_to_codepage(testCases[i].input);
        EXPECT_EQ(actual, testCases[i].expected);
    }
}

TEST(TText, ShouldConvertCodePageToUtf8)
{
    struct { char input; TStringView expected; } testCases[] = {
        { '\0',  {"\0", 1} },
        { 'a',   {"a", 1} },
        /* 0x09 -> "○" */
        { '\t',  {"\xE2\x97\x8B", 3} },
        /* 0xF0 -> "≡" */
        { '\xF0', {"\xE2\x89\xA1", 3} },
    };
    size_t count = sizeof(testCases) / sizeof(testCases[0]);
    size_t i;
    for (i = 0; i < count; i++)
    {
        TStringView actual = ttext_from_codepage(testCases[i].input);
        EXPECT_SV_EQ(actual, testCases[i].expected);
    }
}

TEST(TText, ShouldOverrideCodePageTranslation)
{
    char customCodepageToUtf8[256][4];
    memset(customCodepageToUtf8, 0, sizeof(customCodepageToUtf8));
    /* 0x10 -> "¥" (U+00A5, 2 bytes UTF-8: 0xC2 0xA5) */
    memcpy(customCodepageToUtf8[0x10], "\xC2\xA5", 2);
    /* 0x80 -> U+10000 (4 bytes UTF-8: 0xF0 0x90 0x80 0x80) */
    memcpy(customCodepageToUtf8[0x80], "\xF0\x90\x80\x80", 4);

    ttext_set_codepage_translation((const char (*)[256][4])&customCodepageToUtf8);

    /* Test toCodePage with custom table */
    {
        struct { TStringView input; char expected; } testCases[] = {
            { {"\xC2\xA5", 2},             '\x10' }, /* "¥" -> 0x10 */
            { {"\x10", 1},                 '\x10' }, /* direct pass-through */
            { {"\x20", 1},                 '\x20' }, /* space -> space */
            { {"\xF0\x90\x80\x80", 4},    '\x80' }, /* U+10000 -> 0x80 */
        };
        size_t count = sizeof(testCases) / sizeof(testCases[0]);
        size_t i;
        for (i = 0; i < count; i++)
        {
            char actual = ttext_to_codepage(testCases[i].input);
            EXPECT_EQ(actual, testCases[i].expected);
        }
    }

    /* Test fromCodePage with custom table */
    {
        struct { char input; TStringView expected; } testCases[] = {
            { '\x10', {"\xC2\xA5", 2} },          /* 0x10 -> "¥" */
            { '\x20', {"\0", 1} },                 /* 0x20 -> null (cleared) */
            { '\x80', {"\xF0\x90\x80\x80", 4} },  /* 0x80 -> U+10000 */
        };
        size_t count = sizeof(testCases) / sizeof(testCases[0]);
        size_t i;
        for (i = 0; i < count; i++)
        {
            TStringView actual = ttext_from_codepage(testCases[i].input);
            EXPECT_SV_EQ(actual, testCases[i].expected);
        }
    }

    /* Reset to default */
    ttext_set_codepage_translation(NULL);

    /* Test that defaults are restored */
    {
        struct { char input; TStringView expected; } testCases[] = {
            /* 0x10 -> "►" */
            { '\x10', {"\xE2\x96\xBA", 3} },
            /* 0x20 -> " " */
            { '\x20', {" ", 1} },
            /* 0x80 -> "Ç" */
            { '\x80', {"\xC3\x87", 2} },
        };
        size_t count = sizeof(testCases) / sizeof(testCases[0]);
        size_t i;
        for (i = 0; i < count; i++)
        {
            TStringView actual = ttext_from_codepage(testCases[i].input);
            EXPECT_SV_EQ(actual, testCases[i].expected);
        }
    }
}

TEST(TText, ShouldConvertUtf8ControlCharacters)
{
    test_charops_init();
    {
        struct { TStringView input; TStringView expected; } testCases[] = {
            { {"\0", 1},                                {"\0", 1} },
            { {"\x01", 1},                              {"\xE2\x98\xBA", 3} }, /* "☺" */
            { {"\x1F", 1},                              {"\xE2\x96\xBC", 3} }, /* "▼" */
            { {" ", 1},                                 {" ", 1} },
            { {"~", 1},                                 {"~", 1} },
            { {"\x7F", 1},                              {"\xE2\x8C\x82", 3} }, /* "⌂" */
            { {"\x80", 1},                              {"\xC3\x87", 2} },     /* "Ç" */
            { {"\xFE", 1},                              {"\xE2\x96\xA0", 3} }, /* "■" */
            { {"\x03" COMBINING_ZIGZAG_UTF8, 3},        {"\xE2\x99\xA5" COMBINING_ZIGZAG_UTF8, 5} }, /* "♥" + combining */
            { {"\xC3\xB1" COMBINING_ZIGZAG_UTF8, 4},    {"\xC3\xB1" COMBINING_ZIGZAG_UTF8, 4} },     /* "ñ" + combining */
        };
        size_t count = sizeof(testCases) / sizeof(testCases[0]);
        size_t i;
        for (i = 0; i < count; i++)
        {
            TScreenCell cells[1];
            TStringView actual;
            memset(cells, 0, sizeof(cells));
            ttext_draw_str(cells, 1, 0, testCases[i].input, 0);
            actual = tcellchar_get_text(&cells[0]._ch);
            EXPECT_SV_EQ(actual, testCases[i].expected);
        }
    }
}

TEST(TText, ShouldConvertUtf32ControlCharacters)
{
    test_charops_init();
    {
        struct { const uint32_t *input; size_t inputLen; TStringView expected; } testCases[] = {
            { (const uint32_t[]){0x00}, 1,          {"\0", 1} },
            { (const uint32_t[]){0x01}, 1,          {"\xEF\xBF\xBD", 3} },   /* U+FFFD "�" */
            { (const uint32_t[]){0x1F}, 1,          {"\xEF\xBF\xBD", 3} },
            { (const uint32_t[]){0x20}, 1,          {" ", 1} },
            { (const uint32_t[]){0x7E}, 1,          {"~", 1} },
            { (const uint32_t[]){0x7F}, 1,          {"\xEF\xBF\xBD", 3} },
            { (const uint32_t[]){0x80}, 1,          {"\xEF\xBF\xBD", 3} },
            { (const uint32_t[]){0xFE}, 1,          {"\xC3\xBE", 2} },       /* "þ" */
            { (const uint32_t[]){0x03, COMBINING_ZIGZAG_UTF32}, 2,
                                                    {"\xEF\xBF\xBD" COMBINING_ZIGZAG_UTF8, 5} },
            { (const uint32_t[]){0xF1, COMBINING_ZIGZAG_UTF32}, 2,    /* ñ = U+00F1 */
                                                    {"\xC3\xB1" COMBINING_ZIGZAG_UTF8, 4} },
        };
        size_t count = sizeof(testCases) / sizeof(testCases[0]);
        size_t i;
        for (i = 0; i < count; i++)
        {
            TScreenCell cells[1];
            TStringView actual;
            memset(cells, 0, sizeof(cells));
            ttext_draw_str_utf32(cells, 1, 0,
                                 testCases[i].input, testCases[i].inputLen, 0);
            actual = tcellchar_get_text(&cells[0]._ch);
            EXPECT_SV_EQ(actual, testCases[i].expected);
        }
    }
}

TEST(TText, ShouldDrawTextInScreenCells)
{
    enum { nCells = 2 };
    test_charops_init();
    {
        struct {
            TStringView input;
            TStringView expected[nCells];
        } testCases[] = {
            { {"a", 1},                     { {"a", 1},  {"\0", 1} } },
            { {"aa", 2},                    { {"a", 1},  {"a", 1}  } },
            { {"\0", 1},                    { {"\0", 1}, {"\0", 1} } },
            { {"\0\0", 2},                  { {"\0", 1}, {"\0", 1} } },
            { {"\0" "a", 2},                { {"\0", 1}, {"a", 1}  } },
            { {"a" COMBINING_ZIGZAG_UTF8, 3},
                                            { {"a" COMBINING_ZIGZAG_UTF8, 3}, {"\0", 1} } },
            { {"\0" COMBINING_ZIGZAG_UTF8, 3},
                                            { {" " COMBINING_ZIGZAG_UTF8, 3}, {"\0", 1} } },
            /* Zero-width joiner test: combining chars after ZWJ are NOT appended */
            { {"\xE0\xA4\x95"    /* क U+0915 */
               DEVANAGARI_VIRAMA_UTF8
               ZERO_WIDTH_JOINER_UTF8
               "\xE0\xA4\xB7",  /* ष U+0937 */
               12},
              { {"\xE0\xA4\x95" DEVANAGARI_VIRAMA_UTF8, 6},
                {"\xE0\xA4\xB7", 3} } },
        };
        size_t count = sizeof(testCases) / sizeof(testCases[0]);
        size_t i;
        for (i = 0; i < count; i++)
        {
            TScreenCell cells[nCells];
            int c;
            memset(cells, 0, sizeof(cells));
            ttext_draw_str(cells, nCells, 0, testCases[i].input, 0);

            for (c = 0; c < nCells; ++c)
            {
                TStringView actual = tcellchar_get_text(&cells[c]._ch);
                EXPECT_SV_EQ(actual, testCases[i].expected[c]);
            }
        }
    }
}
