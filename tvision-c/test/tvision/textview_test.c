/*
 * textview_test.c - Tests for TTerminal prevLines
 */
#include "test.h"
#include <tvision/tv.h>

/* Terminal state for test initialization */
typedef struct {
    ushort queBack;
    ushort queFront;
    char buffer[9]; /* 8 + 1 for null */
} TTerminalState;

static void init_test_terminal(TTerminal *term, const TTerminalState *state)
{
    tterminal_init(term, tv_rect(0, 0, 0, 0), NULL, NULL, 8);
    memcpy(term->buffer, state->buffer, term->bufSize);
    term->queBack = state->queBack;
    term->queFront = state->queFront;
}

TEST(TTerminal, prevLinesShouldWorkProperly)
{
    struct {
        TTerminalState state;
        ushort pos;
        ushort lines;
        ushort expected;
    } testCases[] = {
        /* {queBack, queFront, buffer}, pos, lines, expected */
        {{0, 0, ""}, 0, 1, 0},
        {{0, 7, "ab\ncd\ne"}, 7, 1, 6},
        {{0, 7, "ab\ncd\ne"}, 6, 1, 6},
        {{0, 7, "ab\ncd\ne"}, 5, 1, 3},
        {{0, 7, "ab\ncd\ne"}, 4, 1, 3},
        {{0, 7, "ab\ncd\ne"}, 3, 1, 3},
        {{0, 7, "ab\ncd\ne"}, 2, 1, 0},
        {{0, 7, "ab\ncd\ne"}, 1, 1, 0},
        {{0, 7, "ab\ncd\ne"}, 0, 1, 0},
        {{0, 4, "a\nb\n"}, 4, 1, 4},
        {{0, 4, "a\nb\n"}, 4, 2, 2},
        {{0, 4, "a\nb\n"}, 4, 3, 0},
        {{0, 4, "a\nb\n"}, 3, 1, 2},
        {{0, 4, "a\nb\n"}, 3, 2, 0},
        {{0, 4, "a\nb\n"}, 3, 3, 0},
        {{4, 3, "aaa\0aaaa"}, 3, 1, 4},
        {{4, 3, "a\na\0aaaa"}, 5, 1, 4},
        {{7, 0, "\0\0\0\0\0\0\0a"}, 0, 1, 7},
    };

    int numCases = (int)(sizeof(testCases) / sizeof(testCases[0]));
    for (int tc = 0; tc < numCases; ++tc) {
        TTerminal term;
        init_test_terminal(&term, &testCases[tc].state);

        ushort result = tterminal_prev_lines(&term, testCases[tc].pos,
                                              testCases[tc].lines);

        if (result != testCases[tc].expected) {
            fprintf(stderr, "  FAIL: test case %d: prevLines(pos=%u, lines=%u) = %u, expected %u\n",
                    tc, testCases[tc].pos, testCases[tc].lines,
                    result, testCases[tc].expected);
            _current_test_failed = 1;
        }

        tterminal_destroy(&term);
    }
}
