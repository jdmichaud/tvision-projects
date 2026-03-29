/*------------------------------------------------------------*/
/* filename - sigwinch.c                                     */
/*                                                           */
/* SIGWINCH handler for terminal resize detection            */
/*------------------------------------------------------------*/

#ifndef _WIN32

#include <tvision/tv.h>
#include <tvision/internal/events.h>
#include <signal.h>
#include <stdlib.h>
#include <string.h>

static WakeUpEventSource *sigwinch_wakeup = NULL;

static Boolean sigwinch_emit_event(void *args, TEvent *ev)
{
    (void)args;
    ev->what = evCommand;
    ev->message.command = cmScreenChanged;
    return True;
}

static void sigwinch_handler(int sig)
{
    (void)sig;
    if (sigwinch_wakeup)
        tv_wakeup_signal(sigwinch_wakeup);
}

WakeUpEventSource *tv_sigwinch_create(void)
{
    struct sigaction sa, oldSa;
    int fds[2];

    if (sigwinch_wakeup)
        return sigwinch_wakeup;

    memset(&sa, 0, sizeof(sa));
    sa.sa_handler = sigwinch_handler;
    sa.sa_flags = SA_RESTART;
    sigfillset(&sa.sa_mask);

    if (sigaction(SIGWINCH, &sa, &oldSa) == -1)
        return NULL;

    if (!tv_sys_manual_event_create(fds))
    {
        sigaction(SIGWINCH, &oldSa, NULL);
        return NULL;
    }

    sigwinch_wakeup = (WakeUpEventSource *)malloc(sizeof(WakeUpEventSource));
    if (!sigwinch_wakeup)
    {
        sigaction(SIGWINCH, &oldSa, NULL);
        return NULL;
    }

    tv_wakeup_init(sigwinch_wakeup, fds, sigwinch_emit_event, NULL);
    return sigwinch_wakeup;
}

void tv_sigwinch_destroy(void)
{
    if (sigwinch_wakeup)
    {
        struct sigaction sa;
        memset(&sa, 0, sizeof(sa));
        sa.sa_handler = SIG_DFL;
        sigaction(SIGWINCH, &sa, NULL);

        tv_sys_manual_event_destroy(&sigwinch_wakeup->sys);
        free(sigwinch_wakeup);
        sigwinch_wakeup = NULL;
    }
}

#endif /* !_WIN32 */
