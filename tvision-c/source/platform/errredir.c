/*------------------------------------------------------------*/
/* filename - errredir.c                                     */
/*                                                           */
/* Error redirection - stub                                  */
/*------------------------------------------------------------*/

#include <tvision/ttypes.h>

/* In the C99 version, stderr redirection is not implemented.
 * The full version would redirect stderr to a pipe buffer
 * so text doesn't mess up the alternate screen buffer. */

void tv_stderr_redirect_init(void)
{
    /* Stub - no redirection */
}

void tv_stderr_redirect_destroy(void)
{
    /* Stub */
}
