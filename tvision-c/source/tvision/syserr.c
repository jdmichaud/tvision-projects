/*------------------------------------------------------------*/
/* filename - syserr.c                                       */
/*                                                           */
/* function(s)                                               */
/*          TSystemError member functions                     */
/*------------------------------------------------------------*/

#include <tvision/tv.h>

Boolean tsyserr_ctrl_break_hit = False;

void tsyserr_init(void)
{
    tsyserr_resume();
}

void tsyserr_destroy(void)
{
    tsyserr_suspend();
}

void tsyserr_resume(void)
{
    /* In the C99 flat-model version, ctrl-break handling is a no-op.
     * The signal handler module (sighandl.c) handles signals. */
}

void tsyserr_suspend(void)
{
    /* No-op */
}
