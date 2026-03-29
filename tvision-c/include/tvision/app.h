#ifndef TVISION_APP_H
#define TVISION_APP_H

#include <tvision/ttypes.h>
#include <tvision/views.h>
#include <tvision/drawbuf.h>

/* Forward declarations */
typedef struct TBackground TBackground;
typedef struct TDeskTop TDeskTop;
typedef struct TProgram TProgram;
typedef struct TApplication TApplication;
typedef struct TMenuBar TMenuBar;
typedef struct TStatusLine TStatusLine;

/* ---- TBackground ---- */
struct TBackground {
    TView view;
    char pattern;
};

void tbackground_init(TBackground *self, TRect bounds, char aPattern);
void tbackground_destroy(TBackground *self);
void tbackground_draw(TBackground *self);

/* ---- TDeskTop ---- */

/* TDeskTop callback type for creating background */
typedef TBackground *(*TDeskTopCreateBackground)(TRect);

struct TDeskTop {
    TGroup group;
    TBackground *background;
    TDeskTopCreateBackground createBackground;
    Boolean tileColumnsFirst;
};

void tdesktop_init(TDeskTop *self, TRect bounds);
void tdesktop_destroy(TDeskTop *self);
void tdesktop_handle_event(TDeskTop *self, TEvent *event);
void tdesktop_cascade(TDeskTop *self, TRect r);
void tdesktop_tile(TDeskTop *self, TRect r);
void tdesktop_tile_error(TDeskTop *self);
void tdesktop_shut_down(TDeskTop *self);
TBackground *tdesktop_init_background(TRect r);

/* ---- TScreen ---- */

/* TScreen - static screen management (all functions, no instance needed) */
extern ushort tscreen_startup_mode;
extern ushort tscreen_startup_cursor;
extern ushort tscreen_screen_mode;
extern ushort tscreen_screen_width;
extern ushort tscreen_screen_height;
extern Boolean tscreen_hi_res_screen;
extern Boolean tscreen_check_snow;
extern TScreenCell *tscreen_screen_buffer;
extern ushort tscreen_cursor_lines;
extern Boolean tscreen_clear_on_suspend;

void tscreen_init(void);
void tscreen_destroy(void);
void tscreen_resume(void);
void tscreen_suspend(void);
void tscreen_set_crt_data(void);
void tscreen_clear_screen(void);
void tscreen_flush_screen(void);
void tscreen_set_video_mode(ushort mode);
ushort tscreen_fix_crt_mode(ushort mode);

/* TDisplay constants */
enum {
    smBW80    = 0x0002,
    smCO80    = 0x0003,
    smMono    = 0x0007,
    smFont8x8 = 0x0100,
    smUpdate  = 0xFFFF
};

/* ---- TProgram ---- */

/* Palette indices */
enum {
    apColor      = 0,
    apBlackWhite = 1,
    apMonochrome = 2
};

/* Extra commands for TProgram/TApplication */
enum {
    cmDosShell          = 55,
    cmCascade           = 56,
    cmTile              = 57,
    cmScreenChanged     = 58,
    cmTimerExpired      = 60,
    cmCommandSetChanged = 61
};

/* TProgram callback types */
typedef TStatusLine *(*TProgCreateStatusLine)(TRect);
typedef TMenuBar *(*TProgCreateMenuBar)(TRect);
typedef TDeskTop *(*TProgCreateDeskTop)(TRect);

struct TProgram {
    TGroup group;
    TProgCreateStatusLine createStatusLine;
    TProgCreateMenuBar createMenuBar;
    TProgCreateDeskTop createDeskTop;
};

/* Global pointers (static members in C++) */
extern TProgram *tprogram_application;
extern TStatusLine *tprogram_status_line;
extern TMenuBar *tprogram_menu_bar;
extern TDeskTop *tprogram_desktop;
extern int tprogram_app_palette;
extern int tprogram_event_timeout_ms;

void tprogram_init(TProgram *self,
                   TProgCreateStatusLine cStatusLine,
                   TProgCreateMenuBar cMenuBar,
                   TProgCreateDeskTop cDeskTop);
void tprogram_set_vtable(TProgram *self);
void tprogram_destroy(TProgram *self);
void tprogram_run(TProgram *self);
void tprogram_get_event(TProgram *self, TEvent *event);
void tprogram_put_event(TProgram *self, TEvent *event);
void tprogram_handle_event(TProgram *self, TEvent *event);
void tprogram_idle(TProgram *self);
void tprogram_init_screen(TProgram *self);
void tprogram_shut_down(TProgram *self);
void tprogram_set_screen_mode(TProgram *self, ushort mode);
TView *tprogram_valid_view(TProgram *self, TView *p);
void tprogram_out_of_memory(TProgram *self);

/* Color mapping */
TColorAttr tprogram_map_color(TView *self, uchar index);

/* Default initializers */
TDeskTop *tprogram_init_desktop(TRect r);
TMenuBar *tprogram_init_menu_bar(TRect r);
TStatusLine *tprogram_init_status_line(TRect r);

/* ---- TApplication ---- */
struct TApplication {
    TProgram program;
};

void tapplication_init(TApplication *self);
void tapplication_init_ex(TApplication *self,
                          TProgCreateStatusLine cStatusLine,
                          TProgCreateMenuBar cMenuBar,
                          TProgCreateDeskTop cDeskTop);
void tapplication_destroy(TApplication *self);
void tapplication_run(TApplication *self);
void tapplication_handle_event(TApplication *self, TEvent *event);
void tapplication_suspend(TApplication *self);
void tapplication_resume(TApplication *self);
void tapplication_cascade(TApplication *self);
void tapplication_tile(TApplication *self);
TRect tapplication_get_tile_rect(TApplication *self);

/* ---- Utility functions (from misc.cpp, drivers2.cpp) ---- */

Boolean tv_low_memory(void);
size_t tv_strnzcpy(char *dst, TStringView src, size_t dstSize);
size_t tv_strnzcat(char *dst, TStringView src, size_t dstSize);
ushort tv_ctrl_to_arrow(ushort keyCode);
int tv_cstrlen(TStringView text);
int tv_strwidth(TStringView text);
char tv_get_alt_char(ushort keyCode);
ushort tv_get_alt_code(char c);

/* Global variables */
extern TPoint tv_shadow_size;
extern TColorAttr tv_shadow_attr;
extern Boolean tv_show_markers;
extern Boolean tv_command_set_changed;

/* ---- TSystemError ---- */
extern Boolean tsyserr_ctrl_break_hit;

void tsyserr_init(void);
void tsyserr_destroy(void);
void tsyserr_resume(void);
void tsyserr_suspend(void);

/* ---- TMouse ---- */
extern uchar tmouse_button_count;

void tmouse_init(void);
void tmouse_destroy(void);
void tmouse_show(void);
void tmouse_hide(void);
void tmouse_set_range(ushort rx, ushort ry);
void tmouse_get_event(MouseEventType *me);
Boolean tmouse_present(void);
void tmouse_resume(void);
void tmouse_suspend(void);

/* ---- TEventQueue ---- */
extern Boolean teventqueue_mouse_events;
extern Boolean teventqueue_mouse_reverse;

void teventqueue_init(void);
void teventqueue_destroy(void);
void teventqueue_resume(void);
void teventqueue_suspend(void);
void teventqueue_get_mouse_event(TEvent *ev);
void teventqueue_get_key_event(TEvent *ev);
void teventqueue_wait_for_events(int timeoutMs);

#endif /* TVISION_APP_H */
