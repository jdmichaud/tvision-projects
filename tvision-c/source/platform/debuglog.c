#include <tvision/internal/debuglog.h>
#include <unistd.h>

FILE *tv_debug_log = NULL;

void tv_debug_log_open(void)
{
    if (!tv_debug_log)
        tv_debug_log = fopen("/tmp/tvkeys.log", "w");
    if (tv_debug_log)
    {
        fprintf(tv_debug_log, "--- tvision-c debug log (pid %d) ---\n", (int)getpid());
        fflush(tv_debug_log);
    }
}

void tv_debug_log_close(void)
{
    if (tv_debug_log)
    {
        fprintf(tv_debug_log, "--- end ---\n");
        fflush(tv_debug_log);
        fclose(tv_debug_log);
        tv_debug_log = NULL;
    }
}
