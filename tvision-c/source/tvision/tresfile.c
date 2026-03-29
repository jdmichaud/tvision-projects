/*--------------------------------------------------------------*/
/* filename -       tresfile.c                                  */
/*                                                              */
/* function(s)                                                  */
/*            TResourceFile member functions (stubs)            */
/*--------------------------------------------------------------*/

#include <tvision/collections.h>
#include <tvision/ttypes.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/*
 * The C++ TResourceFile manages Turbo Vision resource files
 * (binary format with an index of streamable objects).
 * In C99 we provide a simplified stub implementation using
 * FILE* instead of fpstream.
 */

void tresourcefile_init(TResourceFile *self, FILE *aStream)
{
    self->stream = aStream;
    self->modified = False;
    self->basePos = 0;
    self->indexPos = sizeof(long) * 3; /* default */

    /* Create empty index */
    self->index = (TResourceCollection *)malloc(sizeof(TResourceCollection));
    if (self->index)
        tresourcecollection_init(self->index, 0, 8);
}

void tresourcefile_destroy(TResourceFile *self)
{
    if (self->index) {
        tresourcecollection_destroy(self->index);
        free(self->index);
        self->index = NULL;
    }
    if (self->stream) {
        fclose((FILE *)self->stream);
        self->stream = NULL;
    }
}

short tresourcefile_count(TResourceFile *self)
{
    if (self->index)
        return (short)tcollection_get_count(&self->index->string_coll.sorted.base);
    return 0;
}

void tresourcefile_remove(TResourceFile *self, const char *key)
{
    if (self->index == NULL) return;
    ccIndex i;
    if (tsortedcollection_search(&self->index->string_coll.sorted, (void *)key, &i)) {
        tcollection_at_free(&self->index->string_coll.sorted.base, i);
        self->modified = True;
    }
}

const char *tresourcefile_key_at(TResourceFile *self, short i)
{
    if (self->index == NULL) return NULL;
    TResourceItem *item = (TResourceItem *)tcollection_at(
        &self->index->string_coll.sorted.base, i);
    return item ? item->key : NULL;
}

void tresourcefile_flush(TResourceFile *self)
{
    if (self->modified && self->stream) {
        /* Simplified: just flush the underlying stream */
        fflush((FILE *)self->stream);
        self->modified = False;
    }
}
