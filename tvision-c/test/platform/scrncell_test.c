/*
 * scrncell_test.c - Tests for struct sizes and alignments.
 *
 * Ported from scrncell.test.cpp.
 * In C99, we check size and alignment. C does not have std::is_trivial,
 * so we only verify sizeof and alignof.
 */

#include "test.h"
#include <tvision/scrncell.h>

/* C11 has alignof via stdalign.h; for C99 with GCC/Clang use __alignof__. */
#ifndef alignof
#define alignof(T) __alignof__(T)
#endif

#define check_size_align(T, expected_size, expected_align) \
    EXPECT_EQ(sizeof(T), expected_size); \
    EXPECT_EQ(alignof(T), expected_align)

TEST(Scrncell, StructsShouldHaveTheExpectedAlignmentAndSize)
{
    check_size_align(TColorDesired, 4,  alignof(uint32_t));
    check_size_align(TColorAttr,    8,  alignof(uint64_t));
    check_size_align(TAttrPair,     16, alignof(uint64_t));
    check_size_align(TCellChar,     16, alignof(uint8_t));
    check_size_align(TScreenCell,   24, alignof(uint64_t));
    check_size_align(TColorBIOS,    1,  alignof(uint8_t));
    check_size_align(TColorRGB,     4,  alignof(uint32_t));
    check_size_align(TColorXTerm,   1,  alignof(uint8_t));
}
