#include <tvision/internal/sighandl.h>

#ifdef __linux__

#include "test.h"

#include <sys/wait.h>
#include <sys/mman.h>
#include <stdlib.h>

typedef struct Counters {
    size_t handlerInvocations;
    size_t callbackEnterInvocations;
    size_t callbackExitInvocations;
    size_t wrapperInvocations;
} Counters;

/* Counters stored in shared memory so child processes can update them. */
static Counters *counters = NULL;

static void setup_counters(void)
{
    counters = (Counters *) mmap(NULL, sizeof(Counters),
        PROT_READ | PROT_WRITE, MAP_SHARED | MAP_ANONYMOUS, -1, 0);
    ASSERT_NE(counters, NULL);
    memset(counters, 0, sizeof(Counters));
}

static void teardown_counters(void)
{
    if (counters != NULL)
    {
        int ret = munmap(counters, sizeof(Counters));
        EXPECT_NE(ret, -1);
        counters = NULL;
    }
    tv_signal_handler_disable();
    {
        int i;
        for (i = 0; i < TV_HANDLED_SIGNAL_COUNT; ++i)
            signal(tv_handled_signals[i], SIG_DFL);
    }
}

static int signalKillsSubprocess(int signo)
{
    pid_t pid = fork();
    if (pid == 0)
    {
        raise(signo);
        _exit(0);
    }
    else if (pid > 0)
    {
        int status;
        while (waitpid(pid, &status, 0) != pid)
            ;
        if (WIFSIGNALED(status))
            return WTERMSIG(status) == signo;
        return 0;
    }
    return 0;
}

static void signalHandlerThatDoesNotKillTheProcess(int signo)
{
    (void)signo;
    ++counters->handlerInvocations;
}

static void extendedSignalHandlerThatDoesNotKillTheProcess(int signo, siginfo_t *info, void *context)
{
    (void)signo;
    (void)info;
    (void)context;
    ++counters->handlerInvocations;
}

static void signalCallbackThatTemporarilyDisablesSignalHandler(Boolean enter)
{
    /* Disable and re-enable SignalHandler because this is also what is done in
     * practice by Platform::signalCallback. */
    if (enter)
    {
        ++counters->callbackEnterInvocations;
        tv_signal_handler_disable();
    }
    else
    {
        ++counters->callbackExitInvocations;
        tv_signal_handler_enable(signalCallbackThatTemporarilyDisablesSignalHandler);
    }
}

static void signalCallbackThatAborts(Boolean enter)
{
    if (enter)
    {
        ++counters->callbackEnterInvocations;
        abort();
    }
    else
        ++counters->callbackExitInvocations;
}

static void signalCallbackThatSegfaults(Boolean enter)
{
    if (enter)
    {
        ++counters->callbackEnterInvocations;
        *(volatile int *)0 = 0;
    }
    else
        ++counters->callbackExitInvocations;
}

static void installSignalHandler(int signo, void (*handler)(int))
{
    void (*ret)(int) = signal(signo, handler);
    EXPECT_TRUE(ret != SIG_ERR);
}

static void installExtendedSignalHandler(int signo, void (*handler)(int, siginfo_t *, void *))
{
    struct sigaction sa;
    int ret;
    memset(&sa, 0, sizeof(sa));
    sa.sa_flags = SA_SIGINFO;
    sa.sa_sigaction = handler;
    ret = sigaction(signo, &sa, NULL);
    EXPECT_NE(ret, -1);
}

static struct sigaction wrappedSa;

static void signalWrapper(int signo, siginfo_t *info, void *context)
{
    ++counters->wrapperInvocations;
    if (wrappedSa.sa_flags & SA_SIGINFO)
        wrappedSa.sa_sigaction(signo, info, context);
    else
        wrappedSa.sa_handler(signo);
}

static void installSignalWrapper(int signo)
{
    struct sigaction sa;
    int ret;
    memset(&sa, 0, sizeof(sa));
    sa.sa_flags = SA_SIGINFO;
    sa.sa_sigaction = &signalWrapper;
    ret = sigaction(signo, &sa, &wrappedSa);
    EXPECT_NE(ret, -1);
}

TEST(SignalHandler, ShouldOnlyInvokeCallbackOnEnterWhenSignalKillsTheProcess)
{
    setup_counters();
    tv_signal_handler_enable(signalCallbackThatTemporarilyDisablesSignalHandler);
    ASSERT_TRUE(signalKillsSubprocess(SIGINT));
    ASSERT_EQ(counters->callbackEnterInvocations, 1);
    ASSERT_EQ(counters->callbackExitInvocations, 0);
    teardown_counters();
}

TEST(SignalHandler, ShouldInvokeCallbackOnEnterAndExitWhenSignalIsIgnored)
{
    int i;
    setup_counters();
    installSignalHandler(SIGINT, SIG_IGN);
    tv_signal_handler_enable(signalCallbackThatTemporarilyDisablesSignalHandler);
    for (i = 1; i <= 2; ++i)
    {
        ASSERT_NE(raise(SIGINT), -1);
        ASSERT_EQ(counters->callbackEnterInvocations, (size_t)i);
        ASSERT_EQ(counters->callbackExitInvocations, (size_t)i);
    }
    teardown_counters();
}

TEST(SignalHandler, ShouldFallBackToDefaultHandlerWhenCallbackAborts)
{
    setup_counters();
    installSignalHandler(SIGABRT, signalHandlerThatDoesNotKillTheProcess);
    tv_signal_handler_enable(signalCallbackThatAborts);
    ASSERT_TRUE(signalKillsSubprocess(SIGABRT));
    ASSERT_EQ(counters->handlerInvocations, 0);
    ASSERT_EQ(counters->callbackEnterInvocations, 1);
    ASSERT_EQ(counters->callbackExitInvocations, 0);
    teardown_counters();
}

TEST(SignalHandler, ShouldFallBackToDefaultHandlerWhenCallbackSegfaults)
{
    setup_counters();
    installSignalHandler(SIGSEGV, signalHandlerThatDoesNotKillTheProcess);
    tv_signal_handler_enable(signalCallbackThatSegfaults);
    ASSERT_TRUE(signalKillsSubprocess(SIGSEGV));
    ASSERT_EQ(counters->handlerInvocations, 0);
    ASSERT_EQ(counters->callbackEnterInvocations, 1);
    ASSERT_EQ(counters->callbackExitInvocations, 0);
    teardown_counters();
}

TEST(SignalHandler, ShouldInvokeAPreviouslyInstalledHandler)
{
    int i;
    setup_counters();
    installSignalHandler(SIGINT, signalHandlerThatDoesNotKillTheProcess);
    tv_signal_handler_enable(signalCallbackThatTemporarilyDisablesSignalHandler);
    for (i = 1; i <= 2; ++i)
    {
        ASSERT_NE(raise(SIGINT), -1);
        ASSERT_EQ(counters->handlerInvocations, (size_t)i);
        ASSERT_EQ(counters->callbackEnterInvocations, (size_t)i);
        ASSERT_EQ(counters->callbackExitInvocations, (size_t)i);
    }
    teardown_counters();
}

TEST(SignalHandler, ShouldInvokeAPreviouslyInstalledExtendedHandler)
{
    int i;
    setup_counters();
    installExtendedSignalHandler(SIGINT, extendedSignalHandlerThatDoesNotKillTheProcess);
    tv_signal_handler_enable(signalCallbackThatTemporarilyDisablesSignalHandler);
    for (i = 1; i <= 2; ++i)
    {
        ASSERT_NE(raise(SIGINT), -1);
        ASSERT_EQ(counters->handlerInvocations, (size_t)i);
        ASSERT_EQ(counters->callbackEnterInvocations, (size_t)i);
        ASSERT_EQ(counters->callbackExitInvocations, (size_t)i);
    }
    teardown_counters();
}

TEST(SignalHandler, ShouldPreserveACustomHandlerInstalledBetweenEnableAndDisable)
{
    int i;
    setup_counters();
    tv_signal_handler_enable(signalCallbackThatTemporarilyDisablesSignalHandler);
    installSignalHandler(SIGINT, signalHandlerThatDoesNotKillTheProcess);
    tv_signal_handler_disable();
    for (i = 1; i <= 2; ++i)
    {
        ASSERT_NE(raise(SIGINT), -1);
        ASSERT_EQ(counters->handlerInvocations, (size_t)i);
        ASSERT_EQ(counters->callbackEnterInvocations, 0);
        ASSERT_EQ(counters->callbackExitInvocations, 0);
    }
    teardown_counters();
}

TEST(SignalHandler, ShouldPreserveAPreviouslyInstalledHandlerInstalledAfterEnable)
{
    int i;
    setup_counters();
    installSignalHandler(SIGINT, signalHandlerThatDoesNotKillTheProcess);
    tv_signal_handler_enable(signalCallbackThatTemporarilyDisablesSignalHandler);
    installSignalWrapper(SIGINT);
    for (i = 1; i <= 2; ++i)
    {
        ASSERT_NE(raise(SIGINT), -1);
        ASSERT_EQ(counters->handlerInvocations, (size_t)i);
        ASSERT_EQ(counters->callbackEnterInvocations, (size_t)i);
        ASSERT_EQ(counters->callbackExitInvocations, (size_t)i);
        ASSERT_EQ(counters->wrapperInvocations, (size_t)i);
    }
    teardown_counters();
}

TEST(SignalHandler, ShouldNotInvokeHandlerOrCallbackIfWrapperInstalledBetweenEnableAndDisable)
{
    setup_counters();
    installSignalHandler(SIGINT, signalHandlerThatDoesNotKillTheProcess);
    tv_signal_handler_enable(signalCallbackThatTemporarilyDisablesSignalHandler);
    installSignalWrapper(SIGINT);
    tv_signal_handler_disable();
    ASSERT_TRUE(signalKillsSubprocess(SIGINT));
    ASSERT_EQ(counters->handlerInvocations, 0);
    ASSERT_EQ(counters->callbackEnterInvocations, 0);
    ASSERT_EQ(counters->callbackExitInvocations, 0);
    ASSERT_EQ(counters->wrapperInvocations, 1);
    teardown_counters();
}

#endif /* __linux__ */
