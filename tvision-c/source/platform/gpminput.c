/*------------------------------------------------------------*/
/* filename - gpminput.c                                     */
/*                                                           */
/* GPM mouse input - stub (requires libgpm)                  */
/*------------------------------------------------------------*/

#include <tvision/ttypes.h>

/* GPM (General Purpose Mouse) support is optional.
 * Only available on Linux console with libgpm installed.
 * This stub provides empty functions when GPM is not available. */

#ifndef HAVE_GPM

void *tv_gpm_create(void)
{
    return NULL;
}

void tv_gpm_destroy(void *gpm)
{
    (void)gpm;
}

#endif /* !HAVE_GPM */
