/*------------------------------------------------------------*/
/* filename -       tcollect.c                                */
/*                                                            */
/* function(s)                                                */
/*                  TCollection member functions              */
/*------------------------------------------------------------*/

#include <tvision/tv.h>
#include <stdlib.h>
#include <string.h>

/* Default freeItem: just free the pointer */
static void tcollection_free_item_default(TCollection *self, void *item)
{
    (void)self;
    free(item);
}

/* Default keyOf: identity (pointer is the key) */
static void *tsortedcollection_key_of_default(TSortedCollection *self, void *item)
{
    (void)self;
    return item;
}

/* Default compare: stub that should be overridden */
static int tsortedcollection_compare_default(TSortedCollection *self, void *key1, void *key2)
{
    (void)self;
    /* Compare by pointer value as fallback */
    if (key1 < key2) return -1;
    if (key1 > key2) return 1;
    return 0;
}

const TCollectionVTable tcollection_default_vtable = {
    tcollection_free_item_default,
    tsortedcollection_key_of_default,
    tsortedcollection_compare_default
};

/* ---- TCollection ---- */

void tcollection_init(TCollection *self, ccIndex aLimit, ccIndex aDelta)
{
    self->vtable = &tcollection_default_vtable;
    self->items = NULL;
    self->count = 0;
    self->limit = 0;
    self->delta = aDelta;
    self->shouldDelete = True;
    tcollection_set_limit(self, aLimit);
}

void tcollection_destroy(TCollection *self)
{
    if (self->shouldDelete)
        tcollection_free_all(self);
    else
        tcollection_remove_all(self);
    tcollection_set_limit(self, 0);
}

void *tcollection_at(TCollection *self, ccIndex index)
{
    if (index < 0 || index >= self->count)
    {
        tcollection_error(self, 1);
        return NULL;
    }
    return self->items[index];
}

void tcollection_at_remove(TCollection *self, ccIndex index)
{
    if (index < 0 || index >= self->count)
    {
        tcollection_error(self, 1);
        return;
    }
    self->count--;
    memmove(&self->items[index], &self->items[index + 1],
            (size_t)(self->count - index) * sizeof(void *));
}

void tcollection_at_free(TCollection *self, ccIndex index)
{
    void *item = tcollection_at(self, index);
    tcollection_at_remove(self, index);
    tcollection_free_item(self, item);
}

void tcollection_at_insert(TCollection *self, ccIndex index, void *item)
{
    if (index < 0)
    {
        tcollection_error(self, 1);
        return;
    }
    if (self->count == self->limit)
        tcollection_set_limit(self, self->count + self->delta);

    memmove(&self->items[index + 1], &self->items[index],
            (size_t)(self->count - index) * sizeof(void *));
    self->count++;
    self->items[index] = item;
}

void tcollection_at_put(TCollection *self, ccIndex index, void *item)
{
    if (index >= self->count)
    {
        tcollection_error(self, 1);
        return;
    }
    self->items[index] = item;
}

void tcollection_remove(TCollection *self, void *item)
{
    tcollection_at_remove(self, tcollection_index_of(self, item));
}

void tcollection_remove_all(TCollection *self)
{
    self->count = 0;
}

void tcollection_error(TCollection *self, ccIndex code)
{
    (void)self;
    exit(212 - code);
}

void *tcollection_first_that(TCollection *self, ccTestFunc test, void *arg)
{
    for (ccIndex i = 0; i < self->count; i++)
    {
        if (test(self->items[i], arg) == True)
            return self->items[i];
    }
    return NULL;
}

void *tcollection_last_that(TCollection *self, ccTestFunc test, void *arg)
{
    for (ccIndex i = self->count; i > 0; i--)
    {
        if (test(self->items[i - 1], arg) == True)
            return self->items[i - 1];
    }
    return NULL;
}

void tcollection_for_each(TCollection *self, ccAppFunc action, void *arg)
{
    for (ccIndex i = 0; i < self->count; i++)
        action(self->items[i], arg);
}

void tcollection_free(TCollection *self, void *item)
{
    tcollection_remove(self, item);
    tcollection_free_item(self, item);
}

void tcollection_free_all(TCollection *self)
{
    for (ccIndex i = 0; i < self->count; i++)
        tcollection_free_item(self, tcollection_at(self, i));
    self->count = 0;
}

void tcollection_free_item(TCollection *self, void *item)
{
    if (self->vtable && self->vtable->freeItem)
        self->vtable->freeItem(self, item);
    else
        free(item);
}

ccIndex tcollection_index_of(TCollection *self, void *item)
{
    for (ccIndex i = 0; i < self->count; i++)
        if (item == self->items[i])
            return i;

    tcollection_error(self, 1);
    return 0;
}

ccIndex tcollection_insert(TCollection *self, void *item)
{
    ccIndex loc = self->count;
    tcollection_at_insert(self, self->count, item);
    return loc;
}

void tcollection_pack(TCollection *self)
{
    void **curDst = self->items;
    void **curSrc = self->items;
    void **last = self->items + self->count;
    while (curSrc < last)
    {
        if (*curSrc != NULL)
            *curDst++ = *curSrc;
        curSrc++;
    }
}

void tcollection_set_limit(TCollection *self, ccIndex aLimit)
{
    if (aLimit < self->count)
        aLimit = self->count;
    if (aLimit > maxCollectionSize)
        aLimit = maxCollectionSize;
    if (aLimit != self->limit)
    {
        void **aItems;
        if (aLimit > 0)
        {
            aItems = (void **)realloc(self->items, (size_t)aLimit * sizeof(void *));
            if (!aItems)
                aLimit = 0;
        }
        if (aLimit <= 0)
        {
            aItems = NULL;
            aLimit = 0;
            free(self->items);
        }
        self->items = aItems;
        self->limit = aLimit;
    }
}
