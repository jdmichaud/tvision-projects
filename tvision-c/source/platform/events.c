/*------------------------------------------------------------*/
/* filename - events.c                                       */
/*                                                           */
/* Platform event queue, polling, manual events              */
/*------------------------------------------------------------*/

#include <tvision/internal/events.h>
#include <stdlib.h>
#include <string.h>

#ifndef _WIN32
#include <unistd.h>
#include <fcntl.h>
#include <sys/ioctl.h>
#include <sys/select.h>
#endif

/* ---- SysManualEvent ---- */

#ifndef _WIN32

Boolean tv_sys_manual_event_create(int fds[2])
{
    if (pipe(fds) != -1)
    {
        fcntl(fds[0], F_SETFD, FD_CLOEXEC);
        fcntl(fds[1], F_SETFD, FD_CLOEXEC);
        return True;
    }
    return False;
}

void tv_sys_manual_event_init(SysManualEvent *ev, int fds[2])
{
    ev->fds[0] = fds[0];
    ev->fds[1] = fds[1];
}

void tv_sys_manual_event_destroy(SysManualEvent *ev)
{
    if (ev->fds[0] >= 0) close(ev->fds[0]);
    if (ev->fds[1] >= 0) close(ev->fds[1]);
    ev->fds[0] = -1;
    ev->fds[1] = -1;
}

void tv_sys_manual_event_signal(SysManualEvent *ev)
{
    char c = 0;
    while (write(ev->fds[1], &c, 1) == 0)
        ;
}

void tv_sys_manual_event_clear(SysManualEvent *ev)
{
    char c;
    while (read(ev->fds[0], &c, sizeof(char)) == 0)
        ;
}

#endif /* _WIN32 */

/* ---- EventSource ---- */

static Boolean event_source_has_pending_default(EventSource *self)
{
    (void)self;
    return False;
}

static Boolean event_source_get_event_default(EventSource *self, TEvent *ev)
{
    (void)self; (void)ev;
    return False;
}

void tv_event_source_init(EventSource *src, SysHandle handle)
{
    src->handle = handle;
    src->hasPendingEvents = event_source_has_pending_default;
    src->getEvent = event_source_get_event_default;
}

/* ---- WakeUpEventSource ---- */

void tv_wakeup_init(WakeUpEventSource *ws, int fds[2],
                    Boolean (*callback)(void *args, TEvent *ev),
                    void *callbackArgs)
{
    tv_event_source_init(&ws->base, fds[0]);
    tv_sys_manual_event_init(&ws->sys, fds);
    ws->base.getEvent = tv_wakeup_get_event;
    ws->callback = callback;
    ws->callbackArgs = callbackArgs;
    ws->signaled = False;
}

void tv_wakeup_signal(WakeUpEventSource *ws)
{
    if (!ws->signaled)
    {
        ws->signaled = True;
        tv_sys_manual_event_signal(&ws->sys);
    }
}

Boolean tv_wakeup_clear(WakeUpEventSource *ws)
{
    if (ws->signaled)
    {
        tv_sys_manual_event_clear(&ws->sys);
        ws->signaled = False;
        return True;
    }
    return False;
}

Boolean tv_wakeup_get_event(EventSource *self, TEvent *ev)
{
    WakeUpEventSource *ws = (WakeUpEventSource *)self;
    if (tv_wakeup_clear(ws))
    {
        if (ws->callback)
            return ws->callback(ws->callbackArgs, ev);
        ev->what = evNothing;
        return True;
    }
    return False;
}

/* ---- PollData ---- */

void tv_polldata_init(PollData *pd)
{
    memset(pd, 0, sizeof(*pd));
}

void tv_polldata_destroy(PollData *pd)
{
    free(pd->handles);
    free(pd->states);
    pd->handles = NULL;
    pd->states = NULL;
    pd->count = 0;
    pd->capacity = 0;
}

void tv_polldata_push_back(PollData *pd, SysHandle h)
{
    if (pd->count >= pd->capacity)
    {
        size_t newCap = pd->capacity ? pd->capacity * 2 : 8;
        pd->handles = (SysHandle *)realloc(pd->handles, newCap * sizeof(SysHandle));
        pd->states = (PollState *)realloc(pd->states, newCap * sizeof(PollState));
        pd->capacity = newCap;
    }
    pd->handles[pd->count] = h;
    pd->states[pd->count] = psNothing;
    pd->count++;
}

void tv_polldata_erase(PollData *pd, size_t i)
{
    if (i < pd->count)
    {
        size_t j;
        for (j = i; j + 1 < pd->count; ++j)
        {
            pd->handles[j] = pd->handles[j + 1];
            pd->states[j] = pd->states[j + 1];
        }
        pd->count--;
    }
}

/* ---- Platform poll ---- */

#ifndef _WIN32

static Boolean fd_empty(int fd)
{
    int nbytes;
    return (ioctl(fd, FIONREAD, &nbytes) == -1 || !nbytes) ? True : False;
}

static void poll_handles(PollData *pd, int ms)
{
    fd_set readFds;
    int maxFd = -1;
    size_t i;

    FD_ZERO(&readFds);
    for (i = 0; i < pd->count; ++i)
    {
        if (pd->handles[i] < FD_SETSIZE)
        {
            FD_SET(pd->handles[i], &readFds);
            if (pd->handles[i] > maxFd)
                maxFd = pd->handles[i];
        }
    }

    if (maxFd >= 0)
    {
        struct timeval timeout;
        timeout.tv_sec = 0;
        timeout.tv_usec = ms * 1000;
        if (select(maxFd + 1, &readFds, NULL, NULL,
                   (ms < 0 ? NULL : &timeout)) >= 0)
        {
            for (i = 0; i < pd->count; ++i)
            {
                if (pd->handles[i] < FD_SETSIZE &&
                    FD_ISSET(pd->handles[i], &readFds))
                {
                    if (fd_empty(pd->handles[i]))
                        pd->states[i] = psDisconnect;
                    else
                        pd->states[i] = psReady;
                }
            }
        }
    }
}

#endif /* _WIN32 */

/* ---- EventWaiter ---- */

void tv_event_waiter_init(EventWaiter *ew)
{
    int fds[2];
    memset(ew, 0, sizeof(*ew));
    tv_polldata_init(&ew->pd);

#ifndef _WIN32
    if (tv_sys_manual_event_create(fds))
    {
        ew->wakeUp = (WakeUpEventSource *)malloc(sizeof(WakeUpEventSource));
        if (ew->wakeUp)
        {
            tv_wakeup_init(ew->wakeUp, fds, NULL, NULL);
            tv_event_waiter_add_source(ew, &ew->wakeUp->base);
        }
    }
#endif
}

void tv_event_waiter_destroy(EventWaiter *ew)
{
    if (ew->wakeUp)
    {
        tv_sys_manual_event_destroy(&ew->wakeUp->sys);
        free(ew->wakeUp);
    }
    free(ew->sources);
    tv_polldata_destroy(&ew->pd);
    memset(ew, 0, sizeof(*ew));
}

void tv_event_waiter_add_source(EventWaiter *ew, EventSource *src)
{
    if (ew->sourceCount >= ew->sourceCapacity)
    {
        size_t newCap = ew->sourceCapacity ? ew->sourceCapacity * 2 : 8;
        ew->sources = (EventSource **)realloc(ew->sources, newCap * sizeof(EventSource *));
        ew->sourceCapacity = newCap;
    }
    ew->sources[ew->sourceCount++] = src;
    tv_polldata_push_back(&ew->pd, src->handle);
}

void tv_event_waiter_remove_source(EventWaiter *ew, EventSource *src)
{
    size_t i;
    for (i = 0; i < ew->sourceCount; ++i)
    {
        if (ew->sources[i] == src)
        {
            size_t j;
            for (j = i; j + 1 < ew->sourceCount; ++j)
                ew->sources[j] = ew->sources[j + 1];
            ew->sourceCount--;
            tv_polldata_erase(&ew->pd, i);
            break;
        }
    }
}

static void event_waiter_poll_sources(EventWaiter *ew, int timeoutMs)
{
    Boolean hasEvents = False;
    size_t i;

    for (i = 0; i < ew->pd.count; ++i)
    {
        ew->pd.states[i] = ew->sources[i]->hasPendingEvents(ew->sources[i])
                               ? psReady : psNothing;
        if (ew->pd.states[i] == psReady)
            hasEvents = True;
    }

    if (!hasEvents)
    {
#ifndef _WIN32
        poll_handles(&ew->pd, timeoutMs);
#else
        (void)timeoutMs;
#endif
        for (i = 0; i < ew->pd.count; ++i)
        {
            if (ew->pd.states[i] == psDisconnect)
            {
                size_t j;
                for (j = i; j + 1 < ew->sourceCount; ++j)
                    ew->sources[j] = ew->sources[j + 1];
                ew->sourceCount--;
                tv_polldata_erase(&ew->pd, i);
                i--;
            }
        }
    }
}

static Boolean event_waiter_has_ready_event(EventWaiter *ew)
{
    size_t i;
    if (!ew->readyEventPresent)
    {
        for (i = 0; i < ew->pd.count; ++i)
        {
            if (ew->pd.states[i] == psReady)
            {
                ew->pd.states[i] = psNothing;
                memset(&ew->readyEvent, 0, sizeof(ew->readyEvent));
                if (ew->sources[i]->getEvent(ew->sources[i], &ew->readyEvent))
                {
                    ew->readyEventPresent = True;
                    break;
                }
            }
        }
    }
    return ew->readyEventPresent;
}

Boolean tv_event_waiter_get_event(EventWaiter *ew, TEvent *ev)
{
    if (event_waiter_has_ready_event(ew) ||
        (event_waiter_poll_sources(ew, 0), event_waiter_has_ready_event(ew)))
    {
        *ev = ew->readyEvent;
        ew->readyEventPresent = False;
        return True;
    }
    return False;
}

void tv_event_waiter_wait_for_events(EventWaiter *ew, int ms)
{
    while (!event_waiter_has_ready_event(ew))
    {
        event_waiter_poll_sources(ew, ms);
        if (ms >= 0)
            break; /* Don't loop forever for timed waits */
    }
}

void tv_event_waiter_interrupt(EventWaiter *ew)
{
    if (ew->wakeUp)
        tv_wakeup_signal(ew->wakeUp);
}
