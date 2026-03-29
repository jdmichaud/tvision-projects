/*-------------------------------------------------------*/
/*   Datacoll.h: Header for datacoll.c (C99)             */
/*-------------------------------------------------------*/

#ifndef DATACOLL_H
#define DATACOLL_H

#include <tvision/tv.h>

typedef enum KeyTypes { stringKey, longIntKey } KeyTypes;

typedef struct TDataCollection {
    TStringCollection base;
    unsigned int itemSize;
    KeyTypes     keyType;
    int          status;
} TDataCollection;

TDataCollection *tdatacollection_init(TDataCollection *self, short aLimit, short aDelta,
                                      int anItemSize, KeyTypes aKeyType);
int   tdatacollection_compare(TDataCollection *self, void *key1, void *key2);
void  tdatacollection_error(TDataCollection *self, int code);
void  tdatacollection_free_item(TDataCollection *self, void *item);

#endif /* DATACOLL_H */
