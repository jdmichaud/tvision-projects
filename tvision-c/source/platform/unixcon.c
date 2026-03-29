/*------------------------------------------------------------*/
/* filename - unixcon.c                                      */
/*                                                           */
/* Unix console adapter                                      */
/*------------------------------------------------------------*/

#ifndef _WIN32

#include <tvision/tv.h>
#include <tvision/internal/conctl.h>
#include <tvision/internal/events.h>
#include <stdlib.h>
#include <string.h>

/* Unix console is a wrapper that combines display + input + sigwinch.
 * In the C99 version, this is simplified to just initialization stubs
 * since the full platform architecture uses a simpler model.
 */

void tv_unixcon_init(void)
{
    /* Initialization handled by platform.c */
}

void tv_unixcon_destroy(void)
{
    /* Cleanup handled by platform.c */
}

#endif /* !_WIN32 */
