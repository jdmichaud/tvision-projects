/*------------------------------------------------------------*/
/* filename -       tstrlist.c                                */
/*                                                            */
/* function(s)                                                */
/*            TStrListMaker member functions                  */
/*            TStringList member functions                    */
/*------------------------------------------------------------*/

#include <tvision/collections.h>
#include <tvision/ttypes.h>
#include <stdlib.h>
#include <string.h>

#define MAXKEYS 16

void tstrlistmaker_init(TStrListMaker *self, ushort aStrSize, ushort aIndexSize)
{
    self->strPos = 0;
    self->strSize = aStrSize;
    self->strings = (char *)malloc(aStrSize);
    self->indexPos = 0;
    self->indexSize = aIndexSize;
    self->index = (TStrIndexRec *)malloc(aIndexSize * sizeof(TStrIndexRec));
    self->cur.count = 0;
    self->cur.key = 0;
    self->cur.offset = 0;

    if (self->strings)
        memset(self->strings, 0, aStrSize);
}

void tstrlistmaker_destroy(TStrListMaker *self)
{
    free(self->strings);
    free(self->index);
    self->strings = NULL;
    self->index = NULL;
}

static void tstrlistmaker_close_current(TStrListMaker *self)
{
    if (self->cur.count != 0) {
        if (self->indexPos < self->indexSize) {
            self->index[self->indexPos] = self->cur;
            self->indexPos++;
        }
        self->cur.count = 0;
    }
}

void tstrlistmaker_put(TStrListMaker *self, ushort key, const char *str)
{
    if (self->cur.count == MAXKEYS || key != self->cur.key + self->cur.count)
        tstrlistmaker_close_current(self);

    if (self->cur.count == 0) {
        self->cur.key = key;
        self->cur.offset = self->strPos;
    }

    int len = (int)strlen(str);
    if (self->strPos + len + 1 <= self->strSize) {
        self->strings[self->strPos] = (char)len;
        memcpy(self->strings + self->strPos + 1, str, (size_t)len);
        self->strPos += (ushort)(len + 1);
    }
    self->cur.count++;
}

/* TStringList - reads string list data */

void tstringlist_init(TStringList *self)
{
    self->index = NULL;
    self->indexSize = 0;
    self->basePos = 0;
}

void tstringlist_destroy(TStringList *self)
{
    free(self->index);
    self->index = NULL;
    self->indexSize = 0;
}

void tstringlist_get(TStringList *self, char *dest, ushort key)
{
    *dest = '\0';
    if (self->indexSize == 0 || self->index == NULL)
        return;

    TStrIndexRec *cur = self->index;
    int idx = 0;
    while (cur->key + cur->count - 1 < key && idx < self->indexSize) {
        cur++;
        idx++;
    }
    if (idx >= self->indexSize || cur->key + cur->count - 1 < key || cur->key > key) {
        *dest = '\0';
        return;
    }

    /* In full version, would seek to basePos + cur->offset in stream
       and read count strings. Stub returns empty. */
}
