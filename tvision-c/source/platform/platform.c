/*------------------------------------------------------------*/
/* filename - platform.c                                     */
/*                                                           */
/* Platform initialization and locale setup                  */
/*------------------------------------------------------------*/

#include <tvision/internal/platform.h>
#include <tvision/internal/conctl.h>
#include <tvision/ttext.h>
#include <locale.h>
#include <wchar.h>
#include <wctype.h>
#include <stdlib.h>

/* ---- Character width / toLower operations ---- */

static int locale_initialized = 0;

static void ensure_locale(void)
{
    if (!locale_initialized)
    {
#ifdef _WIN32
        setlocale(LC_ALL, ".utf8");
#else
        setlocale(LC_ALL, "");
#endif
        locale_initialized = 1;
    }
}

static int unix_char_width(uint32_t wc)
{
#ifndef _WIN32
    return wcwidth((wchar_t)wc);
#else
    (void)wc;
    return 1;
#endif
}

#if defined(__linux__) && !defined(_WIN32)
static int linux_console_char_width(uint32_t wc)
{
    return 1 +
        (wc >= 0x1100 &&
         (wc <= 0x115f ||
          wc == 0x2329 || wc == 0x232a ||
          (wc >= 0x2e80 && wc <= 0xa4cf &&
           wc != 0x303f) ||
          (wc >= 0xac00 && wc <= 0xd7a3) ||
          (wc >= 0xf900 && wc <= 0xfaff) ||
          (wc >= 0xfe10 && wc <= 0xfe19) ||
          (wc >= 0xfe30 && wc <= 0xfe6f) ||
          (wc >= 0xff00 && wc <= 0xff60) ||
          (wc >= 0xffe0 && wc <= 0xffe6) ||
          (wc >= 0x20000 && wc <= 0x2fffd) ||
          (wc >= 0x30000 && wc <= 0x3fffd)));
}
#endif

static uint32_t platform_char_to_lower(uint32_t ch)
{
    if (sizeof(uint32_t) > sizeof(wchar_t) && ch > (uint32_t)WCHAR_MAX)
        return ch;
    return (uint32_t)towlower((wchar_t)ch);
}

static int init_char_width(uint32_t wc)
{
    ensure_locale();

    /* After first call, replace with the proper implementation */
#if defined(__linux__) && !defined(_WIN32)
    {
        ConsoleCtl *con = tv_conctl_get_instance();
        if (con && tv_conctl_is_linux_console(con))
        {
            tv_platform_char_ops.charWidth = linux_console_char_width;
            return linux_console_char_width(wc);
        }
    }
#endif
    tv_platform_char_ops.charWidth = unix_char_width;
    return unix_char_width(wc);
}

static uint32_t init_char_to_lower(uint32_t ch)
{
    ensure_locale();
    tv_platform_char_ops.charToLower = platform_char_to_lower;
    return platform_char_to_lower(ch);
}

/* Initialize the global platform char ops with lazy-init wrappers.
 * tv_platform_char_ops is defined in ttext.c with defaults;
 * we overwrite it here at startup via this init function. */
void tv_platform_char_ops_init(void)
{
    tv_platform_char_ops.charWidth = init_char_width;
    tv_platform_char_ops.charToLower = init_char_to_lower;
}
