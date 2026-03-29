/*------------------------------------------------------------*/
/* filename -       tobjstrm.c                                */
/*                                                            */
/* function(s)                                                */
/*            Object streaming stubs                          */
/*            (from tobjstrm.cpp)                             */
/*                                                            */
/* The C++ version implements a full streaming/persistence    */
/* system with TStreamable, ipstream, opstream, fpstream.     */
/* In C99 we provide minimal stubs since the streaming system */
/* is not needed for basic TUI operation.                     */
/*------------------------------------------------------------*/

#include <tvision/ttypes.h>
#include <tvision/views.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* Type registration - simplified version */

typedef struct TStreamableClass {
    const char *name;
    void *(*build)(void);
} TStreamableClass;

/* Registry of streamable types - stub */
static TStreamableClass *registered_types = NULL;
static int registered_count = 0;
static int registered_capacity = 0;

void tobjstrm_register_type(const char *name, void *(*build)(void))
{
    if (registered_count >= registered_capacity) {
        int newCap = registered_capacity == 0 ? 16 : registered_capacity * 2;
        TStreamableClass *newTypes = (TStreamableClass *)realloc(
            registered_types, (size_t)newCap * sizeof(TStreamableClass));
        if (newTypes == NULL) return;
        registered_types = newTypes;
        registered_capacity = newCap;
    }
    registered_types[registered_count].name = name;
    registered_types[registered_count].build = build;
    registered_count++;
}

void *tobjstrm_build(const char *name)
{
    for (int i = 0; i < registered_count; i++) {
        if (strcmp(registered_types[i].name, name) == 0)
            return registered_types[i].build();
    }
    return NULL;
}

void tobjstrm_cleanup(void)
{
    free(registered_types);
    registered_types = NULL;
    registered_count = 0;
    registered_capacity = 0;
}

/* Stream name constants (C++ had these as static class members) */
const char *const tv_name_TView = "TView";
const char *const tv_name_TGroup = "TGroup";
const char *const tv_name_TWindow = "TWindow";
const char *const tv_name_TFrame = "TFrame";
