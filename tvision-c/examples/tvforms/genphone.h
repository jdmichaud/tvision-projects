/*-------------------------------------------------------*/
/*   Genphone.h: Phone form definition (C99)             */
/*-------------------------------------------------------*/

#ifndef GENPHONE_H
#define GENPHONE_H

#include "forms.h"
#include "formcmds.h"
#include "datacoll.h"
#include "fields.h"

#define FORM_EXTENSION_PH "f32"

static const char rezFileName_phone[] = "phonenum." FORM_EXTENSION_PH;

enum {
    nameWidth    = 25,
    companyWidth = 23,
    remarksWidth = 22,
    phoneWidth   = 20
};

typedef struct TPhoneDataRec {
    char name[25];      /* nameWidth */
    char company[23];   /* companyWidth */
    char remarks[22];   /* remarksWidth */
    char phone[20];     /* phoneWidth */
    unsigned short acquaintType;
    unsigned short gender;
} TPhoneDataRec;

/* TForm *make_phone_form(void); -- TODO: build form programmatically */

#endif /* GENPHONE_H */
