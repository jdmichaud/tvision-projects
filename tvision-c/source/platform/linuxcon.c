/*------------------------------------------------------------*/
/* filename - linuxcon.c                                     */
/*                                                           */
/* Linux console specifics                                   */
/*------------------------------------------------------------*/

#ifdef __linux__

#include <tvision/tv.h>
#include <tvision/internal/conctl.h>
#include <tvision/internal/termio.h>
#include <sys/ioctl.h>
#include <linux/keyboard.h>

/* Convert Linux kernel key modifier bits to Turbo Vision modifier flags */
ushort tv_convert_linux_key_modifiers(ushort linuxShiftState)
{
    static const struct {
        uchar kb;
        uchar tv;
    } flags[] = {
        { 1 << KG_SHIFT,  kbShift    },
        { 1 << KG_CTRLL,  kbLeftCtrl },
        { 1 << KG_CTRLR,  kbRightCtrl},
        { 1 << KG_ALT,    kbLeftAlt  },
        { 1 << KG_ALTGR,  kbRightAlt },
    };
    enum { nflags = sizeof(flags) / sizeof(flags[0]) };

    ushort modifiers = 0;
    int i;

    for (i = 0; i < (int)nflags; ++i)
    {
        if (linuxShiftState & flags[i].kb)
            modifiers |= flags[i].tv;
    }
    /* If KG_CTRL was detected but neither KG_CTRLL nor KG_CTRLR */
    if ((linuxShiftState & (1 << KG_CTRL)) && !(modifiers & kbCtrlShift))
        modifiers |= kbLeftCtrl;

    return modifiers;
}

/* Get keyboard modifiers from Linux console */
ushort tv_linux_get_keyboard_modifiers(const ConsoleCtl *con)
{
    char res = 6;
    if (con && ioctl(tv_conctl_in(con), TIOCLINUX, &res) != -1)
        return tv_convert_linux_key_modifiers((ushort)(unsigned char)res);
    return 0;
}

#endif /* __linux__ */
