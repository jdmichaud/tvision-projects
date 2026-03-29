/*------------------------------------------------------------*/
/* filename -       hardwrvr.c                                */
/*                                                            */
/* function(s)                                                */
/*   Hardware-related global variables and stubs              */
/*------------------------------------------------------------*/

#include <tvision/tv.h>
#include <time.h>
#include <stdlib.h>

/* The C99 version doesn't use THardwareInfo as a class.
 * Instead, these are simple stub functions for the platform-independent layer.
 * The actual platform backends (ncurses, etc.) are handled elsewhere.
 */

static uint32_t hardwrvr_get_tick_count_ms(void)
{
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (uint32_t)(ts.tv_sec * 1000 + ts.tv_nsec / 1000000);
}

uint32_t tv_get_tick_count(void)
{
    /* Convert ms to ~18.2 Hz ticks (divide by 55) */
    return hardwrvr_get_tick_count_ms() / 55;
}
