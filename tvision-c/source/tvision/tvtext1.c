/*------------------------------------------------------------*/
/* filename -       tvtext1.c                                 */
/*                                                            */
/* Text constants and static data for various TV classes      */
/* (from tvtext1.cpp)                                         */
/*------------------------------------------------------------*/

#include <tvision/ttypes.h>
#include <tvision/dialogs.h>
#include <tvision/views.h>

/*
 * In C++ these were static class members. In C99 they are globals,
 * referenced by the respective modules. Some of these are already
 * defined in other files (e.g., menus.c defines alt code tables,
 * tindictr.c defines indicator chars). We only define ones that
 * aren't defined elsewhere.
 */

/* TFrame character data */
const char tframe_initFrame[19] =
    "\x06\x0A\x0C\x05\x00\x05\x03\x0A\x09\x16\x1A\x1C\x15\x00\x15\x13\x1A\x19";

char tframe_frameChars[33] =
    "   \xC0 \xB3\xDA\xC3 \xD9\xC4\xC1\xBF\xB4\xC2\xC5   \xC8 \xBA\xC9\xC7 \xBC\xCD\xCF\xBB\xB6\xD1 ";

const char *tframe_closeIcon = "[~\xFE~]";
const char *tframe_zoomIcon = "[~\x18~]";
const char *tframe_unZoomIcon = "[~\x12~]";
const char *tframe_dragIcon = "~\xC4\xD9~";
const char *tframe_dragLeftIcon = "~\xC0\xC4~";

/* TScrollBar character data */
const TScrollChars tscrollbar_vChars = {'\x1E', '\x1F', '\xB1', '\xFE', '\xB2'};
const TScrollChars tscrollbar_hChars = {'\x11', '\x10', '\xB1', '\xFE', '\xB2'};

/* TInputLine arrow characters */
const char tview_leftArrow  = '\x11';
const char tview_rightArrow = '\x10';

/* Special characters array */
const unsigned char tv_special_chars[] = {
    175, 174, 26, 27, ' ', ' '
};

/* TMenuBox frame characters */
const char tmenubox_frameChars[] =
    " \xDA\xC4\xBF  \xC0\xC4\xD9  \xB3 \xB3  \xC3\xC4\xB4 ";

/* Shadow defaults */
TPoint tv_shadowSize = { 2, 1 };
TPoint tv_shadow_size = { 2, 1 };
TColorAttr tv_shadowAttr = { 0x08 };
TColorAttr tv_shadow_attr = { 0x08 };

/* Minimum window size */
const TPoint tv_minWinSize = { 16, 6 };

/* Show markers flag */
Boolean tv_show_markers = False;

/* Command set changed flag */
Boolean tv_command_set_changed = False;
