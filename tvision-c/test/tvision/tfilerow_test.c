/*
 * tfilerow_test.c - Tests for file row formatting in tvdir.
 *
 * The C++ tvdir formats file rows as:
 *   <name padded to 18 columns>  <8-char size> <date> <time>  <attrs>
 *
 * Key rules:
 * - Name is truncated to 18 columns (using TText::scroll for Unicode)
 * - Name is padded with spaces to exactly 18 columns
 * - Size is right-aligned in 8 chars
 * - Date is MM-DD-YY
 * - Time is HH:MM
 * - Attrs are single chars (a/r/s/h or dot)
 */
#include "test.h"
#include <tvision/tv.h>

/* Replicate the formatting logic we want to test.
 * This is the EXPECTED behavior — matching the C++ formatFileRow. */
static void format_name_column(const char *name, char *out, size_t outSize)
{
    /* Use ttext_scroll to find 18 columns worth of the name */
    TStringView sv = tv_sv(name);
    size_t nameLen = 0;
    size_t nameWidth = 0;
    ttext_scroll_ex(sv, 18, False, &nameLen, &nameWidth);

    /* Copy the truncated name */
    size_t pad = 18 - nameWidth;
    if (nameLen + pad >= outSize)
        nameLen = outSize - pad - 1;
    memcpy(out, name, nameLen);
    /* Pad with spaces to 18 columns */
    memset(out + nameLen, ' ', pad);
    out[nameLen + pad] = '\0';
}

TEST(FileRow, ShortNameShouldBePaddedTo18)
{
    char col[32];
    format_name_column("hello.txt", col, sizeof(col));
    /* "hello.txt" is 9 chars, padded to 18 */
    EXPECT_EQ(strlen(col), 18);
    EXPECT_EQ(memcmp(col, "hello.txt         ", 18), 0);
}

TEST(FileRow, ExactlyEighteenCharsShouldNotPad)
{
    char col[32];
    format_name_column("123456789012345678", col, sizeof(col));
    EXPECT_EQ(strlen(col), 18);
    EXPECT_EQ(memcmp(col, "123456789012345678", 18), 0);
}

TEST(FileRow, LongNameShouldBeTruncatedTo18)
{
    char col[32];
    format_name_column("this_is_a_very_long_filename.txt", col, sizeof(col));
    /* Should be exactly 18 chars */
    EXPECT_EQ(strlen(col), 18);
    /* First 18 chars of the name */
    EXPECT_EQ(memcmp(col, "this_is_a_very_lon", 18), 0);
}

TEST(FileRow, ColumnsAfterNameShouldBeAligned)
{
    /* Two files with different name lengths should have their
     * size columns start at the same position */
    char col1[32], col2[32];
    format_name_column("a.txt", col1, sizeof(col1));
    format_name_column("very_long_name.tar.gz", col2, sizeof(col2));

    /* Both should be exactly 18 chars */
    EXPECT_EQ(strlen(col1), 18);
    EXPECT_EQ(strlen(col2), 18);
}
