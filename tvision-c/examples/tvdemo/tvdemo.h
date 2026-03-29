/*---------------------------------------------------------*/
/*                                                         */
/*   TVDemo.h : Header file for TVDemo (C99)               */
/*                                                         */
/*---------------------------------------------------------*/

#ifndef TVDEMO_H
#define TVDEMO_H

#include <tvision/tv.h>

/* Forward declarations */
struct THeapView;
struct TClockView;

typedef struct TVDemo {
    TApplication base;              /* inherits TApplication */
    struct THeapView  *heap;        /* Heap view */
    struct TClockView *clock;       /* Clock view */
} TVDemo;

/* Construction / lifecycle */
void tvdemo_init(TVDemo *self, int argc, char **argv);

/* Static initializers for TProgInit */
TStatusLine *tvdemo_init_status_line(TRect r);
TMenuBar    *tvdemo_init_menu_bar(TRect r);

/* Event handling */
void tvdemo_handle_event(TVDemo *self, TEvent *event);
void tvdemo_get_event(TVDemo *self, TEvent *event);
void tvdemo_idle(TVDemo *self);

/* Private helpers */
void tvdemo_about_dlg_box(TVDemo *self);
void tvdemo_puzzle(TVDemo *self);
void tvdemo_calendar(TVDemo *self);
void tvdemo_ascii_table(TVDemo *self);
void tvdemo_calculator(TVDemo *self);
void tvdemo_event_viewer(TVDemo *self);
void tvdemo_print_event(TVDemo *self, const TEvent *ev);
void tvdemo_ch_background(TVDemo *self);
void tvdemo_open_file(TVDemo *self, const char *fileSpec);
void tvdemo_change_dir(TVDemo *self);
void tvdemo_mouse(TVDemo *self);
void tvdemo_colors(TVDemo *self);
void tvdemo_out_of_memory(TVDemo *self);
void tvdemo_retrieve_desktop(TVDemo *self);
void tvdemo_save_desktop(TVDemo *self);

#endif /* TVDEMO_H */
