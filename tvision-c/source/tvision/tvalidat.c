/*------------------------------------------------------------*/
/* filename -       tvalidat.c                                */
/*                                                            */
/* function(s)                                                */
/*            TValidator member functions                     */
/*            TFilterValidator member functions               */
/*            TRangeValidator member functions                */
/*            TLookupValidator member functions               */
/*            TStringLookupValidator member functions         */
/*------------------------------------------------------------*/

#include <tvision/ttypes.h>
#include <tvision/collections.h>
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <ctype.h>

/* Validator options */
enum {
    voFill     = 0x0001,
    voTransfer = 0x0002
};

/* Transfer directions */
typedef enum {
    vtDataSize = 0,
    vtGetData  = 1,
    vtSetData  = 2
} TVTransfer;

/* ---- TValidator ---- */

typedef struct TValidator {
    ushort options;
    ushort status;
} TValidator;

void tvalidator_init(TValidator *self)
{
    self->options = 0;
    self->status = 0;
}

void tvalidator_destroy(TValidator *self)
{
    (void)self;
}

Boolean tvalidator_is_valid(TValidator *self, const char *s)
{
    (void)self;
    (void)s;
    return True;
}

Boolean tvalidator_is_valid_input(TValidator *self, char *s, Boolean suppressFill)
{
    (void)self;
    (void)s;
    (void)suppressFill;
    return True;
}

void tvalidator_error(TValidator *self)
{
    (void)self;
}

Boolean tvalidator_validate(TValidator *self, const char *s)
{
    if (!tvalidator_is_valid(self, s)) {
        tvalidator_error(self);
        return False;
    }
    return True;
}

ushort tvalidator_transfer(TValidator *self, char *s, void *buffer, int flag)
{
    (void)self;
    (void)s;
    (void)buffer;
    (void)flag;
    return 0;
}

/* ---- TFilterValidator ---- */

typedef struct TFilterValidator {
    TValidator base;
    char *validChars;
} TFilterValidator;

void tfiltervalidator_init(TFilterValidator *self, TStringView aValidChars)
{
    tvalidator_init(&self->base);
    if (aValidChars.str != NULL && aValidChars.len > 0) {
        self->validChars = (char *)malloc(aValidChars.len + 1);
        if (self->validChars) {
            memcpy(self->validChars, aValidChars.str, aValidChars.len);
            self->validChars[aValidChars.len] = '\0';
        }
    } else {
        self->validChars = NULL;
    }
}

void tfiltervalidator_destroy(TFilterValidator *self)
{
    free(self->validChars);
    self->validChars = NULL;
}

Boolean tfiltervalidator_is_valid(TFilterValidator *self, const char *s)
{
    if (self->validChars == NULL) return True;
    return (Boolean)(strspn(s, self->validChars) == strlen(s));
}

Boolean tfiltervalidator_is_valid_input(TFilterValidator *self, char *s,
                                        Boolean suppressFill)
{
    (void)suppressFill;
    return tfiltervalidator_is_valid(self, s);
}

void tfiltervalidator_error(TFilterValidator *self)
{
    (void)self;
    /* In full version, would show "Invalid character in input" message box */
}

/* ---- TRangeValidator ---- */

typedef struct TRangeValidator {
    TFilterValidator filter;
    long min;
    long max;
} TRangeValidator;

static const char *validUnsignedChars = "+0123456789";
static const char *validSignedChars = "+-0123456789";

void trangevalidator_init(TRangeValidator *self, long aMin, long aMax)
{
    if (aMin >= 0)
        tfiltervalidator_init(&self->filter, tv_sv(validUnsignedChars));
    else
        tfiltervalidator_init(&self->filter, tv_sv(validSignedChars));
    self->min = aMin;
    self->max = aMax;
}

void trangevalidator_destroy(TRangeValidator *self)
{
    tfiltervalidator_destroy(&self->filter);
}

Boolean trangevalidator_is_valid(TRangeValidator *self, const char *s)
{
    long value;
    if (!tfiltervalidator_is_valid(&self->filter, s))
        return False;
    if (sscanf(s, "%ld", &value) == 1)
        if (value >= self->min && value <= self->max)
            return True;
    return False;
}

void trangevalidator_error(TRangeValidator *self)
{
    (void)self;
    /* In full version: messageBox("Value not in range %ld to %ld", min, max) */
}

ushort trangevalidator_transfer(TRangeValidator *self, char *s,
                                void *buffer, int flag)
{
    if ((self->filter.base.options & voTransfer) != 0) {
        long value;
        switch (flag) {
        case vtGetData:
            sscanf(s, "%ld", &value);
            *(long *)buffer = value;
            break;
        case vtSetData:
            sprintf(s, "%ld", *(long *)buffer);
            break;
        default:
            break;
        }
        return (ushort)sizeof(long);
    }
    return 0;
}

/* ---- TLookupValidator ---- */

typedef struct TLookupValidator {
    TValidator base;
} TLookupValidator;

void tlookupvalidator_init(TLookupValidator *self)
{
    tvalidator_init(&self->base);
}

void tlookupvalidator_destroy(TLookupValidator *self)
{
    (void)self;
}

Boolean tlookupvalidator_lookup(TLookupValidator *self, const char *s)
{
    (void)self;
    (void)s;
    return True;
}

Boolean tlookupvalidator_is_valid(TLookupValidator *self, const char *s)
{
    return tlookupvalidator_lookup(self, s);
}

/* ---- TStringLookupValidator ---- */

typedef struct TStringLookupValidator {
    TLookupValidator lookup;
    TStringCollection *strings;
} TStringLookupValidator;

void tstringlookupvalidator_init(TStringLookupValidator *self,
                                  TStringCollection *aStrings)
{
    tlookupvalidator_init(&self->lookup);
    self->strings = aStrings;
}

void tstringlookupvalidator_destroy(TStringLookupValidator *self)
{
    if (self->strings) {
        tstringcollection_destroy(self->strings);
        free(self->strings);
        self->strings = NULL;
    }
}

static Boolean string_match_cb(void *item, void *arg)
{
    return (Boolean)(strcmp((const char *)item, (const char *)arg) == 0);
}

Boolean tstringlookupvalidator_lookup(TStringLookupValidator *self, const char *s)
{
    if (self->strings == NULL) return False;
    return (Boolean)(tcollection_first_that(&self->strings->sorted.base,
                                            string_match_cb, (void *)s) != NULL);
}

void tstringlookupvalidator_error(TStringLookupValidator *self)
{
    (void)self;
    /* In full version: messageBox("Input is not in list of valid strings") */
}
