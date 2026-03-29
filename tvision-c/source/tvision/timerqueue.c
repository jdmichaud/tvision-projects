#include <tvision/system.h>
#include <stdlib.h>
#include <string.h>

struct TTimer {
    TTimePoint expiresAt;
    int32_t period;
    TTimer *next;
    void *collectId;
};

void ttimerqueue_init(TTimerQueue *q, TTimePoint (*getTimeMs)(void))
{
    q->getTimeMs = getTimeMs;
    q->first = NULL;
}

void ttimerqueue_destroy(TTimerQueue *q)
{
    TTimer *timer = q->first;
    while (timer != NULL)
    {
        TTimer *next = timer->next;
        free(timer);
        timer = next;
    }
    q->first = NULL;
}

TTimerId ttimerqueue_set_timer(TTimerQueue *q, uint32_t timeoutMs, int32_t periodMs)
{
    TTimer *timer = (TTimer *) malloc(sizeof(TTimer));
    memset(timer, 0, sizeof(TTimer));
    timer->expiresAt = q->getTimeMs() + timeoutMs;
    timer->period = periodMs;

    TTimer **p = &q->first;
    while (*p != NULL)
        p = &(*p)->next;
    *p = timer;

    return timer;
}

void ttimerqueue_kill_timer(TTimerQueue *q, TTimerId id)
{
    TTimer **p = &q->first;
    TTimer *timer = (TTimer *) id;
    while (*p != NULL)
    {
        if (*p == timer)
        {
            *p = timer->next;
            free(timer);
            break;
        }
        p = &(*p)->next;
    }
}

static TTimePoint calcNextExpiresAt(TTimePoint expiresAt, TTimePoint now, int32_t period)
/* Pre: expiresAt <= now && period > 0. */
{
    return (1 + (now - expiresAt + (uint32_t)period) / (uint32_t)period)
           * (uint32_t)period + expiresAt - (uint32_t)period;
}

void ttimerqueue_collect_expired(TTimerQueue *q, void (*func)(TTimerId, void *), void *args)
{
    if (q->first == NULL)
        return;

    /* Given that the timer list may be mutated while we process expired timers,
     * we iterate it from the beginning every time. In order to know which
     * timers have already been processed, we mark them with a 'collectId'
     * which identifies the current invocation of 'ttimerqueue_collect_expired'. */
    void *collectId = &collectId;
    TTimePoint now = q->getTimeMs();
    while (True)
    {
        TTimer **p = &q->first;
        while (*p != NULL && ((*p)->collectId != NULL || now < (*p)->expiresAt))
            p = &(*p)->next;
        if (*p == NULL)
            break;

        TTimerId id = *p;
        if ((*p)->period >= 0)
        {
            (*p)->collectId = collectId;
            if ((*p)->period > 0)
                (*p)->expiresAt = calcNextExpiresAt((*p)->expiresAt, now, (*p)->period);
        }
        else /* One-shot timer */
        {
            TTimer *next = (*p)->next;
            free(*p);
            *p = next;
        }

        func(id, args); /* May mutate the timer list. */
    }

    {
        TTimer *timer = q->first;
        while (timer != NULL)
        {
            if (timer->collectId == collectId)
                timer->collectId = NULL;
            timer = timer->next;
        }
    }
}

int32_t ttimerqueue_time_until_next(TTimerQueue *q)
{
    if (q->first == NULL)
        return -1;
    TTimePoint now = q->getTimeMs();
    uint32_t maxValue = (uint32_t)(-1) >> 1;
    int32_t timeout = (int32_t)maxValue;
    TTimer *timer = q->first;
    do
    {
        if (timer->expiresAt <= now)
        {
            timeout = 0;
            break;
        }
        {
            uint32_t diff = (uint32_t)(timer->expiresAt - now);
            uint32_t aTimeout = diff < maxValue ? diff : maxValue;
            if ((int32_t)aTimeout < timeout)
                timeout = (int32_t)aTimeout;
        }
        timer = timer->next;
    }
    while (timer != NULL);
    return timeout;
}
