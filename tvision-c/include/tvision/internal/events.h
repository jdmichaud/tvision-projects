#ifndef TVISION_INTERNAL_EVENTS_H
#define TVISION_INTERNAL_EVENTS_H

#include <tvision/ttypes.h>
#include <tvision/events.h>

#ifndef _WIN32
typedef int SysHandle;
#endif

/* Poll states */
typedef enum {
    psNothing = 0,
    psReady,
    psDisconnect
} PollState;

/* SysManualEvent - pipe-based manual event */
typedef struct SysManualEvent {
#ifndef _WIN32
    int fds[2];
#endif
} SysManualEvent;

Boolean tv_sys_manual_event_create(int fds[2]);
void tv_sys_manual_event_init(SysManualEvent *ev, int fds[2]);
void tv_sys_manual_event_destroy(SysManualEvent *ev);
void tv_sys_manual_event_signal(SysManualEvent *ev);
void tv_sys_manual_event_clear(SysManualEvent *ev);

/* EventSource - abstract event source */
typedef struct EventSource {
    SysHandle handle;
    Boolean (*hasPendingEvents)(struct EventSource *self);
    Boolean (*getEvent)(struct EventSource *self, TEvent *ev);
} EventSource;

void tv_event_source_init(EventSource *src, SysHandle handle);

/* WakeUpEventSource - signal-based wakeup event */
typedef struct WakeUpEventSource {
    EventSource base;
    SysManualEvent sys;
    Boolean (*callback)(void *args, TEvent *ev);
    void *callbackArgs;
    volatile Boolean signaled;
} WakeUpEventSource;

void tv_wakeup_init(WakeUpEventSource *ws, int fds[2],
                    Boolean (*callback)(void *args, TEvent *ev),
                    void *callbackArgs);
void tv_wakeup_signal(WakeUpEventSource *ws);
Boolean tv_wakeup_clear(WakeUpEventSource *ws);
Boolean tv_wakeup_get_event(EventSource *self, TEvent *ev);

/* PollData - dynamic array of handles + states */
typedef struct PollData {
    SysHandle *handles;
    PollState *states;
    size_t count;
    size_t capacity;
} PollData;

void tv_polldata_init(PollData *pd);
void tv_polldata_destroy(PollData *pd);
void tv_polldata_push_back(PollData *pd, SysHandle h);
void tv_polldata_erase(PollData *pd, size_t i);

/* EventWaiter - waits for events from multiple sources */
typedef struct EventWaiter {
    EventSource **sources;
    size_t sourceCount;
    size_t sourceCapacity;
    PollData pd;
    WakeUpEventSource *wakeUp;
    TEvent readyEvent;
    Boolean readyEventPresent;
} EventWaiter;

void tv_event_waiter_init(EventWaiter *ew);
void tv_event_waiter_destroy(EventWaiter *ew);
void tv_event_waiter_add_source(EventWaiter *ew, EventSource *src);
void tv_event_waiter_remove_source(EventWaiter *ew, EventSource *src);
Boolean tv_event_waiter_get_event(EventWaiter *ew, TEvent *ev);
void tv_event_waiter_wait_for_events(EventWaiter *ew, int ms);
void tv_event_waiter_interrupt(EventWaiter *ew);

#endif /* TVISION_INTERNAL_EVENTS_H */
