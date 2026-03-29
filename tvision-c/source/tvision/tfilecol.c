/*------------------------------------------------------------*/
/* filename -       tfilecol.c                                */
/*                                                            */
/* function(s)                                                */
/*            TFileCollection member functions                */
/*------------------------------------------------------------*/

#include <tvision/collections.h>
#include <tvision/dialogs.h>
#include <string.h>
#include <stdlib.h>

static const char *get_name(void *k)
{
    return ((TSearchRec *)k)->name;
}

static int get_attr(void *k)
{
    return ((TSearchRec *)k)->attr;
}

static int tfilecol_compare(TSortedCollection *self, void *key1, void *key2)
{
    (void)self;

    if (strcmp(get_name(key1), get_name(key2)) == 0)
        return 0;

    if (strcmp(get_name(key1), "..") == 0)
        return 1;
    if (strcmp(get_name(key2), "..") == 0)
        return -1;

    if ((get_attr(key1) & FA_DIREC) != 0 && (get_attr(key2) & FA_DIREC) == 0)
        return 1;
    if ((get_attr(key2) & FA_DIREC) != 0 && (get_attr(key1) & FA_DIREC) == 0)
        return -1;

    return strcmp(get_name(key1), get_name(key2));
}

static void tfilecol_free_item(TCollection *self, void *item)
{
    (void)self;
    free(item);
}

const TCollectionVTable tfilecollection_vtable = {
    tfilecol_free_item,
    NULL,  /* keyOf - uses default */
    tfilecol_compare
};

void tfilecollection_init(TFileCollection *self, ccIndex aLimit, ccIndex aDelta)
{
    tsortedcollection_init(&self->sorted, aLimit, aDelta);
    self->sorted.base.vtable = &tfilecollection_vtable;
}

void tfilecollection_destroy(TFileCollection *self)
{
    tsortedcollection_destroy(&self->sorted);
}
