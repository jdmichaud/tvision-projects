/*------------------------------------------------------------*/
/* filename - mutex.c                                        */
/*                                                           */
/* Mutex wrapper - simplified for single-threaded C99        */
/*------------------------------------------------------------*/

#include <tvision/ttypes.h>

/* In the C99 version, we don't use atomic/threaded mutexes.
 * The original C++ version uses a signal-safe spin lock.
 * For the simplified C99 version, these are no-ops since
 * we run in a single thread. */

void tv_mutex_acquire(void)
{
    /* No-op in single-threaded C99 */
}

void tv_mutex_release(void)
{
    /* No-op in single-threaded C99 */
}
