/*------------------------------------------------------------*/
/* filename - winwidth.c                                     */
/*                                                           */
/* Windows character width - stub                            */
/*------------------------------------------------------------*/

#include <tvision/ttypes.h>

#ifdef _WIN32

/* Windows-specific character width calculation is not needed
 * in the Unix-focused C99 port. */

int tv_win_width(uint32_t wc)
{
    (void)wc;
    return 1;
}

#endif /* _WIN32 */
