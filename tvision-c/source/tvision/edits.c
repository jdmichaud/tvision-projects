/*------------------------------------------------------------*/
/* filename -       edits.c                                   */
/*                                                            */
/* function(s)                                                */
/*            Low-level editor buffer operations               */
/*            (from edits.cpp)                                */
/*------------------------------------------------------------*/

#include <tvision/editors.h>
#include <tvision/ttext.h>
#include <string.h>
#include <ctype.h>

/*
 * NOTE: The core buffer operations (bufChar, bufPtr, lineEnd,
 * lineStart, nextChar, prevChar, countLines, formatLine)
 * are already implemented in teditor.c.
 *
 * This file provides the scan/iScan functions and the
 * countLines extern "C" equivalent for C code that needs them.
 */

/* Search failed sentinel */
enum { sfSearchFailed_c = 0xFFFFFFFFU };

/* countLines - count line breaks in buffer */
int edits_count_lines(const char *buf, uint count)
{
    int lines = 0;
    for (uint i = 0; i < count; ++i)
        if (buf[i] == '\r') {
            ++lines;
            if (i + 1 < count && buf[i + 1] == '\n')
                ++i;
        } else if (buf[i] == '\n')
            ++lines;
    return lines;
}

/* scan - case sensitive text search */
uint edits_scan(const char *block, uint size, const char *str)
{
    uint len = (uint)strlen(str);
    if (len == 0)
        return sfSearchFailed_c;
    for (uint i = 0; i < size; i++) {
        uint j = i, k = 0;
        while (j < size && block[j++] == str[k])
            if (++k == len)
                return i;
    }
    return sfSearchFailed_c;
}

/* iScan - case insensitive text search */
uint edits_iscan(const char *block, uint size, const char *str)
{
    uint len = (uint)strlen(str);
    if (len == 0)
        return sfSearchFailed_c;
    for (uint i = 0; i < size; i++) {
        uint j = i, k = 0;
        while (j < size && toupper((unsigned char)block[j++]) == toupper((unsigned char)str[k]))
            if (++k == len)
                return i;
    }
    return sfSearchFailed_c;
}
