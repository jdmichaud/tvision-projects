#ifndef TVISION_SIGHANDL_H
#define TVISION_SIGHANDL_H

#include <tvision/ttypes.h>

#ifndef _WIN32
#include <signal.h>

typedef void (*SignalHandlerCallback)(Boolean enter);

enum {
    TV_SIG_INT = 0, TV_SIG_QUIT, TV_SIG_ILL, TV_SIG_ABRT,
    TV_SIG_FPE, TV_SIG_SEGV, TV_SIG_TERM, TV_SIG_TSTP,
    TV_HANDLED_SIGNAL_COUNT
};

extern const int tv_handled_signals[TV_HANDLED_SIGNAL_COUNT];

void tv_signal_handler_enable(SignalHandlerCallback cb);
void tv_signal_handler_disable(void);

#endif /* !_WIN32 */

#endif /* TVISION_SIGHANDL_H */
