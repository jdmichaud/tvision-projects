/*-------------------------------------------------------*/
/*   Datacoll.c: TDataCollection implementation (C99)    */
/*-------------------------------------------------------*/

#include <string.h>
#include <stdlib.h>
#include <strings.h>

#include "datacoll.h"

TDataCollection *tdatacollection_init(TDataCollection *self, short aLimit, short aDelta,
                                      int anItemSize, KeyTypes aKeyType)
{
    if (!self) return NULL;
    memset(self, 0, sizeof(*self));
    /* TODO: tstringcollection_init(&self->base, aLimit, aDelta); */
    self->itemSize = (unsigned int)anItemSize;
    self->keyType = aKeyType;
    (void)aLimit;
    (void)aDelta;
    return self;
}

int tdatacollection_compare(TDataCollection *self, void *key1, void *key2)
{
    if (self->keyType == stringKey)
        return strcasecmp((const char *)key1, (const char *)key2);
    else {
        if (!key1 || !key2 || *(int32_t *)key1 < *(int32_t *)key2)
            return -1;
        else if (*(int32_t *)key1 == *(int32_t *)key2)
            return 0;
        else
            return 1;
    }
}

void tdatacollection_error(TDataCollection *self, int code)
{
    self->status = code;
}

void tdatacollection_free_item(TDataCollection *self, void *item)
{
    (void)self;
    free(item);
}
