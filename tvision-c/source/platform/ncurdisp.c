/*------------------------------------------------------------*/
/* filename - ncurdisp.c                                     */
/*                                                           */
/* Ncurses display adapter                                   */
/*------------------------------------------------------------*/

#ifdef HAVE_NCURSES

#include <tvision/internal/ansiwrit.h>
#include <tvision/internal/conctl.h>
#include <stdio.h>
#include <stdlib.h>
#include <curses.h>

/* Ncurses display state */
static SCREEN *ncurdisp_term = NULL;
static AnsiScreenWriter ncurdisp_writer;
static Boolean ncurdisp_initialized = False;

void tv_ncurdisp_init(ConsoleCtl *con)
{
    TermCap termcap;

    if (ncurdisp_initialized) return;

    ncurdisp_term = newterm(NULL, tv_conctl_fout(con), tv_conctl_fin(con));
    if (!ncurdisp_term)
    {
        const char *termEnv = getenv("TERM");
        if (!termEnv) termEnv = "";
        fprintf(stderr, "Cannot initialize Ncurses: 'newterm' failed (TERM is '%s').\n", termEnv);
        exit(1);
    }

    if (has_colors())
    {
        start_color();
        use_default_colors();
    }
    wrefresh(stdscr);

    termcap = tv_termcap_get_display_capabilities(con, NULL);
    tv_ansi_writer_init(&ncurdisp_writer, con, termcap);
    ncurdisp_initialized = True;
}

void tv_ncurdisp_destroy(void)
{
    if (!ncurdisp_initialized) return;
    tv_ansi_writer_destroy(&ncurdisp_writer);
    endwin();
    if (ncurdisp_term)
        delscreen(ncurdisp_term);
    ncurdisp_term = NULL;
    ncurdisp_initialized = False;
}

TPoint tv_ncurdisp_reload_screen_info(ConsoleCtl *con)
{
    TPoint size = tv_conctl_get_size(con);
    if (ncurdisp_initialized)
    {
        resize_term(size.y, size.x);
        tv_ansi_writer_reset(&ncurdisp_writer);
    }
    return size;
}

int tv_ncurdisp_get_color_count(void)
{
    if (ncurdisp_initialized)
        return COLORS;
    return 0;
}

void tv_ncurdisp_clear_screen(void)
{
    if (ncurdisp_initialized)
        tv_ansi_writer_clear_screen(&ncurdisp_writer);
}

void tv_ncurdisp_set_caret_size(int size)
{
    if (ncurdisp_initialized)
        curs_set(size > 0 ? (size == 100 ? 2 : 1) : 0);
}

void tv_ncurdisp_flush(void)
{
    if (ncurdisp_initialized)
        tv_ansi_writer_flush(&ncurdisp_writer);
}

#endif /* HAVE_NCURSES */
