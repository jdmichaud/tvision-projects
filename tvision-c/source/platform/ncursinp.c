/*------------------------------------------------------------*/
/* filename - ncursinp.c                                     */
/*                                                           */
/* Ncurses input adapter                                     */
/*------------------------------------------------------------*/

#ifdef HAVE_NCURSES

#include <tvision/tv.h>
#include <tvision/internal/termio.h>
#include <tvision/internal/events.h>
#include <tvision/internal/conctl.h>
#include <curses.h>
#include <string.h>

/* Ncurses input state */
static ConsoleCtl *ncursinp_con = NULL;
static Boolean ncursinp_initialized = False;

void tv_ncursinp_init(ConsoleCtl *con)
{
    if (ncursinp_initialized) return;
    ncursinp_con = con;

    /* Set ncurses input mode */
    raw();
    noecho();
    nonl();
    keypad(stdscr, TRUE);
    nodelay(stdscr, TRUE);
    meta(stdscr, TRUE);
    mouseinterval(0);

    ncursinp_initialized = True;
}

void tv_ncursinp_destroy(void)
{
    ncursinp_initialized = False;
    ncursinp_con = NULL;
}

#endif /* HAVE_NCURSES */
