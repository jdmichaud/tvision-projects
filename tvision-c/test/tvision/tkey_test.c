#include "test.h"
#include <tvision/tkeys.h>

/* Extra key code constants used by tests (not in the standard enum) */
enum {
    kb0 = 0x0b30,
    kbA = 0x1e61,
    kbCtrlKpDiv = 0x3500,
    kbBiosCtrlN = 0x310e
};

TEST(TKey, ShouldConstructProperly)
{
    struct {
        ushort in_code, in_mods;
        ushort exp_code, exp_mods;
    } testCases[] = {
        { kbNoKey, 0, kbNoKey, 0 },
        { kbNoKey, kbShift | kbCtrlShift | kbAltShift, kbNoKey, 0 },
        { kbCtrlA, 0, 'A', kbCtrlShift },
        { kbCtrlA, kbCtrlShift, 'A', kbCtrlShift },
        { kbCtrlA, kbShift | kbCtrlShift, 'A', kbShift | kbCtrlShift },
        { kbCtrlA, kbAltShift, 'A', kbCtrlShift | kbAltShift },
        { kbCtrlZ, 0, 'Z', kbCtrlShift },
        { kbCtrlZ, kbCtrlShift, 'Z', kbCtrlShift },
        { kbCtrlZ, kbShift | kbCtrlShift, 'Z', kbShift | kbCtrlShift },
        { kbCtrlZ, kbAltShift, 'Z', kbCtrlShift | kbAltShift },
        { kbCtrlZ + 1, 0, kbCtrlZ + 1, 0 },
        { kbCtrlZ + 1, kbShift | kbCtrlShift | kbAltShift, kbCtrlZ + 1, kbShift | kbCtrlShift | kbAltShift },
        { kbGrayPlus, 0, kbGrayPlus, 0 },
        { kbGrayPlus, kbShift | kbCtrlShift | kbAltShift, kbGrayPlus, kbShift | kbCtrlShift | kbAltShift },
        { kbCtrlPrtSc, 0, kbCtrlPrtSc, kbCtrlShift },
        { kbCtrlPrtSc, kbShift | kbCtrlShift | kbAltShift, kbCtrlPrtSc, kbShift | kbCtrlShift | kbAltShift },
        { 'A', 0, 'A', 0 },
        { 'A', kbShift, 'A', kbShift },
        { 'A', kbCtrlShift, 'A', kbCtrlShift },
        { 'A', kbShift | kbCtrlShift, 'A', kbShift | kbCtrlShift },
        { 'A', kbAltShift, 'A', kbAltShift },
        { 'A', kbShift | kbAltShift, 'A', kbShift | kbAltShift },
        { 'A', kbCtrlShift | kbAltShift, 'A', kbCtrlShift | kbAltShift },
        { 'A', kbShift | kbCtrlShift | kbAltShift, 'A', kbShift | kbCtrlShift | kbAltShift },
        { 'a', 0, 'A', 0 },
        { 'a', kbRightAlt, 'A', kbAltShift },
        { 'a', kbShift, 'A', kbShift },
        { 'a', kbCtrlShift, 'A', kbCtrlShift },
        { 'a', kbShift | kbCtrlShift, 'A', kbShift | kbCtrlShift },
        { 'a', kbAltShift, 'A', kbAltShift },
        { 'a', kbShift | kbAltShift, 'A', kbShift | kbAltShift },
        { 'a', kbCtrlShift | kbAltShift, 'A', kbCtrlShift | kbAltShift },
        { 'a', kbShift | kbCtrlShift | kbAltShift, 'A', kbShift | kbCtrlShift | kbAltShift },
        { '0', 0, '0', 0 },
        { '0', kbShift, '0', kbShift },
        { '0', kbCtrlShift, '0', kbCtrlShift },
        { '0', kbShift | kbCtrlShift, '0', kbShift | kbCtrlShift },
        { '0', kbAltShift, '0', kbAltShift },
        { '0', kbShift | kbAltShift, '0', kbShift | kbAltShift },
        { '0', kbCtrlShift | kbAltShift, '0', kbCtrlShift | kbAltShift },
        { '0', kbShift | kbCtrlShift | kbAltShift, '0', kbShift | kbCtrlShift | kbAltShift },
        { kbA, 0, 'A', 0 },
        { kbA, kbShift, 'A', kbShift },
        { kbA, kbCtrlShift, 'A', kbCtrlShift },
        { kbA, kbShift | kbCtrlShift, 'A', kbShift | kbCtrlShift },
        { kbA, kbAltShift, 'A', kbAltShift },
        { kbA, kbShift | kbAltShift, 'A', kbShift | kbAltShift },
        { kbA, kbCtrlShift | kbAltShift, 'A', kbCtrlShift | kbAltShift },
        { kbA, kbShift | kbCtrlShift | kbAltShift, 'A', kbShift | kbCtrlShift | kbAltShift },
        { kb0, 0, '0', 0 },
        { kb0, kbShift, '0', kbShift },
        { kb0, kbCtrlShift, '0', kbCtrlShift },
        { kb0, kbShift | kbCtrlShift, '0', kbShift | kbCtrlShift },
        { kb0, kbAltShift, '0', kbAltShift },
        { kb0, kbShift | kbAltShift, '0', kbShift | kbAltShift },
        { kb0, kbCtrlShift | kbAltShift, '0', kbCtrlShift | kbAltShift },
        { kb0, kbShift | kbCtrlShift | kbAltShift, '0', kbShift | kbCtrlShift | kbAltShift },
        { kbRight, kbShift, kbRight, kbShift },
        { kbAltX, 0, 'X', kbAltShift },
        { kbTab, 0, kbTab, 0 },
        { kbTab, kbShift, kbTab, kbShift },
        { kbShiftTab, 0, kbTab, kbShift },
        { kbTab, kbCtrlShift, kbTab, kbCtrlShift },
        { kbTab, kbShift | kbCtrlShift, kbTab, kbShift | kbCtrlShift },
        { kbShiftTab, kbCtrlShift, kbTab, kbShift | kbCtrlShift },
        { kbShiftTab, kbShift | kbCtrlShift, kbTab, kbShift | kbCtrlShift },
        { kbCtrlTab, kbShift, kbTab, kbShift | kbCtrlShift },
        { kbTab, kbAltShift, kbTab, kbAltShift },
        { kbTab, kbShift | kbCtrlShift | kbAltShift, kbTab, kbShift | kbCtrlShift | kbAltShift },
        { kbShiftTab, kbAltShift, kbTab, kbShift | kbAltShift },
        { kbShiftTab, kbCtrlShift | kbAltShift, kbTab, kbShift | kbCtrlShift | kbAltShift },
        { kbCtrlTab, kbAltShift, kbTab, kbCtrlShift | kbAltShift },
        { kbCtrlTab, kbShift | kbAltShift, kbTab, kbShift | kbCtrlShift | kbAltShift },
        { kbEnter, 0, kbEnter, 0 },
        { kbEnter, kbShift, kbEnter, kbShift },
        { kbEnter, kbCtrlShift, kbEnter, kbCtrlShift },
        { kbEnter, kbShift | kbCtrlShift, kbEnter, kbShift | kbCtrlShift },
        { kbCtrlEnter, kbShift, kbEnter, kbShift | kbCtrlShift },
        { kbEnter, kbAltShift, kbEnter, kbAltShift },
        { kbEnter, kbShift | kbCtrlShift | kbAltShift, kbEnter, kbShift | kbCtrlShift | kbAltShift },
        { kbCtrlEnter, kbAltShift, kbEnter, kbCtrlShift | kbAltShift },
        { kbCtrlEnter, kbShift | kbAltShift, kbEnter, kbShift | kbCtrlShift | kbAltShift },
        { kbTab, kbLeftCtrl, kbTab, kbCtrlShift },
        { kbTab, kbRightCtrl, kbTab, kbCtrlShift },
        { kbTab, kbLeftCtrl, kbTab, kbCtrlShift },
        { kbCtrlTab, kbLeftCtrl, kbTab, kbCtrlShift },
        { kbCtrlTab, kbRightCtrl, kbTab, kbCtrlShift },
        { kbCtrlTab, kbLeftCtrl, kbTab, kbCtrlShift },
        { kbA, kbLeftCtrl, 'A', kbCtrlShift },
        { kbA, kbRightCtrl, 'A', kbCtrlShift },
        { kbCtrlKpDiv, 0, '/', kbCtrlShift },
        { kbBiosCtrlN, 0, 'N', kbCtrlShift },
    };

    size_t count = sizeof(testCases) / sizeof(testCases[0]);
    size_t i;
    for (i = 0; i < count; i++)
    {
        TKey key = tkey_create(testCases[i].in_code, testCases[i].in_mods);
        if (key.code != testCases[i].exp_code || key.mods != testCases[i].exp_mods)
        {
            fprintf(stderr,
                "  FAIL: test case %zu: tkey_create(0x%04X, 0x%04X) = "
                "{0x%04X, 0x%04X}, expected {0x%04X, 0x%04X}\n",
                i, testCases[i].in_code, testCases[i].in_mods,
                key.code, key.mods,
                testCases[i].exp_code, testCases[i].exp_mods);
            _current_test_failed = 1;
        }
    }
}
