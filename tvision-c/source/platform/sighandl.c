#include <tvision/internal/sighandl.h>

#ifndef _WIN32

#include <stdlib.h>
#include <string.h>

const int tv_handled_signals[TV_HANDLED_SIGNAL_COUNT] =
    { SIGINT, SIGQUIT, SIGILL, SIGABRT, SIGFPE, SIGSEGV, SIGTERM, SIGTSTP };

/* Internal state */

typedef struct HandlerInfo {
    struct sigaction action;
    volatile sig_atomic_t running;
} HandlerInfo;

static volatile SignalHandlerCallback tv_signal_callback = NULL;
static HandlerInfo handler_infos[TV_HANDLED_SIGNAL_COUNT];

/* Forward declarations */
static void handle_signal(int signo, siginfo_t *info, void *context);

/* Helper: make the default sigaction (SIG_DFL) */
static struct sigaction make_default_action(void)
{
    struct sigaction sa;
    memset(&sa, 0, sizeof(sa));
    sa.sa_handler = SIG_DFL;
    return sa;
}

/* Helper: make our handler sigaction */
static struct sigaction make_handler_action(void)
{
    struct sigaction sa;
    memset(&sa, 0, sizeof(sa));
    sa.sa_flags = SA_SIGINFO | SA_RESTART;
    sa.sa_sigaction = &handle_signal;
    return sa;
}

/* Helper: compare two sigaction structs for equality */
static Boolean sigaction_equal(const struct sigaction *a, const struct sigaction *b)
{
    int knownFlags =
        SA_NOCLDSTOP | SA_NOCLDWAIT | SA_SIGINFO | SA_ONSTACK | SA_RESTART |
        SA_NODEFER | SA_RESETHAND;
    if ((a->sa_flags & knownFlags) != (b->sa_flags & knownFlags))
        return False;
    if (a->sa_flags & SA_SIGINFO)
        return a->sa_sigaction == b->sa_sigaction ? True : False;
    else
        return a->sa_handler == b->sa_handler ? True : False;
}

/* Map signal number to index */
static HandlerInfo *get_handler_info(int signo)
{
    switch (signo)
    {
        case SIGINT:    return &handler_infos[TV_SIG_INT];
        case SIGQUIT:   return &handler_infos[TV_SIG_QUIT];
        case SIGILL:    return &handler_infos[TV_SIG_ILL];
        case SIGABRT:   return &handler_infos[TV_SIG_ABRT];
        case SIGFPE:    return &handler_infos[TV_SIG_FPE];
        case SIGSEGV:   return &handler_infos[TV_SIG_SEGV];
        case SIGTERM:   return &handler_infos[TV_SIG_TERM];
        case SIGTSTP:   return &handler_infos[TV_SIG_TSTP];
        default:        abort();
    }
    return NULL; /* unreachable */
}

static int is_custom_handler_fn(void (*handler)(int))
{
    return (void *)handler != (void *)SIG_DFL
        && (void *)handler != (void *)SIG_IGN;
}

static int is_custom_sigaction_fn(void (*handler)(int, siginfo_t *, void *))
{
    return (void *)handler != (void *)SIG_DFL
        && (void *)handler != (void *)SIG_IGN;
}

static int invoke_default(int signo, siginfo_t *info)
{
    /* In some cases the signal will be raised again after leaving the handler. */
    if ((signo == SIGILL || signo == SIGFPE || signo == SIGSEGV) && info->si_code > 0)
        return 1;
    /* Otherwise, raise the signal manually. */
    {
        sigset_t mask, oldMask;
        sigemptyset(&mask);
        sigaddset(&mask, signo);
        sigprocmask(SIG_UNBLOCK, &mask, &oldMask);
        raise(signo);
        sigprocmask(SIG_SETMASK, &oldMask, NULL);
    }
    return 0;
}

static int invoke_handler_or_default(int signo, const struct sigaction *action,
                                     siginfo_t *info, void *context)
{
    /* If the handler is a custom one, invoke it directly. */
    if ((action->sa_flags & SA_SIGINFO) && is_custom_sigaction_fn(action->sa_sigaction))
        action->sa_sigaction(signo, info, context);
    else if (!(action->sa_flags & SA_SIGINFO) && is_custom_handler_fn(action->sa_handler))
        action->sa_handler(signo);
    else
        /* Run default handler by re-raising the signal. */
        return invoke_default(signo, info);
    return 0;
}

static void handle_signal(int signo, siginfo_t *info, void *context)
{
    HandlerInfo *hi = get_handler_info(signo);
    struct sigaction currentAction;
    SignalHandlerCallback cb;

    memset(&currentAction, 0, sizeof(currentAction));
    cb = tv_signal_callback;

    if (cb != NULL && hi->running == 0)
    {
        struct sigaction nextAction;
        hi->running = 1;
        nextAction = hi->action;
        sigaction(signo, NULL, &currentAction);
        cb(True);
        sigaction(signo, &nextAction, NULL);
        if (invoke_handler_or_default(signo, &nextAction, info, context))
            return;
        cb(False);
        sigaction(signo, &currentAction, NULL);
        hi->running = 0;
    }
    else
    {
        /* Just invoke the default handler. */
        struct sigaction sa = make_default_action();
        sigaction(signo, &sa, &currentAction);
        if (invoke_default(signo, info))
            return;
        sigaction(signo, &currentAction, NULL);
    }
}

void tv_signal_handler_enable(SignalHandlerCallback cb)
{
    if (tv_signal_callback == NULL)
    {
        int i;
        struct sigaction sa = make_handler_action();
        for (i = 0; i < TV_HANDLED_SIGNAL_COUNT; ++i)
        {
            HandlerInfo *hi = get_handler_info(tv_handled_signals[i]);
            sigaction(tv_handled_signals[i], &sa, &hi->action);
        }
        tv_signal_callback = cb;
    }
}

void tv_signal_handler_disable(void)
{
    if (tv_signal_callback != NULL)
    {
        int i;
        tv_signal_callback = NULL;
        for (i = 0; i < TV_HANDLED_SIGNAL_COUNT; ++i)
        {
            int signo = tv_handled_signals[i];
            HandlerInfo *hi = get_handler_info(signo);
            struct sigaction sa;
            memset(&sa, 0, sizeof(sa));
            sigaction(signo, NULL, &sa);
            /* Restore the previous handler only if ours is still installed. */
            {
                struct sigaction our_action = make_handler_action();
                if (sigaction_equal(&sa, &our_action))
                    sigaction(signo, &hi->action, NULL);
            }
            hi->action = make_default_action();
        }
    }
}

#endif /* !_WIN32 */
