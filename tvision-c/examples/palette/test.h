/*-------------------------------------------------------*/
/*   test.h: Class definition for TTestApp (C99)         */
/*-------------------------------------------------------*/

#ifndef TEST_PAL_H
#define TEST_PAL_H

#include <tvision/tv.h>

typedef struct TTestApp {
    TApplication base;
} TTestApp;

void      ttestapp_init(TTestApp *self);
TMenuBar *ttestapp_init_menu_bar(TRect r);
void      ttestapp_handle_event(TTestApp *self, TEvent *event);
/* TODO: TPalette *ttestapp_get_palette(const TTestApp *self); */

#endif /* TEST_PAL_H */
