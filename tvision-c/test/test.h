/*
 * Minimal C99 test framework - compatible with tvision test patterns.
 *
 * Usage:
 *   TEST(SuiteName, TestName) { ... }
 *   EXPECT_EQ(actual, expected);
 *   ASSERT_EQ(actual, expected);
 *   EXPECT_SV_EQ(a, b);
 *
 * In main(): return RUN_ALL_TESTS();
 */

#ifndef TVISION_TEST_H
#define TVISION_TEST_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <setjmp.h>

#include <tvision/ttypes.h>

/* Test registry */
typedef void (*TestFunc)(void);

typedef struct TestEntry {
    const char *suite;
    const char *name;
    TestFunc func;
    struct TestEntry *next;
} TestEntry;

/* Global test state - declared extern, defined in test_main.c */
extern TestEntry *_test_list_head;
extern TestEntry **_test_list_tail;
extern int _test_failures;
extern int _test_total;
extern int _test_passed;
extern int _current_test_failed;
extern jmp_buf _test_abort_jmp;

void _register_test(TestEntry *entry);
int _run_all_tests(void);

#define TEST(suite, name) \
    static void test_##suite##_##name(void); \
    static TestEntry _entry_##suite##_##name = { #suite, #name, test_##suite##_##name, NULL }; \
    __attribute__((constructor)) static void _reg_##suite##_##name(void) { \
        _register_test(&_entry_##suite##_##name); \
    } \
    static void test_##suite##_##name(void)

/* Assertion macros */
#define EXPECT_EQ(a, b) do { \
    long long _a = (long long)(a); \
    long long _b = (long long)(b); \
    if (_a != _b) { \
        fprintf(stderr, "  FAIL: %s:%d: EXPECT_EQ(%s, %s): %lld != %lld\n", \
                __FILE__, __LINE__, #a, #b, _a, _b); \
        _current_test_failed = 1; \
    } \
} while (0)

#define EXPECT_NE(a, b) do { \
    long long _a = (long long)(a); \
    long long _b = (long long)(b); \
    if (_a == _b) { \
        fprintf(stderr, "  FAIL: %s:%d: EXPECT_NE(%s, %s): both = %lld\n", \
                __FILE__, __LINE__, #a, #b, _a); \
        _current_test_failed = 1; \
    } \
} while (0)

#define ASSERT_EQ(a, b) do { \
    long long _a = (long long)(a); \
    long long _b = (long long)(b); \
    if (_a != _b) { \
        fprintf(stderr, "  FAIL: %s:%d: ASSERT_EQ(%s, %s): %lld != %lld\n", \
                __FILE__, __LINE__, #a, #b, _a, _b); \
        _current_test_failed = 1; \
        longjmp(_test_abort_jmp, 1); \
    } \
} while (0)

#define ASSERT_NE(a, b) do { \
    long long _a = (long long)(a); \
    long long _b = (long long)(b); \
    if (_a == _b) { \
        fprintf(stderr, "  FAIL: %s:%d: ASSERT_NE(%s, %s): both = %lld\n", \
                __FILE__, __LINE__, #a, #b, _a); \
        _current_test_failed = 1; \
        longjmp(_test_abort_jmp, 1); \
    } \
} while (0)

#define ASSERT_TRUE(cond) do { \
    if (!(cond)) { \
        fprintf(stderr, "  FAIL: %s:%d: ASSERT_TRUE(%s)\n", \
                __FILE__, __LINE__, #cond); \
        _current_test_failed = 1; \
        longjmp(_test_abort_jmp, 1); \
    } \
} while (0)

#define EXPECT_TRUE(cond) do { \
    if (!(cond)) { \
        fprintf(stderr, "  FAIL: %s:%d: EXPECT_TRUE(%s)\n", \
                __FILE__, __LINE__, #cond); \
        _current_test_failed = 1; \
    } \
} while (0)

#define EXPECT_FALSE(cond) do { \
    if ((cond)) { \
        fprintf(stderr, "  FAIL: %s:%d: EXPECT_FALSE(%s)\n", \
                __FILE__, __LINE__, #cond); \
        _current_test_failed = 1; \
    } \
} while (0)

/* Compare TStringView */
#define EXPECT_SV_EQ(a, b) do { \
    TStringView _a = (a); \
    TStringView _b = (b); \
    if (!tv_sv_eq(_a, _b)) { \
        fprintf(stderr, "  FAIL: %s:%d: EXPECT_SV_EQ(%s, %s): ", \
                __FILE__, __LINE__, #a, #b); \
        fprintf(stderr, "'%.*s' (len=%zu) != '%.*s' (len=%zu)\n", \
                (int)_a.len, _a.str, _a.len, \
                (int)_b.len, _b.str, _b.len); \
        _current_test_failed = 1; \
    } \
} while (0)

/* Compare memory blocks */
#define EXPECT_MEM_EQ(a, b, n) do { \
    if (memcmp((a), (b), (n)) != 0) { \
        fprintf(stderr, "  FAIL: %s:%d: EXPECT_MEM_EQ(%s, %s, %s)\n", \
                __FILE__, __LINE__, #a, #b, #n); \
        _current_test_failed = 1; \
    } \
} while (0)

/* Run all tests */
#define RUN_ALL_TESTS() _run_all_tests()

#endif /* TVISION_TEST_H */
