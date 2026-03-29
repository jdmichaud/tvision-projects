/*------------------------------------------------------------*/
/* filename - misc.c                                         */
/*                                                           */
/* function(s)                                               */
/*          message -- sends a message to an object          */
/*          lowMemory, strnzcpy, strnzcat                    */
/*------------------------------------------------------------*/

#include <tvision/tv.h>
#include <stddef.h>
#include <string.h>

Boolean tv_low_memory(void)
{
    /* In the C99 version, we don't have a safety pool mechanism */
    return False;
}

size_t tv_strnzcpy(char *dst, TStringView src, size_t dstSize)
{
    if (dstSize != 0)
    {
        size_t copyLen = src.len;
        if (copyLen > dstSize - 1)
            copyLen = dstSize - 1;
        memcpy(dst, src.str, copyLen);
        dst[copyLen] = '\0';
        return copyLen;
    }
    return 0;
}

size_t tv_strnzcat(char *dst, TStringView src, size_t dstSize)
{
    if (dstSize != 0)
    {
        size_t dstLen = strlen(dst);
        size_t copyLen = src.len;
        if (dstLen >= dstSize - 1)
            return dstLen;
        if (copyLen > dstSize - 1 - dstLen)
            copyLen = dstSize - 1 - dstLen;
        memcpy(&dst[dstLen], src.str, copyLen);
        dst[dstLen + copyLen] = '\0';
        return dstLen + copyLen;
    }
    return 0;
}
