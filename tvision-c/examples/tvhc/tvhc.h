/*-----------------------------------------------------*/
/*   Turbo Vision TVHC header file (C99)               */
/*-----------------------------------------------------*/

#ifndef TVHC_H
#define TVHC_H

#include <tvision/tv.h>
#include <stdio.h>

#define MAXSTRSIZE   256
#define MAXHELPTOPICID 16379
#define MAXPATH_TVHC 260

static const char commandChar[] = ".";

typedef enum HCState { hc_undefined, hc_wrapping, hc_notWrapping } HCState;

/* TProtectedStream: a FILE* wrapper with stored filename */
typedef struct TProtectedStream {
    FILE *fp;
    char  fileName[260]; /* MAXPATH_TVHC */
    char  mode[8];
} TProtectedStream;

TProtectedStream *tprotectedstream_init(TProtectedStream *self,
                                        const char *aFileName, const char *aMode);
void               tprotectedstream_close(TProtectedStream *self);

/* Topic Reference */
typedef struct TFixUp {
    long pos;           /* streampos */
    struct TFixUp *next;
} TFixUp;

typedef union HCContent {
    unsigned int value;
    TFixUp *fixUpList;
} HCContent;

typedef struct TReference {
    char *topic;
    int   resolved;     /* Boolean */
    HCContent val;
} TReference;

typedef struct TRefTable {
    TSortedCollection base;
} TRefTable;

TRefTable  *treftable_init(TRefTable *self, int aLimit, int aDelta);
TReference *treftable_get_reference(TRefTable *self, const char *topic);

typedef struct TCrossRefNode {
    char *topic;
    int   offset;
    unsigned char length;
    struct TCrossRefNode *next;
} TCrossRefNode;

typedef struct TTopicDefinition {
    char *topic;
    unsigned int value;
    struct TTopicDefinition *next;
} TTopicDefinition;

TTopicDefinition *ttopicdefinition_init(const char *aTopic, unsigned int aValue);
void               ttopicdefinition_destroy(TTopicDefinition *self);

#endif /* TVHC_H */
