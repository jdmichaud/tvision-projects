#ifndef TVISION_SYSTEM_H
#define TVISION_SYSTEM_H

#include <tvision/ttypes.h>

/* TTimerQueue */
typedef uint64_t TTimePoint;

typedef struct TTimer TTimer;

typedef struct TTimerQueue {
    TTimePoint (*getTimeMs)(void);
    TTimer *first;
} TTimerQueue;

void ttimerqueue_init(TTimerQueue *q, TTimePoint (*getTimeMs)(void));
void ttimerqueue_destroy(TTimerQueue *q);
TTimerId ttimerqueue_set_timer(TTimerQueue *q, uint32_t timeoutMs, int32_t periodMs);
void ttimerqueue_kill_timer(TTimerQueue *q, TTimerId id);
void ttimerqueue_collect_expired(TTimerQueue *q, void (*func)(TTimerId, void *), void *args);
int32_t ttimerqueue_time_until_next(TTimerQueue *q);

#endif /* TVISION_SYSTEM_H */
