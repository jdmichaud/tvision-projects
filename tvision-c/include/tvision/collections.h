#ifndef TVISION_COLLECTIONS_H
#define TVISION_COLLECTIONS_H

#include <tvision/ttypes.h>

/* Maximum collection size */
enum { maxCollectionSize = 65520 / (int)sizeof(void *) };

/* Callback types for collections */
typedef Boolean (*ccTestFunc)(void *item, void *arg);
typedef void (*ccAppFunc)(void *item, void *arg);

/* Forward declarations */
typedef struct TCollection TCollection;
typedef struct TSortedCollection TSortedCollection;
typedef struct TStringCollection TStringCollection;

/* TCollection vtable - for overriding freeItem, compare, etc. */
typedef struct TCollectionVTable {
    void (*freeItem)(TCollection *self, void *item);
    void *(*keyOf)(TSortedCollection *self, void *item);
    int (*compare)(TSortedCollection *self, void *key1, void *key2);
} TCollectionVTable;

/* TCollection - basic dynamic array of void* */
struct TCollection {
    const TCollectionVTable *vtable;
    void **items;
    ccIndex count;
    ccIndex limit;
    ccIndex delta;
    Boolean shouldDelete;
};

void tcollection_init(TCollection *self, ccIndex aLimit, ccIndex aDelta);
void tcollection_destroy(TCollection *self);
void *tcollection_at(TCollection *self, ccIndex index);
void tcollection_at_remove(TCollection *self, ccIndex index);
void tcollection_at_free(TCollection *self, ccIndex index);
void tcollection_at_insert(TCollection *self, ccIndex index, void *item);
void tcollection_at_put(TCollection *self, ccIndex index, void *item);
ccIndex tcollection_insert(TCollection *self, void *item);
void tcollection_remove(TCollection *self, void *item);
void tcollection_remove_all(TCollection *self);
void tcollection_free(TCollection *self, void *item);
void tcollection_free_all(TCollection *self);
void tcollection_free_item(TCollection *self, void *item);
ccIndex tcollection_index_of(TCollection *self, void *item);
void tcollection_set_limit(TCollection *self, ccIndex aLimit);
void tcollection_pack(TCollection *self);
void *tcollection_first_that(TCollection *self, ccTestFunc test, void *arg);
void *tcollection_last_that(TCollection *self, ccTestFunc test, void *arg);
void tcollection_for_each(TCollection *self, ccAppFunc action, void *arg);
static inline ccIndex tcollection_get_count(TCollection *self) { return self->count; }
void tcollection_error(TCollection *self, ccIndex code);

/* TSortedCollection - sorted collection with binary search */
struct TSortedCollection {
    TCollection base;
    Boolean duplicates;
};

void tsortedcollection_init(TSortedCollection *self, ccIndex aLimit, ccIndex aDelta);
void tsortedcollection_destroy(TSortedCollection *self);
ccIndex tsortedcollection_insert(TSortedCollection *self, void *item);
ccIndex tsortedcollection_index_of(TSortedCollection *self, void *item);
Boolean tsortedcollection_search(TSortedCollection *self, void *key, ccIndex *index);
void *tsortedcollection_key_of(TSortedCollection *self, void *item);

/* TStringCollection - sorted collection of strings */
struct TStringCollection {
    TSortedCollection sorted;
};

void tstringcollection_init(TStringCollection *self, ccIndex aLimit, ccIndex aDelta);
void tstringcollection_destroy(TStringCollection *self);

/* Default vtables for collections */
extern const TCollectionVTable tcollection_default_vtable;
extern const TCollectionVTable tsortedcollection_default_vtable;
extern const TCollectionVTable tstringcollection_vtable;

/* TResourceItem */
typedef struct TResourceItem {
    char *key;
    long pos;
    long size;
} TResourceItem;

/* TResourceCollection - sorted collection with string keys */
typedef struct TResourceCollection {
    TStringCollection string_coll;
} TResourceCollection;

void tresourcecollection_init(TResourceCollection *self, ccIndex aLimit, ccIndex aDelta);
void tresourcecollection_destroy(TResourceCollection *self);

extern const TCollectionVTable tresourcecollection_vtable;

/* TFileCollection */
typedef struct TFileCollection {
    TSortedCollection sorted;
} TFileCollection;

void tfilecollection_init(TFileCollection *self, ccIndex aLimit, ccIndex aDelta);
void tfilecollection_destroy(TFileCollection *self);

extern const TCollectionVTable tfilecollection_vtable;

/* TDirCollection */
typedef struct TDirCollection {
    TSortedCollection sorted;
} TDirCollection;

void tdircollection_init(TDirCollection *self, ccIndex aLimit, ccIndex aDelta);
void tdircollection_destroy(TDirCollection *self);

extern const TCollectionVTable tdircollection_vtable;

/* TStringList / TStrListMaker - stubs for string lists */
typedef struct TStrIndexRec {
    ushort key;
    ushort count;
    ushort offset;
} TStrIndexRec;

typedef struct TStringList {
    TStrIndexRec *index;
    int indexSize;
    long basePos;
} TStringList;

typedef struct TStrListMaker {
    char *strings;
    ushort strPos;
    ushort strSize;
    TStrIndexRec *index;
    ushort indexPos;
    ushort indexSize;
    TStrIndexRec cur;
} TStrListMaker;

void tstrlistmaker_init(TStrListMaker *self, ushort aStrSize, ushort aIndexSize);
void tstrlistmaker_destroy(TStrListMaker *self);
void tstrlistmaker_put(TStrListMaker *self, ushort key, const char *str);

/* TResourceFile - stub */
typedef struct TResourceFile {
    void *stream;
    TResourceCollection *index;
    long basePos;
    long indexPos;
    Boolean modified;
} TResourceFile;

#endif /* TVISION_COLLECTIONS_H */
