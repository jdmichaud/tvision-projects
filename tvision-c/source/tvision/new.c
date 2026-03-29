/*------------------------------------------------------------*/
/* filename -       new.c                                     */
/*                                                            */
/* function(s)                                                */
/*                  Memory allocation helpers                  */
/*------------------------------------------------------------*/

#include <tvision/tv.h>
#include <stdlib.h>
#include <string.h>

/*
 * The original C++ new.cpp implements a custom memory manager
 * (TVMemMgr) with a safety pool and discardable buffer list.
 * In C99 we use standard malloc/free. This file provides the
 * tv_low_memory() function used by TProgram.
 */

static void *safetyPool = NULL;
static size_t safetyPoolSize = 0;
static int memMgrInited = 0;

/* Initialize the memory manager (called at startup) */
static void tvmemmgr_init(void)
{
    if (!memMgrInited)
    {
        safetyPoolSize = 4096;
        safetyPool = malloc(safetyPoolSize);
        memMgrInited = 1;
    }
}

/* tv_low_memory: returns True if the safety pool has been exhausted */
Boolean tv_low_memory(void)
{
    if (!memMgrInited)
        tvmemmgr_init();
    return (memMgrInited && safetyPool == NULL) ? True : False;
}
