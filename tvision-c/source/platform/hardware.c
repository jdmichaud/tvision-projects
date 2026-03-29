/*------------------------------------------------------------*/
/* filename - hardware.c                                     */
/*                                                           */
/* Hardware detection and THardwareInfo-equivalent functions  */
/*------------------------------------------------------------*/

#include <tvision/tv.h>
#include <tvision/internal/dispbuff.h>
#include <tvision/internal/events.h>
#include <stdlib.h>
#include <string.h>

#ifndef _WIN32
#include <time.h>
#endif

/* Global display buffer instance */
static DisplayBuffer g_displayBuf;
static EventWaiter g_eventWaiter;
static Boolean g_initialized = False;
static Boolean g_alwaysFlush = False;

/* Event queue (mirrors THardwareInfo::eventQ) */
enum { eventQSize = 8 };
/* TODO: eventQ/eventCount will be used when event queue is fully wired */
static TEvent eventQ[eventQSize] __attribute__((unused));
static size_t eventCount __attribute__((unused)) = 0;

static void hw_ensure_init(void)
{
    if (!g_initialized)
    {
        tv_dispbuf_init(&g_displayBuf);
        tv_event_waiter_init(&g_eventWaiter);
        g_initialized = True;

        {
            const char *env = getenv("TVISION_MAX_FPS");
            int fps = env ? atoi(env) : 0;
            g_alwaysFlush = (fps < 0) ? True : False;
        }
    }
}

/* Tick count in milliseconds */
uint64_t tv_get_tick_count_ms(void)
{
#ifndef _WIN32
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (uint64_t)ts.tv_sec * 1000 + (uint64_t)ts.tv_nsec / 1000000;
#else
    return 0;
#endif
}
