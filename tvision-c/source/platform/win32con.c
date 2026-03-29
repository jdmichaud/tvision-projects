/*------------------------------------------------------------*/
/* filename - win32con.c                                     */
/*                                                           */
/* Windows console - stub (not supported in C99 port)        */
/*------------------------------------------------------------*/

#include <tvision/ttypes.h>

#ifdef _WIN32

/* Windows console support is not implemented in the C99 port.
 * The C99 version targets Unix/ncurses only. */

void tv_win32con_init(void)   { /* stub */ }
void tv_win32con_destroy(void) { /* stub */ }

#endif /* _WIN32 */
