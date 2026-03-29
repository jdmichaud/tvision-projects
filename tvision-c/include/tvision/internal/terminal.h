#ifndef TVISION_TERMINAL_H
#define TVISION_TERMINAL_H

/*
 * Terminal backend - shared state for tscreen.c and tevent.c.
 *
 * This provides the glue between the application framework (TScreen,
 * TEventQueue) and the platform layer (ConsoleCtl, AnsiScreenWriter,
 * termio parser).
 */

#include <tvision/ttypes.h>
#include <tvision/scrncell.h>
#include <tvision/internal/conctl.h>
#include <tvision/internal/ansiwrit.h>
#include <tvision/internal/termio.h>

#ifndef _WIN32
#include <termios.h>
#endif

#ifdef HAVE_NCURSES
/* Forward-declare SCREEN so we don't need to include curses.h here */
typedef struct screen SCREEN;
#endif

typedef struct TerminalBackend {
    ConsoleCtl *con;
#ifndef _WIN32
    struct termios origTermios;
    Boolean termiosSet;
#endif
#ifdef HAVE_NCURSES
    SCREEN *ncursesTerm;
    Boolean ncursesInitialized;
#endif
    AnsiScreenWriter writer;
    Boolean writerInitialized;
    InputState inputState;
    Boolean initialized;
    TScreenCell *prevBuf;   /* previous frame for damage tracking */
} TerminalBackend;

/* Global singleton */
extern TerminalBackend g_term;

/* Lifecycle */
void tv_terminal_init(void);
void tv_terminal_destroy(void);
void tv_terminal_suspend(void);
void tv_terminal_resume(void);

/* Screen output */
void tv_terminal_flush_screen(void);

/* Input */
void tv_terminal_wait_for_events(int timeoutMs);
void tv_terminal_get_key_event(TEvent *ev);

#endif /* TVISION_TERMINAL_H */
