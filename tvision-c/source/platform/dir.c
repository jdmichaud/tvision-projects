/*------------------------------------------------------------*/
/* filename - dir.c                                          */
/*                                                           */
/* Directory operations - stub                               */
/*------------------------------------------------------------*/

#include <tvision/ttypes.h>

/* Directory operations are not needed for basic TV functionality.
 * Stubs provided for link compatibility. */

int tv_getcurdir(int drive, char *directory)
{
    (void)drive;
    if (directory) directory[0] = '\0';
    return 0;
}
