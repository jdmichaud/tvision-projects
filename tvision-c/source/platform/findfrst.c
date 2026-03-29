/*------------------------------------------------------------*/
/* filename - findfrst.c                                     */
/*                                                           */
/* Find first/next - stub for DOS-compatible file search     */
/*------------------------------------------------------------*/

#include <tvision/ttypes.h>

/* The findfirst/findnext interface is for DOS-style file searching.
 * Not needed for basic TV functionality. Stubs for link compatibility. */

int tv_findfirst(const char *pathname, void *ffblk, int attrib)
{
    (void)pathname; (void)ffblk; (void)attrib;
    return -1; /* Not found */
}

int tv_findnext(void *ffblk)
{
    (void)ffblk;
    return -1; /* Not found */
}
