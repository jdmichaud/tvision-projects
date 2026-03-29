/*------------------------------------------------------------*/
/* filename -       tsortcol.c                                */
/*                                                            */
/* function(s)                                                */
/*                  TSortedCollection member functions        */
/*------------------------------------------------------------*/

#include <tvision/tv.h>
#include <stdlib.h>
#include <string.h>

/* Default vtable for TSortedCollection */
static void tsorted_free_item(TCollection *self, void *item)
{
    (void)self;
    free(item);
}

static void *tsorted_key_of(TSortedCollection *self, void *item)
{
    (void)self;
    return item;
}

static int tsorted_compare(TSortedCollection *self, void *key1, void *key2)
{
    (void)self;
    if (key1 < key2) return -1;
    if (key1 > key2) return 1;
    return 0;
}

const TCollectionVTable tsortedcollection_default_vtable = {
    tsorted_free_item,
    tsorted_key_of,
    tsorted_compare
};

void tsortedcollection_init(TSortedCollection *self, ccIndex aLimit, ccIndex aDelta)
{
    tcollection_init(&self->base, aLimit, aDelta);
    self->base.vtable = &tsortedcollection_default_vtable;
    self->duplicates = False;
}

void tsortedcollection_destroy(TSortedCollection *self)
{
    tcollection_destroy(&self->base);
}

void *tsortedcollection_key_of(TSortedCollection *self, void *item)
{
    if (self->base.vtable && self->base.vtable->keyOf)
        return self->base.vtable->keyOf(self, item);
    return item;
}

Boolean tsortedcollection_search(TSortedCollection *self, void *key, ccIndex *index)
{
    ccIndex l = 0;
    ccIndex h = self->base.count - 1;
    Boolean res = False;

    while (l <= h)
    {
        ccIndex i = (l + h) >> 1;
        ccIndex c = self->base.vtable->compare(self,
                        tsortedcollection_key_of(self, self->base.items[i]),
                        key);
        if (c < 0)
            l = i + 1;
        else
        {
            h = i - 1;
            if (c == 0)
            {
                res = True;
                if (!self->duplicates)
                    l = i;
            }
        }
    }
    *index = l;
    return res;
}

ccIndex tsortedcollection_insert(TSortedCollection *self, void *item)
{
    ccIndex i;
    if (tsortedcollection_search(self, tsortedcollection_key_of(self, item), &i) == 0
        || self->duplicates)
    {
        tcollection_at_insert(&self->base, i, item);
    }
    return i;
}

ccIndex tsortedcollection_index_of(TSortedCollection *self, void *item)
{
    ccIndex i;

    if (tsortedcollection_search(self, tsortedcollection_key_of(self, item), &i) == 0)
        return ccNotFound;
    else
    {
        if (self->duplicates)
        {
            while (i < self->base.count && item != self->base.items[i])
                i++;
        }
        if (i < self->base.count)
            return i;
        else
            return ccNotFound;
    }
}
