/*------------------------------------------------------*/
/*   Genparts.h: Parts form definition (C99)            */
/*------------------------------------------------------*/

#ifndef GENPARTS_H
#define GENPARTS_H

#include "forms.h"
#include "formcmds.h"
#include "datacoll.h"
#include "fields.h"

#define FORM_EXTENSION "f32"

static const char rezFileName_parts[] = "parts." FORM_EXTENSION;

enum {
    partNumWidth = 6,
    descrWidth   = 30,
    qtyWidth     = 6,
    descrLen     = 512
};

typedef struct TDescrRec {
    unsigned short textLen;
    char textData[512]; /* descrLen */
} TDescrRec;

typedef struct TPartsDataRec {
    int32_t partNum;
    int32_t qty;
    TDescrRec descr;
} TPartsDataRec;

/* TForm *make_parts_form(void); -- TODO: build form programmatically */

#endif /* GENPARTS_H */
