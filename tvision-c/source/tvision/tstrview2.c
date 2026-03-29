/*------------------------------------------------------------*/
/* filename -       tstrview2.c                               */
/*                                                            */
/* function(s)                                                */
/*            TStringView friend functions                    */
/*            (from tstrview.cpp)                             */
/*------------------------------------------------------------*/

#include <tvision/ttypes.h>
#include <stdio.h>

/*
 * In C++ this file provided the ostream << TStringView operator.
 * In C99 there is no iostream. We provide a simple print function
 * for TStringView.
 */

void tv_sv_print(FILE *f, TStringView sv)
{
    if (sv.str != NULL && sv.len > 0)
        fwrite(sv.str, 1, sv.len, f);
}

int tv_sv_fprint(FILE *f, TStringView sv)
{
    if (sv.str == NULL || sv.len == 0)
        return 0;
    return (int)fwrite(sv.str, 1, sv.len, f);
}
