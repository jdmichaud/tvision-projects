#ifndef TVISION_DEBUGLOG_H
#define TVISION_DEBUGLOG_H

#include <stdio.h>

/* Debug log for key events and menu execution.
 * Writes to /tmp/tvkeys.log when enabled.
 * Call tv_debug_log_open() at init, tv_debug_log_close() at shutdown. */

extern FILE *tv_debug_log;

void tv_debug_log_open(void);
void tv_debug_log_close(void);

/* Convenience macro: only logs if the debug log is open */
#define TV_LOG(...) do { if (tv_debug_log) { fprintf(tv_debug_log, __VA_ARGS__); fflush(tv_debug_log); } } while(0)

#endif /* TVISION_DEBUGLOG_H */
