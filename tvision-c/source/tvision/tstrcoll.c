/*------------------------------------------------------------*/
/* filename -       tstrcoll.c                                */
/*                                                            */
/* function(s)                                                */
/*                  TStringCollection member functions        */
/*------------------------------------------------------------*/

#include <tvision/tv.h>
#include <stdlib.h>
#include <string.h>

/* freeItem: free a string */
static void tstringcoll_free_item(TCollection *self, void *item)
{
    (void)self;
    free(item);
}

/* keyOf: identity (the string pointer is the key) */
static void *tstringcoll_key_of(TSortedCollection *self, void *item)
{
    (void)self;
    return item;
}

/* compare: string comparison */
static int tstringcoll_compare(TSortedCollection *self, void *key1, void *key2)
{
    (void)self;
    return strcmp((const char *)key1, (const char *)key2);
}

const TCollectionVTable tstringcollection_vtable = {
    tstringcoll_free_item,
    tstringcoll_key_of,
    tstringcoll_compare
};

void tstringcollection_init(TStringCollection *self, ccIndex aLimit, ccIndex aDelta)
{
    tsortedcollection_init(&self->sorted, aLimit, aDelta);
    self->sorted.base.vtable = &tstringcollection_vtable;
}

void tstringcollection_destroy(TStringCollection *self)
{
    tsortedcollection_destroy(&self->sorted);
}
