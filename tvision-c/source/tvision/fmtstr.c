/*------------------------------------------------------------*/
/* filename - fmtstr.c                                       */
/*                                                           */
/* function(s)                                               */
/*            tv_format_str / tv_vformat_str                  */
/*------------------------------------------------------------*/

#include <tvision/ttypes.h>
#include <stdio.h>
#include <stdarg.h>
#include <stdlib.h>

char *tv_vformat_str(const char *fmt, va_list ap)
{
    va_list ap2;
    int n;
    char *buf;

    va_copy(ap2, ap);
    n = vsnprintf(NULL, 0, fmt, ap2);
    va_end(ap2);

    if (n < 0)
        return NULL;

    buf = (char *)malloc((size_t)n + 1);
    if (buf)
        vsprintf(buf, fmt, ap);

    return buf;
}

char *tv_format_str(const char *fmt, ...)
{
    va_list ap;
    char *ret;

    va_start(ap, fmt);
    ret = tv_vformat_str(fmt, ap);
    va_end(ap);

    return ret;
}
