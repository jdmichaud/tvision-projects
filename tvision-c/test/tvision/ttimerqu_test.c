#include <tvision/system.h>
#include "test.h"

static TTimePoint currentTime;
static int currentTimeRequests;
static TTimePoint mockCurrentTime(void)
{
    ++currentTimeRequests;
    return currentTime;
}

static int timeouts;
static void handleTimeout(TTimerId id, void *args)
{
    (void)id;
    (void)args;
    ++timeouts;
}

TEST(TTimerQueue, EmptyQueueShouldReturnNoExpiredTimers)
{
    currentTime = 0;
    TTimerQueue timerQueue;
    ttimerqueue_init(&timerQueue, mockCurrentTime);

    int32_t nextTimeout = ttimerqueue_time_until_next(&timerQueue);
    EXPECT_EQ(nextTimeout, -1);

    timeouts = 0;
    ttimerqueue_collect_expired(&timerQueue, handleTimeout, NULL);
    EXPECT_EQ(timeouts, 0);

    ttimerqueue_destroy(&timerQueue);
}

TEST(TTimerQueue, ShouldCollectExpiredTimers)
{
    currentTime = 0;
    TTimerQueue timerQueue;
    ttimerqueue_init(&timerQueue, mockCurrentTime);

    ttimerqueue_set_timer(&timerQueue, 1000, -1);

    currentTime = 1000;
    timeouts = 0;
    ttimerqueue_collect_expired(&timerQueue, handleTimeout, NULL);
    EXPECT_EQ(timeouts, 1);

    ttimerqueue_destroy(&timerQueue);
}

TEST(TTimerQueue, ShouldMeasureNextTimeoutProperly)
{
    currentTime = 0;
    TTimerQueue timerQueue;
    ttimerqueue_init(&timerQueue, mockCurrentTime);

    ttimerqueue_set_timer(&timerQueue, 1000, -1);

    currentTime = 1;
    {
        int32_t nextTimeout = ttimerqueue_time_until_next(&timerQueue);
        EXPECT_EQ(nextTimeout, 999);
    }

    currentTime = 1001;
    {
        int32_t nextTimeout = ttimerqueue_time_until_next(&timerQueue);
        EXPECT_EQ(nextTimeout, 0);
    }

    ttimerqueue_destroy(&timerQueue);
}

TEST(TTimerQueue, ShouldUnqueueSingleShotTimer)
{
    currentTime = 0;
    TTimerQueue timerQueue;
    ttimerqueue_init(&timerQueue, mockCurrentTime);

    ttimerqueue_set_timer(&timerQueue, 1000, -1);

    currentTime = 1000;
    timeouts = 0;
    ttimerqueue_collect_expired(&timerQueue, handleTimeout, NULL);

    {
        int32_t nextTimeout = ttimerqueue_time_until_next(&timerQueue);
        EXPECT_EQ(nextTimeout, -1);
    }

    ttimerqueue_destroy(&timerQueue);
}

TEST(TTimerQueue, ShouldRequeuePeriodicTimer)
{
    currentTime = 0;
    TTimerQueue timerQueue;
    ttimerqueue_init(&timerQueue, mockCurrentTime);

    ttimerqueue_set_timer(&timerQueue, 1000, 500);

    {
        int32_t nextTimeout = ttimerqueue_time_until_next(&timerQueue);
        EXPECT_EQ(nextTimeout, 1000);
    }

    currentTime = 1000;
    timeouts = 0;
    ttimerqueue_collect_expired(&timerQueue, handleTimeout, NULL);
    EXPECT_EQ(timeouts, 1);

    timeouts = 0;
    ttimerqueue_collect_expired(&timerQueue, handleTimeout, NULL);
    EXPECT_EQ(timeouts, 0);

    {
        int32_t nextTimeout = ttimerqueue_time_until_next(&timerQueue);
        EXPECT_EQ(nextTimeout, 500);
    }

    currentTime = 1500;
    timeouts = 0;
    ttimerqueue_collect_expired(&timerQueue, handleTimeout, NULL);
    EXPECT_EQ(timeouts, 1);

    ttimerqueue_destroy(&timerQueue);
}

TEST(TTimerQueue, ShouldCollectOnlyExpiredTimeouts)
{
    currentTime = 0;
    TTimerQueue timerQueue;
    ttimerqueue_init(&timerQueue, mockCurrentTime);

    ttimerqueue_set_timer(&timerQueue, 1500, -1);
    ttimerqueue_set_timer(&timerQueue, 1000, -1);

    currentTime = 1000;
    timeouts = 0;
    ttimerqueue_collect_expired(&timerQueue, handleTimeout, NULL);
    EXPECT_EQ(timeouts, 1);

    {
        int32_t nextTimeout = ttimerqueue_time_until_next(&timerQueue);
        EXPECT_EQ(nextTimeout, 500);
    }

    ttimerqueue_destroy(&timerQueue);
}

TEST(TTimerQueue, ShouldMeasureNextTimeoutProperlyWithSeveralTimers)
{
    currentTime = 0;
    TTimerQueue timerQueue;
    ttimerqueue_init(&timerQueue, mockCurrentTime);

    ttimerqueue_set_timer(&timerQueue, 1500, -1);
    ttimerqueue_set_timer(&timerQueue, 1000, -1);

    currentTime = 1;
    {
        int32_t nextTimeout = ttimerqueue_time_until_next(&timerQueue);
        EXPECT_EQ(nextTimeout, 999);
    }

    ttimerqueue_destroy(&timerQueue);
}

TEST(TTimerQueue, ShouldCollectSeveralExpiredTimers)
{
    currentTime = 0;
    TTimerQueue timerQueue;
    ttimerqueue_init(&timerQueue, mockCurrentTime);

    ttimerqueue_set_timer(&timerQueue, 1500, -1);
    ttimerqueue_set_timer(&timerQueue, 1000, -1);

    currentTime = 1500;
    timeouts = 0;
    ttimerqueue_collect_expired(&timerQueue, handleTimeout, NULL);
    EXPECT_EQ(timeouts, 2);

    ttimerqueue_destroy(&timerQueue);
}

TEST(TTimerQueue, ShouldRemoveTimer)
{
    currentTime = 0;
    TTimerQueue timerQueue;
    ttimerqueue_init(&timerQueue, mockCurrentTime);

    ttimerqueue_set_timer(&timerQueue, 1500, -1);
    TTimerId id2 = ttimerqueue_set_timer(&timerQueue, 1000, -1);

    ttimerqueue_kill_timer(&timerQueue, id2);

    currentTime = 1;
    {
        int32_t nextTimeout = ttimerqueue_time_until_next(&timerQueue);
        EXPECT_EQ(nextTimeout, 1499);
    }

    ttimerqueue_destroy(&timerQueue);
}

TEST(TTimerQueue, RemovingInvalidTimersShouldNotProduceErrors)
{
    currentTime = 0;
    TTimerQueue timerQueue;
    ttimerqueue_init(&timerQueue, mockCurrentTime);

    ttimerqueue_set_timer(&timerQueue, 1500, -1);
    TTimerId id2 = ttimerqueue_set_timer(&timerQueue, 1000, -1);

    ttimerqueue_kill_timer(&timerQueue, id2);
    ttimerqueue_kill_timer(&timerQueue, id2);
    ttimerqueue_kill_timer(&timerQueue, NULL);
    ttimerqueue_kill_timer(&timerQueue, (TTimerId)3);

    currentTime = 1;
    {
        int32_t nextTimeout = ttimerqueue_time_until_next(&timerQueue);
        EXPECT_EQ(nextTimeout, 1499);
    }

    ttimerqueue_destroy(&timerQueue);
}

TEST(TTimerQueue, ShouldHandleZeroTimedTimersProperly)
{
    currentTime = 0;
    TTimerQueue timerQueue;
    ttimerqueue_init(&timerQueue, mockCurrentTime);

    ttimerqueue_set_timer(&timerQueue, 0, 0);
    ttimerqueue_set_timer(&timerQueue, 0, 0);
    ttimerqueue_set_timer(&timerQueue, 0, 0);

    timeouts = 0;
    ttimerqueue_collect_expired(&timerQueue, handleTimeout, NULL);
    EXPECT_EQ(timeouts, 3);

    timeouts = 0;
    ttimerqueue_collect_expired(&timerQueue, handleTimeout, NULL);
    EXPECT_EQ(timeouts, 3);

    ttimerqueue_destroy(&timerQueue);
}

static void nestedHandleTimeout(TTimerId id, void *args)
{
    (void)id;
    ++timeouts;
    currentTime = 1500;
    ttimerqueue_collect_expired((TTimerQueue *)args, handleTimeout, NULL);
}

TEST(TTimerQueue, ShouldNotCollectTimeoutsWithNestedInvocation)
{
    currentTime = 0;
    TTimerQueue timerQueue;
    ttimerqueue_init(&timerQueue, mockCurrentTime);

    ttimerqueue_set_timer(&timerQueue, 0, 0);
    ttimerqueue_set_timer(&timerQueue, 1000, 500);

    currentTime = 1000;
    timeouts = 0;
    ttimerqueue_collect_expired(&timerQueue, nestedHandleTimeout, &timerQueue);
    EXPECT_EQ(timeouts, 2);

    ttimerqueue_destroy(&timerQueue);
}

TEST(TTimerQueue, ShouldNotRequestCurrentTimeIfThereAreNoTimers)
{
    currentTimeRequests = 0;

    TTimerQueue timerQueue;
    ttimerqueue_init(&timerQueue, mockCurrentTime);
    ttimerqueue_collect_expired(&timerQueue, handleTimeout, NULL);

    EXPECT_EQ(currentTimeRequests, 0);

    ttimerqueue_destroy(&timerQueue);
}
