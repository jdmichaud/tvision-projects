/*------------------------------------------------------------*/
/* filename -       tscreen.c                                 */
/*                                                            */
/* function(s)                                                */
/*                  TScreen member functions                  */
/*------------------------------------------------------------*/

#include <tvision/tv.h>
#include <tvision/internal/terminal.h>
#include <stdlib.h>
#include <string.h>

/* TScreen global variables */
ushort tscreen_startup_mode   = 0xFFFF;
ushort tscreen_startup_cursor = 0;
ushort tscreen_screen_mode    = 0;
ushort tscreen_screen_width   = 0;
ushort tscreen_screen_height  = 0;
Boolean tscreen_hi_res_screen = False;
Boolean tscreen_check_snow    = True;
TScreenCell *tscreen_screen_buffer = NULL;
ushort tscreen_cursor_lines   = 0;
Boolean tscreen_clear_on_suspend = True;

void tscreen_init(void)
{
    /* Initialize the terminal backend (raw mode, alt screen, etc.) */
    tv_terminal_init();

    /* Default to 80x25 if not set by platform backend */
    if (tscreen_screen_width == 0)
        tscreen_screen_width = 80;
    if (tscreen_screen_height == 0)
        tscreen_screen_height = 25;

    tscreen_screen_mode = smCO80;

    /* Allocate screen buffer */
    if (tscreen_screen_buffer == NULL) {
        size_t sz = (size_t)tscreen_screen_width * tscreen_screen_height;
        tscreen_screen_buffer = (TScreenCell *)malloc(sz * sizeof(TScreenCell));
        if (tscreen_screen_buffer)
            memset(tscreen_screen_buffer, 0, sz * sizeof(TScreenCell));
    }

    tscreen_hi_res_screen = (tscreen_screen_height > 25) ? True : False;
}

void tscreen_destroy(void)
{
    tv_terminal_destroy();
    if (tscreen_screen_buffer) {
        free(tscreen_screen_buffer);
        tscreen_screen_buffer = NULL;
    }
}

void tscreen_resume(void)
{
    tv_terminal_resume();
}

void tscreen_suspend(void)
{
    tv_terminal_suspend();
}

void tscreen_set_crt_data(void)
{
    /* Update cached values from actual screen state */
    tscreen_hi_res_screen = (tscreen_screen_height > 25) ? True : False;
}

void tscreen_clear_screen(void)
{
    if (tscreen_screen_buffer) {
        size_t sz = (size_t)tscreen_screen_width * tscreen_screen_height;
        memset(tscreen_screen_buffer, 0, sz * sizeof(TScreenCell));
    }
}

void tscreen_flush_screen(void)
{
    tv_terminal_flush_screen();
}

void tscreen_set_video_mode(ushort mode)
{
    if (mode != smUpdate) {
        tscreen_screen_mode = tscreen_fix_crt_mode(mode);
    } else {
        /* smUpdate: the terminal was resized. The pending dimensions are
         * stored in terminal.c. Apply them now and reallocate the buffer.
         * This is the ONLY place where dimensions + buffer are updated
         * together, preventing buffer overflow from size/buffer mismatch. */
        extern ushort g_pending_width, g_pending_height;
        if (g_pending_width > 0 && g_pending_height > 0) {
            tscreen_screen_width = g_pending_width;
            tscreen_screen_height = g_pending_height;
            g_pending_width = 0;
            g_pending_height = 0;
        }
        free(tscreen_screen_buffer);
        tscreen_screen_buffer = NULL;
        {
            size_t sz = (size_t)tscreen_screen_width * tscreen_screen_height;
            if (sz > 0) {
                tscreen_screen_buffer = (TScreenCell *)malloc(sz * sizeof(TScreenCell));
                if (tscreen_screen_buffer)
                    memset(tscreen_screen_buffer, 0, sz * sizeof(TScreenCell));
            }
        }
    }
    tscreen_set_crt_data();
}

ushort tscreen_fix_crt_mode(ushort mode)
{
    return mode;
}
