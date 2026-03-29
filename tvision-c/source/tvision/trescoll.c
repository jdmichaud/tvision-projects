/*--------------------------------------------------------------*/
/* filename -       trescoll.c                                  */
/*                                                              */
/* function(s)                                                  */
/*            TResourceCollection member functions              */
/*--------------------------------------------------------------*/

#include <tvision/collections.h>
#include <tvision/ttypes.h>
#include <stdlib.h>
#include <string.h>

static void trescoll_free_item(TCollection *self, void *item)
{
    (void)self;
    TResourceItem *ri = (TResourceItem *)item;
    if (ri) {
        free(ri->key);
        free(ri);
    }
}

static void *trescoll_key_of(TSortedCollection *self, void *item)
{
    (void)self;
    return ((TResourceItem *)item)->key;
}

static int trescoll_compare(TSortedCollection *self, void *key1, void *key2)
{
    (void)self;
    return strcmp((const char *)key1, (const char *)key2);
}

const TCollectionVTable tresourcecollection_vtable = {
    trescoll_free_item,
    trescoll_key_of,
    trescoll_compare
};

void tresourcecollection_init(TResourceCollection *self, ccIndex aLimit, ccIndex aDelta)
{
    tstringcollection_init(&self->string_coll, aLimit, aDelta);
    self->string_coll.sorted.base.vtable = &tresourcecollection_vtable;
}

void tresourcecollection_destroy(TResourceCollection *self)
{
    tstringcollection_destroy(&self->string_coll);
}
