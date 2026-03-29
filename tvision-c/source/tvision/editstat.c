/*------------------------------------------------------------*/
/* filename -       editstat.c                                */
/*                                                            */
/* Static/global data for TEditor (from editstat.cpp)         */
/*------------------------------------------------------------*/

#include <tvision/editors.h>

/*
 * In the C++ version these are static class members.
 * In C99 they are global variables, declared extern in teditor1.c.
 */

/* Default editor dialog - returns cmCancel */
static ushort __attribute__((unused)) editstat_def_dialog(int dialog, ...)
{
    (void)dialog;
    return 11; /* cmCancel */
}

/* Note: the actual globals are defined in teditor1.c to avoid
 * duplicate definitions. This file provides supplementary
 * static data that the C++ version had in editstat.cpp.
 */

/* Default line ending type */
const TEditorLineEndingType teditor_default_line_ending = eolCrLf;
