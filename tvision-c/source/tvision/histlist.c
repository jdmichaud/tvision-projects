/*------------------------------------------------------------*/
/* filename - histlist.c                                      */
/*                                                            */
/* function(s)                                                */
/*          history_init                                       */
/*          history_done                                       */
/*          history_count                                      */
/*          history_add                                        */
/*          history_str                                        */
/*          history_clear                                      */
/*------------------------------------------------------------*/

#include <tvision/tv.h>
#include <stdlib.h>
#include <string.h>

/*
 * History list implementation.
 * The history block is a flat buffer containing variable-length records:
 *   struct { uchar id; uchar len; char str[]; }
 * where len is the total record size (id + len + strlen(str) + 1).
 */

typedef struct HistRec {
    uchar id;
    uchar len; /* total record length = strlen(str) + 3 */
    char str[1];
} HistRec;

static ushort historySize = 1024;
static uchar curId;
static HistRec *curRec;
static HistRec *historyBlock;
static HistRec *lastRec;

static HistRec *hist_advance(HistRec *ptr, size_t s)
{
    return (HistRec *)((char *)ptr + s);
}

static HistRec *hist_backup(HistRec *ptr, size_t s)
{
    return (HistRec *)((char *)ptr - s);
}

static HistRec *hist_next(HistRec *ptr)
{
    return hist_advance(ptr, ptr->len);
}

static void startId(uchar id)
{
    curId = id;
    curRec = historyBlock;
}

static void advanceStringPointer(void)
{
    curRec = hist_next(curRec);
    while (curRec < lastRec && curRec->id != curId)
        curRec = hist_next(curRec);
    if (curRec >= lastRec)
        curRec = NULL;
}

static void deleteString(void)
{
    size_t len = curRec->len;
    HistRec *n = hist_next(curRec);
    memcpy(curRec, n, (size_t)((char *)lastRec - (char *)n));
    lastRec = hist_backup(lastRec, len);
}

static void insertString(uchar id, const char *str)
{
    size_t slen = strlen(str);
    ushort len = (ushort)(slen + 3);
    while (len > historySize - (ushort)((char *)lastRec - (char *)historyBlock))
    {
        ushort firstLen = historyBlock->len;
        HistRec *dst = historyBlock;
        HistRec *src = hist_next(historyBlock);
        memcpy(dst, src, (size_t)((char *)lastRec - (char *)src));
        lastRec = hist_backup(lastRec, firstLen);
    }
    /* Construct the record in place */
    lastRec->id = id;
    lastRec->len = (uchar)len;
    memcpy(lastRec->str, str, slen);
    lastRec->str[slen] = '\0';
    lastRec = hist_next(lastRec);
}

void history_init(void)
{
    historyBlock = (HistRec *)calloc(historySize, 1);
    history_clear();
}

void history_done(void)
{
    free(historyBlock);
    historyBlock = NULL;
    lastRec = NULL;
}

ushort history_count(uchar id)
{
    startId(id);
    ushort count = 0;
    advanceStringPointer();
    while (curRec != NULL)
    {
        count++;
        advanceStringPointer();
    }
    return count;
}

void history_add(uchar id, const char *str)
{
    if (str == NULL || str[0] == '\0')
        return;
    startId(id);
    advanceStringPointer();
    while (curRec != NULL)
    {
        if (strcmp(str, curRec->str) == 0)
            deleteString();
        advanceStringPointer();
    }
    insertString(id, str);
}

const char *history_str(uchar id, int index)
{
    startId(id);
    for (int i = 0; i <= index; i++)
        advanceStringPointer();
    if (curRec != NULL)
        return curRec->str;
    else
        return NULL;
}

void history_clear(void)
{
    if (historyBlock == NULL)
        return;
    /* Insert an empty sentinel record */
    historyBlock->id = 0;
    historyBlock->len = 3;
    historyBlock->str[0] = '\0';
    lastRec = hist_next(historyBlock);
}
