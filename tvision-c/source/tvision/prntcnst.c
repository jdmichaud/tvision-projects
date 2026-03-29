/*------------------------------------------------------------*/
/* filename - prntcnst.c                                     */
/*                                                           */
/* Diagnostic print functions for key codes, events, etc.    */
/* These are debugging aids, not used in normal operation.    */
/* In the C99 version, we provide minimal stubs using        */
/* stdio instead of C++ iostream.                            */
/*------------------------------------------------------------*/

#include <tvision/tv.h>
#include <stdio.h>

void tv_print_key_code(FILE *f, ushort keyCode)
{
    fprintf(f, "0x%04X", keyCode);
}

void tv_print_control_key_state(FILE *f, ushort controlKeyState)
{
    fprintf(f, "0x%04X", controlKeyState);
}

void tv_print_event_code(FILE *f, ushort eventCode)
{
    fprintf(f, "0x%04X", eventCode);
}

void tv_print_mouse_button_state(FILE *f, ushort buttonState)
{
    fprintf(f, "0x%04X", buttonState);
}

void tv_print_mouse_wheel_state(FILE *f, ushort wheelState)
{
    fprintf(f, "0x%04X", wheelState);
}

void tv_print_mouse_event_flags(FILE *f, ushort eventFlags)
{
    fprintf(f, "0x%04X", eventFlags);
}
