#include "test.h"

/* Definition of global test state */
TestEntry *_test_list_head = NULL;
TestEntry **_test_list_tail = &_test_list_head;
int _test_failures = 0;
int _test_total = 0;
int _test_passed = 0;
int _current_test_failed = 0;
jmp_buf _test_abort_jmp;

void _register_test(TestEntry *entry) {
    entry->next = NULL;
    *_test_list_tail = entry;
    _test_list_tail = &entry->next;
}

int _run_all_tests(void) {
    TestEntry *entry;
    int count;
    _test_total = 0;
    _test_passed = 0;
    _test_failures = 0;

    count = 0;
    for (entry = _test_list_head; entry; entry = entry->next) count++;

    printf("[==========] Running %d tests.\n", count);

    for (entry = _test_list_head; entry; entry = entry->next) {
        _test_total++;
        _current_test_failed = 0;
        printf("[ RUN      ] %s.%s\n", entry->suite, entry->name);

        if (setjmp(_test_abort_jmp) == 0) {
            entry->func();
        }

        if (_current_test_failed) {
            printf("[   FAILED ] %s.%s\n", entry->suite, entry->name);
            _test_failures++;
        } else {
            printf("[       OK ] %s.%s\n", entry->suite, entry->name);
            _test_passed++;
        }
    }

    printf("[==========] %d tests ran.\n", _test_total);
    if (_test_failures == 0) {
        printf("[  PASSED  ] %d tests.\n", _test_passed);
    } else {
        printf("[  FAILED  ] %d tests.\n", _test_failures);
    }

    return _test_failures > 0 ? 1 : 0;
}

int main(void) {
    return RUN_ALL_TESTS();
}
