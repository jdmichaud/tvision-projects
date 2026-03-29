/*------------------------------------------------------------*/
/* filename - terminal.c                                     */
/*                                                           */
/* Terminal backend - wires ConsoleCtl, AnsiScreenWriter,    */
/* and termio parser to the application framework.           */
/*                                                           */
/* Faithfully ported from the C++ tvision implementation:    */
/*   - ncursinp.cpp  (NcursesInput)                          */
/*   - ncurdisp.cpp  (NcursesDisplay)                        */
/*   - termio.cpp    (TermIO::mouseOn/Off, keyModsOn/Off)    */
/*   - platform.cpp  (Platform::createConsole)                */
/*------------------------------------------------------------*/

#include <tvision/internal/terminal.h>
#include <tvision/internal/debuglog.h>
#include <tvision/tv.h>
#include <tvision/ttext.h>
#include <tvision/internal/conctl.h>
#include <tvision/internal/ansiwrit.h>
#include <tvision/internal/termio.h>

#include <stdlib.h>
#include <string.h>
#include <stdio.h>

#ifndef _WIN32
#include <unistd.h>
#include <fcntl.h>
#include <sys/select.h>
#include <sys/ioctl.h>
#include <signal.h>
#endif

#ifdef HAVE_NCURSES
#include <curses.h>
#endif

/* Global singleton */
TerminalBackend g_term;

/* Flag set when SIGWINCH is detected and screen size has changed.
 * Checked by tv_terminal_get_key_event to emit cmScreenChanged. */
static volatile sig_atomic_t g_screen_changed = 0;

/* Direct ASAN/UBSan output to files so they're readable even when
 * ncurses has the terminal in raw/alternate-screen mode.
 * These weak symbols are picked up by the sanitizer runtime at startup. */
const char * __attribute__((weak)) __asan_default_options(void)
{
    return "detect_leaks=0:log_path=/tmp/tvision-asan";
}

const char * __attribute__((weak)) __ubsan_default_options(void)
{
    return "log_path=/tmp/tvision-ubsan";
}
/* Pending new dimensions — stored here until the buffer is reallocated.
 * Non-static because tscreen_set_video_mode accesses them. */
ushort g_pending_width = 0;
ushort g_pending_height = 0;

/* ---- Crash handler: restore terminal on fatal signals ---- */

#ifndef _WIN32
static void crash_restore_terminal(int sig)
{
    /* Raw write — safe in signal context */
    static const char seq[] =
        "\033[?25h"      /* show cursor */
        "\033[0m"        /* reset attributes */
        "\033[?1002l"    /* disable mouse */
        "\033[?1006l"    /* disable SGR mouse */
        "\033[?1049l";   /* leave alternate screen */
    (void)!write(STDERR_FILENO, seq, sizeof(seq) - 1);

    /* Restore termios */
    if (g_term.termiosSet)
        tcsetattr(STDIN_FILENO, TCSANOW, &g_term.origTermios);

    /* Re-raise with default handler */
    signal(sig, SIG_DFL);
    raise(sig);
}

static void install_crash_handlers(void)
{
    struct sigaction sa;
    memset(&sa, 0, sizeof(sa));
    sa.sa_handler = crash_restore_terminal;
    sa.sa_flags = SA_RESETHAND;
    sigaction(SIGABRT, &sa, NULL);
    sigaction(SIGSEGV, &sa, NULL);
    sigaction(SIGBUS, &sa, NULL);
}
#endif

/* ---- SIGWINCH handling ---- */

#ifndef _WIN32
static volatile sig_atomic_t g_sigwinch_received = 0;

static void sigwinch_handler(int sig)
{
    (void)sig;
    g_sigwinch_received = 1;
}

static void install_sigwinch_handler(void)
{
    struct sigaction sa;
    memset(&sa, 0, sizeof(sa));
    sa.sa_handler = sigwinch_handler;
    sa.sa_flags = SA_RESTART;
    sigaction(SIGWINCH, &sa, NULL);
}
#endif

/* ---- Raw mode (non-ncurses fallback) ---- */

#if !defined(_WIN32) && !defined(HAVE_NCURSES)
static void enter_raw_mode(TerminalBackend *tb)
{
    struct termios raw;
    int fd = tv_conctl_in(tb->con);

    if (tcgetattr(fd, &tb->origTermios) == 0)
        tb->termiosSet = True;

    raw = tb->origTermios;
    raw.c_iflag &= (unsigned)~(BRKINT | ICRNL | INPCK | ISTRIP | IXON);
    raw.c_oflag &= (unsigned)~(OPOST);
    raw.c_cflag |= CS8;
    raw.c_lflag &= (unsigned)~(ECHO | ICANON | IEXTEN | ISIG);
    raw.c_cc[VMIN] = 0;
    raw.c_cc[VTIME] = 0;
    tcsetattr(fd, TCSAFLUSH, &raw);
}

static void leave_raw_mode(TerminalBackend *tb)
{
    if (tb->termiosSet)
    {
        int fd = tv_conctl_in(tb->con);
        tcsetattr(fd, TCSAFLUSH, &tb->origTermios);
    }
}
#endif

/* ---- Terminal mode sequences (matching C++ TermIO) ---- */

#ifndef _WIN32

/* From C++ TermIO::mouseOn - enable mouse tracking directly */
static void termio_mouse_on(ConsoleCtl *con)
{
    static const char seq[] =
        "\x1B[?1001s"  /* Save old highlight mouse reporting */
        "\x1B[?1000h"  /* Enable mouse reporting */
        "\x1B[?1002h"  /* Enable mouse drag reporting */
        "\x1B[?1006h"; /* Enable SGR extended mouse reporting */
    tv_conctl_write(con, seq, sizeof(seq) - 1);
}

/* From C++ TermIO::mouseOff */
static void termio_mouse_off(ConsoleCtl *con)
{
    static const char seq[] =
        "\x1B[?1006l"  /* Disable SGR extended mouse reporting */
        "\x1B[?1002l"  /* Disable mouse drag reporting */
        "\x1B[?1000l"  /* Disable mouse reporting */
        "\x1B[?1001r"; /* Restore old highlight mouse reporting */
    tv_conctl_write(con, seq, sizeof(seq) - 1);
}

/* From C++ TermIO::keyModsOn */
static void termio_key_mods_on(ConsoleCtl *con)
{
    char buf[512];

    strcpy(buf,
        "\x1B[?1036s"          /* Save metaSendsEscape (XTerm) */
        "\x1B[?1036h"          /* Enable metaSendsEscape (XTerm) */
        "\x1B[?2004s"          /* Save bracketed paste */
        "\x1B[?2004h"          /* Enable bracketed paste */
        "\x1B[>4;1m"           /* Enable modifyOtherKeys (XTerm) */
        "\x1B[>5u"             /* Disambiguate escape codes (Kitty) */
        "\x1B[?9001h"          /* Enable win32-input-mode (Conpty) */
        "\x1B_far2l1\x1B\\"   /* Enable far2l terminal extensions */
    );

    {
        char *term = getenv("TERM");
        if (term)
        {
            if (strstr(term, "alacritty") || strstr(term, "foot"))
                strcat(buf, "\x1B]52;;?\x07");
            else
                strcat(buf,
                    "\x1BP+q6b697474792d71756572792d636c6970626f6172645f636f6e74726f6c\x1B\\"
                    "\x1B]60\x1B\\");
        }
    }

    /* Clear screen to prevent any unrecognized sequences from showing */
    strcat(buf, "\x1B[2J");

    tv_conctl_write(con, buf, strlen(buf));
}

/* From C++ TermIO::keyModsOff */
static void termio_key_mods_off(ConsoleCtl *con)
{
    static const char seq[] =
        "\x1B_far2l0\x1B\\"   /* Disable far2l */
        "\x1B[?9001l"          /* Disable win32-input-mode (Conpty) */
        "\x1B[<u"              /* Restore previous keyboard mode (Kitty) */
        "\x1B[>4m"             /* Reset modifyOtherKeys (XTerm) */
        "\x1B[?2004l"          /* Disable bracketed paste */
        "\x1B[?2004r"          /* Restore bracketed paste */
        "\x1B[?1036r";         /* Restore metaSendsEscape (XTerm) */
    tv_conctl_write(con, seq, sizeof(seq) - 1);
}

#endif /* !_WIN32 */

/* ---- Lifecycle ---- */

void tv_terminal_init(void)
{
    if (g_term.initialized) return;
    memset(&g_term, 0, sizeof(g_term));

#ifndef _WIN32
    install_crash_handlers();
#endif
    g_term.con = tv_conctl_get_instance();

#ifndef _WIN32
    {
        TermCap termcap;
        TPoint sz;

#ifdef HAVE_NCURSES
        /* Initialize ncurses via newterm() using the console file handles
         * (matching C++ NcursesDisplay::create) */
        g_term.ncursesTerm = newterm(NULL,
                                     tv_conctl_fout(g_term.con),
                                     tv_conctl_fin(g_term.con));
        if (!g_term.ncursesTerm)
        {
            const char *termEnv = getenv("TERM");
            if (!termEnv) termEnv = "";
            fprintf(stderr,
                    "Cannot initialize Ncurses: 'newterm' failed (TERM is '%s').\n",
                    termEnv);
            exit(1);
        }

        /* Enable colors (matching C++ NcursesDisplay::create) */
        if (has_colors())
        {
            start_color();
            use_default_colors();
        }
        /* Refresh so first getch() doesn't implicitly refresh */
        wrefresh(stdscr);

        /* Save original termios before ncurses changes it further */
        {
            int fd = tv_conctl_in(g_term.con);
            if (tcgetattr(fd, &g_term.origTermios) == 0)
                g_term.termiosSet = True;
        }

        /* Set ncurses input modes (matching C++ NcursesInput constructor) */
        raw();
        noecho();
        nonl();
        keypad(stdscr, TRUE);
        /* Enable ncurses mouse event reporting so getmouse() works when
         * ncurses intercepts SGR/X10 mouse sequences and returns KEY_MOUSE.
         * Without this, getmouse() may return ERR on some ncurses versions. */
        /* Do NOT call mousemask() — we handle mouse events ourselves via
         * termio_parse_event (SGR mouse protocol), matching the C++ approach.
         * If we let ncurses handle mouse, it intercepts the SGR sequences
         * and returns KEY_MOUSE with BUTTON1_CLICKED instead of PRESSED,
         * which doesn't work well with Turbo Vision's press/drag/release model. */
        /* mousemask(ALL_MOUSE_EVENTS | REPORT_MOUSE_POSITION, NULL); */
        /* readTimeoutMs=10: makes getch practically non-blocking, but gives
         * ncurses enough time to read multi-byte escape sequences. */
        wtimeout(stdscr, 10);
        /* Low ESCDELAY for responsive Alt-key detection. The C++ version
         * uses getenv("ESCDELAY") with default 10. */
        {
            const char *escdelay_env = getenv("ESCDELAY");
            int escdelay_val = 10;
            if (escdelay_env && escdelay_env[0])
                escdelay_val = atoi(escdelay_env);
            if (escdelay_val < 1) escdelay_val = 10;
            set_escdelay(escdelay_val);
        }

        g_term.ncursesInitialized = True;
#else
        enter_raw_mode(&g_term);
#endif /* HAVE_NCURSES */

        install_sigwinch_handler();

        /* Enable keyboard modifier tracking and mouse
         * (matching C++ NcursesInput constructor which calls
         *  TermIO::keyModsOn and TermIO::mouseOn) */
        termio_key_mods_on(g_term.con);
        termio_mouse_on(g_term.con);

        /* Initialize ANSI writer */
        termcap = tv_termcap_get_display_capabilities(g_term.con, NULL);
        tv_ansi_writer_init(&g_term.writer, g_term.con, termcap);
        g_term.writerInitialized = True;

        /* Get terminal size */
        sz = tv_conctl_get_size(g_term.con);
        if (sz.x > 0 && sz.y > 0)
        {
            tscreen_screen_width = (ushort)sz.x;
            tscreen_screen_height = (ushort)sz.y;
        }

    }
#endif

    g_term.initialized = True;

    /* Hide cursor once at init — it stays hidden until destroy restores it.
     * The C++ version tracks caretSize and only shows the cursor for views
     * with sfCursorVis (e.g., text editor). */
    tv_conctl_write(g_term.con, "\033[?25l", 6);

    tv_debug_log_open();
}

void tv_terminal_destroy(void)
{
    if (!g_term.initialized) return;
    tv_debug_log_close();

#ifndef _WIN32
    if (g_term.writerInitialized)
    {
        tv_ansi_writer_destroy(&g_term.writer);
        g_term.writerInitialized = False;
    }

    /* Restore terminal state: show cursor, reset attributes, leave alt screen */
    tv_conctl_write(g_term.con, "\033[?25h", 6);   /* show cursor */
    tv_conctl_write(g_term.con, "\033[0m", 4);      /* reset attributes */

    /* Disable mouse and key mods (matching C++ NcursesInput destructor
     * which calls TermIO::mouseOff and TermIO::keyModsOff) */
    termio_mouse_off(g_term.con);
    termio_key_mods_off(g_term.con);

#ifdef HAVE_NCURSES
    if (g_term.ncursesInitialized)
    {
        endwin();
        if (g_term.ncursesTerm)
            delscreen(g_term.ncursesTerm);
        g_term.ncursesTerm = NULL;
        g_term.ncursesInitialized = False;
    }
#else
    leave_raw_mode(&g_term);
#endif
#endif

    free(g_term.prevBuf);
    g_term.prevBuf = NULL;

    tv_conctl_destroy_instance();
    g_term.initialized = False;
}

void tv_terminal_suspend(void)
{
#ifndef _WIN32
    /* Disable mouse and key mods before suspending */
    termio_mouse_off(g_term.con);
    termio_key_mods_off(g_term.con);

    if (g_term.writerInitialized)
    {
        tv_conctl_write(g_term.con, "\033[0m", 4);
        tv_conctl_write(g_term.con, "\033[?25h", 6);    /* show cursor */
    }

#ifdef HAVE_NCURSES
    if (g_term.ncursesInitialized)
        endwin();
#else
    leave_raw_mode(&g_term);
#endif
#endif
}

void tv_terminal_resume(void)
{
#ifndef _WIN32
#ifdef HAVE_NCURSES
    if (g_term.ncursesInitialized)
    {
        /* Restore ncurses state */
        refresh();
        raw();
        noecho();
        nonl();
        keypad(stdscr, TRUE);
        wtimeout(stdscr, 10);
    }
#else
    enter_raw_mode(&g_term);
#endif

    /* Re-enable key mods and mouse */
    termio_key_mods_on(g_term.con);
    termio_mouse_on(g_term.con);

    if (g_term.writerInitialized)
        tv_ansi_writer_reset(&g_term.writer);
#endif
}

/* ---- Screen flushing ---- */

void tv_terminal_flush_screen(void)
{
#ifndef _WIN32
    int y, x;
    TScreenCell *buf;
    int w, h;

    if (!g_term.writerInitialized) return;
    if (!tscreen_screen_buffer) return;

    buf = tscreen_screen_buffer;
    w = tscreen_screen_width;
    h = tscreen_screen_height;

    /* Check if the terminal was resized */
    if (g_sigwinch_received)
    {
        TPoint sz = tv_conctl_get_size(g_term.con);
        g_sigwinch_received = 0;
        if (sz.x > 0 && sz.y > 0 &&
            ((ushort)sz.x != tscreen_screen_width ||
             (ushort)sz.y != tscreen_screen_height))
        {
#ifdef HAVE_NCURSES
            /* Tell ncurses about the new terminal size */
            resize_term(sz.y, sz.x);
#endif
            /* Store the new dimensions for tscreen_set_video_mode to use.
             * Do NOT update tscreen_screen_width/height yet — the screen
             * buffer is still the old size. If we update the dimensions now,
             * the flush loop would iterate beyond the buffer bounds. */
            g_pending_width = (ushort)sz.x;
            g_pending_height = (ushort)sz.y;

            /* Signal that a cmScreenChanged event should be emitted
             * on the next call to tv_terminal_get_key_event. */
            g_screen_changed = 1;

            /* Skip this flush; the buffer is stale and will be
             * reallocated when tprogram_set_screen_mode runs. */
            return;
        }
    }

    for (y = 0; y < h; y++)
    {
        TScreenCell *rowBuf = &buf[y * w];
        TScreenCell *rowPrev = g_term.prevBuf ? &g_term.prevBuf[y * w] : NULL;

        /* Skip entire row if unchanged (fast row-level damage check) */
        if (rowPrev && memcmp(rowBuf, rowPrev, (size_t)w * sizeof(TScreenCell)) == 0)
            continue;

        for (x = 0; x < w; x++)
        {
            TScreenCell *cell = &rowBuf[x];
            TScreenCell *prev = rowPrev ? &rowPrev[x] : NULL;
            TStringView text;
            Boolean isWide = tcellchar_is_wide(&cell->_ch);
            Boolean isTrail = tcellchar_is_wide_char_trail(&cell->_ch);
            TPoint pos;

            if (isTrail) continue;

            /* Skip unchanged cells */
            if (prev && memcmp(cell, prev, sizeof(TScreenCell)) == 0)
                continue;

            text = tcellchar_get_text(&cell->_ch);

            /* Convert single-byte non-ASCII (CP437) to UTF-8 */
            if (text.len == 1)
            {
                unsigned char c = (unsigned char)text.str[0];
                if (c == 0)
                    text = tv_sv(" ");
                else if (c < 0x20 || c >= 0x7F)
                    text = ttext_from_codepage((char)c);
            }
            else if (text.len == 0)
            {
                text = tv_sv(" ");
            }

            /* tv_ansi_writer_write_cell already handles cursor auto-advance:
             * consecutive cells on the same row skip cursor positioning
             * because caretPos.x tracks the expected next column. */
            pos.x = x;
            pos.y = y;
            tv_ansi_writer_write_cell(&g_term.writer, pos, text,
                                       cell->attr, isWide);
        }
    }

    /* Copy current buffer for next-frame diff */
    {
        size_t sz = (size_t)w * h * sizeof(TScreenCell);
        if (!g_term.prevBuf)
            g_term.prevBuf = (TScreenCell *)malloc(sz);
        if (g_term.prevBuf)
            memcpy(g_term.prevBuf, buf, sz);
    }

    tv_ansi_writer_flush(&g_term.writer);
#endif
}

/* ---- Input ---- */

#ifndef _WIN32

/* Table for non-printable ASCII (control characters 0..31 and DEL=127).
 * Matches C++ fromNonPrintableAscii[32] exactly. */
static KeyDownEvent from_non_printable_ascii(int ch)
{
    KeyDownEvent kd;
    memset(&kd, 0, sizeof(kd));

    switch (ch)
    {
        case 0:    /* ^@ NUL */
                   kd.charScan.charCode = '@';
                   kd.controlKeyState = kbLeftCtrl;
                   kd.text[0] = '@'; kd.textLength = 1;
                   break;
        case 1:    kd.keyCode = kbCtrlA; kd.controlKeyState = kbLeftCtrl; break;
        case 2:    kd.keyCode = kbCtrlB; kd.controlKeyState = kbLeftCtrl; break;
        case 3:    kd.keyCode = kbCtrlC; kd.controlKeyState = kbLeftCtrl; break;
        case 4:    kd.keyCode = kbCtrlD; kd.controlKeyState = kbLeftCtrl; break;
        case 5:    kd.keyCode = kbCtrlE; kd.controlKeyState = kbLeftCtrl; break;
        case 6:    kd.keyCode = kbCtrlF; kd.controlKeyState = kbLeftCtrl; break;
        case 7:    kd.keyCode = kbCtrlG; kd.controlKeyState = kbLeftCtrl; break;
        case 8:    kd.keyCode = kbBack;  break;  /* ^H Backspace */
        case 9:    kd.keyCode = kbTab;   break;  /* ^I Tab */
        case 10:   kd.keyCode = kbEnter; break;  /* ^J Line Feed */
        case 11:   kd.keyCode = kbCtrlK; kd.controlKeyState = kbLeftCtrl; break;
        case 12:   kd.keyCode = kbCtrlL; kd.controlKeyState = kbLeftCtrl; break;
        case 13:   kd.keyCode = kbEnter; break;  /* ^M Carriage Return */
        case 14:   kd.keyCode = kbCtrlN; kd.controlKeyState = kbLeftCtrl; break;
        case 15:   kd.keyCode = kbCtrlO; kd.controlKeyState = kbLeftCtrl; break;
        case 16:   kd.keyCode = kbCtrlP; kd.controlKeyState = kbLeftCtrl; break;
        case 17:   kd.keyCode = kbCtrlQ; kd.controlKeyState = kbLeftCtrl; break;
        case 18:   kd.keyCode = kbCtrlR; kd.controlKeyState = kbLeftCtrl; break;
        case 19:   kd.keyCode = kbCtrlS; kd.controlKeyState = kbLeftCtrl; break;
        case 20:   kd.keyCode = kbCtrlT; kd.controlKeyState = kbLeftCtrl; break;
        case 21:   kd.keyCode = kbCtrlU; kd.controlKeyState = kbLeftCtrl; break;
        case 22:   kd.keyCode = kbCtrlV; kd.controlKeyState = kbLeftCtrl; break;
        case 23:   kd.keyCode = kbCtrlW; kd.controlKeyState = kbLeftCtrl; break;
        case 24:   kd.keyCode = kbCtrlX; kd.controlKeyState = kbLeftCtrl; break;
        case 25:   kd.keyCode = kbCtrlY; kd.controlKeyState = kbLeftCtrl; break;
        case 26:   kd.keyCode = kbCtrlZ; kd.controlKeyState = kbLeftCtrl; break;
        /* 27 (ESC) handled separately by NcursesInput */
        case 27:   kd.keyCode = kbEsc; break;
        case 28:   kd.charScan.charCode = '\\';
                   kd.controlKeyState = kbLeftCtrl;
                   kd.text[0] = '\\'; kd.textLength = 1; break;
        case 29:   kd.charScan.charCode = ']';
                   kd.controlKeyState = kbLeftCtrl;
                   kd.text[0] = ']'; kd.textLength = 1; break;
        case 30:   kd.charScan.charCode = '^';
                   kd.controlKeyState = kbLeftCtrl;
                   kd.text[0] = '^'; kd.textLength = 1; break;
        case 31:   kd.charScan.charCode = '_';
                   kd.controlKeyState = kbLeftCtrl;
                   kd.text[0] = '_'; kd.textLength = 1; break;
        case 127:  kd.keyCode = kbBack;  break;  /* DEL */
        default:   kd.keyCode = kbNoKey; break;
    }
    return kd;
}

#ifdef HAVE_NCURSES

/* ---- Ncurses-based input (matching C++ NcursesInput exactly) ---- */

/* NcursesInputGetter: wraps wgetch(stdscr).
 * Matches C++ NcursesInputGetter. */
typedef struct {
    InputGetter base;
    size_t pendingCount;
} NcursesInputGetter;

static int ncurses_getter_get(InputGetter *self)
{
    NcursesInputGetter *ig = (NcursesInputGetter *)self;
    int k = wgetch(stdscr);
    if (ig->pendingCount > 0)
        --ig->pendingCount;
    return k != ERR ? k : -1;
}

static void ncurses_getter_unget(InputGetter *self, int ch)
{
    NcursesInputGetter *ig = (NcursesInputGetter *)self;
    if (ungetch(ch) != ERR)
        ++ig->pendingCount;
}

static NcursesInputGetter g_ncurses_getter;

/* readTimeoutMs matches C++ NcursesInput::readTimeoutMs = 10 */
#define READ_TIMEOUT_MS 10

/* Get a character in non-blocking mode (0 timeout).
 * Matches C++ NcursesInput::getChNb(). */
static int ncurses_get_ch_nb(void)
{
    int k;
    wtimeout(stdscr, 0);
    k = g_ncurses_getter.base.get(&g_ncurses_getter.base);
    wtimeout(stdscr, READ_TIMEOUT_MS);
    return k;
}

/* Map ncurses key codes to tvision KeyDownEvent.
 * Matches C++ fromCursesKeyCode map. Returns True if recognized. */
static Boolean from_curses_key_code(int k, KeyDownEvent *kd)
{
    memset(kd, 0, sizeof(*kd));

    /* Arrow keys */
    if (k == KEY_DOWN)  { kd->keyCode = kbDown;  return True; }
    if (k == KEY_UP)    { kd->keyCode = kbUp;    return True; }
    if (k == KEY_LEFT)  { kd->keyCode = kbLeft;  return True; }
    if (k == KEY_RIGHT) { kd->keyCode = kbRight; return True; }

    /* Navigation */
    if (k == KEY_HOME)  { kd->keyCode = kbHome;  return True; }
    if (k == KEY_END)   { kd->keyCode = kbEnd;   return True; }
    if (k == KEY_NPAGE) { kd->keyCode = kbPgDn;  return True; }
    if (k == KEY_PPAGE) { kd->keyCode = kbPgUp;  return True; }

    /* Editing */
    if (k == KEY_BACKSPACE) { kd->keyCode = kbBack; return True; }
    if (k == KEY_DC)    { kd->keyCode = kbDel;   return True; }
    if (k == KEY_IC)    { kd->keyCode = kbIns;   return True; }
    if (k == KEY_ENTER) { kd->keyCode = kbEnter; return True; }
    if (k == KEY_BTAB)  { kd->keyCode = kbShiftTab; kd->controlKeyState = kbShift; return True; }

    /* Shifted arrow/nav */
    if (k == KEY_SF)    { kd->keyCode = kbDown;  kd->controlKeyState = kbShift; return True; }
    if (k == KEY_SR)    { kd->keyCode = kbUp;    kd->controlKeyState = kbShift; return True; }
    if (k == KEY_SDC)   { kd->keyCode = kbShiftDel; kd->controlKeyState = kbShift; return True; }
    if (k == KEY_SEND)  { kd->keyCode = kbEnd;   kd->controlKeyState = kbShift; return True; }
    if (k == KEY_SHOME) { kd->keyCode = kbHome;  kd->controlKeyState = kbShift; return True; }
    if (k == KEY_SIC)   { kd->keyCode = kbShiftIns; kd->controlKeyState = kbShift; return True; }
    if (k == KEY_SLEFT) { kd->keyCode = kbLeft;  kd->controlKeyState = kbShift; return True; }
    if (k == KEY_SRIGHT){ kd->keyCode = kbRight; kd->controlKeyState = kbShift; return True; }
    if (k == KEY_SNEXT) { kd->keyCode = kbPgDn;  kd->controlKeyState = kbShift; return True; }
    if (k == KEY_SPREVIOUS) { kd->keyCode = kbPgUp; kd->controlKeyState = kbShift; return True; }

    /* Suspend */
    if (k == KEY_SUSPEND) { kd->keyCode = kbCtrlZ; kd->controlKeyState = kbLeftCtrl; return True; }

    /* Keypad */
    if (k == KEY_A1)    { kd->keyCode = kbHome;  return True; }
    if (k == KEY_A3)    { kd->keyCode = kbPgUp;  return True; }
    if (k == KEY_C1)    { kd->keyCode = kbEnd;   return True; }
    if (k == KEY_C3)    { kd->keyCode = kbPgDn;  return True; }

    /* Function keys F1-F12 */
    if (k >= KEY_F0 + 1 && k <= KEY_F0 + 12)
    {
        static const ushort fkeys[12] = {
            kbF1, kbF2, kbF3, kbF4, kbF5, kbF6,
            kbF7, kbF8, kbF9, kbF10, kbF11, kbF12
        };
        kd->keyCode = fkeys[k - KEY_F0 - 1];
        return True;
    }
    /* Shift+F1-F12 */
    if (k >= KEY_F0 + 13 && k <= KEY_F0 + 24)
    {
        static const ushort sfkeys[12] = {
            kbShiftF1, kbShiftF2, kbShiftF3, kbShiftF4, kbShiftF5, kbShiftF6,
            kbShiftF7, kbShiftF8, kbShiftF9, kbShiftF10, kbShiftF11, kbShiftF12
        };
        kd->keyCode = sfkeys[k - KEY_F0 - 13];
        kd->controlKeyState = kbShift;
        return True;
    }
    /* Ctrl+F1-F12 */
    if (k >= KEY_F0 + 25 && k <= KEY_F0 + 36)
    {
        static const ushort cfkeys[12] = {
            kbCtrlF1, kbCtrlF2, kbCtrlF3, kbCtrlF4, kbCtrlF5, kbCtrlF6,
            kbCtrlF7, kbCtrlF8, kbCtrlF9, kbCtrlF10, kbCtrlF11, kbCtrlF12
        };
        kd->keyCode = cfkeys[k - KEY_F0 - 25];
        kd->controlKeyState = kbLeftCtrl;
        return True;
    }
    /* Ctrl+Shift+F1-F12 */
    if (k >= KEY_F0 + 37 && k <= KEY_F0 + 48)
    {
        static const ushort csfkeys[12] = {
            kbCtrlF1, kbCtrlF2, kbCtrlF3, kbCtrlF4, kbCtrlF5, kbCtrlF6,
            kbCtrlF7, kbCtrlF8, kbCtrlF9, kbCtrlF10, kbCtrlF11, kbCtrlF12
        };
        kd->keyCode = csfkeys[k - KEY_F0 - 37];
        kd->controlKeyState = kbShift | kbLeftCtrl;
        return True;
    }
    /* Alt+F1-F12 */
    if (k >= KEY_F0 + 49 && k <= KEY_F0 + 60)
    {
        static const ushort afkeys[12] = {
            kbAltF1, kbAltF2, kbAltF3, kbAltF4, kbAltF5, kbAltF6,
            kbAltF7, kbAltF8, kbAltF9, kbAltF10, kbAltF11, kbAltF12
        };
        kd->keyCode = afkeys[k - KEY_F0 - 49];
        kd->controlKeyState = kbLeftAlt;
        return True;
    }

    return False;
}

/* Map ncurses "high keys" (identified by name string) to tvision keys.
 * Matches C++ fromCursesHighKey map. */
typedef struct {
    const char *name;
    ushort keyCode;
    ushort controlKeyState;
    char textChar;  /* non-zero if it produces text */
} HighKeyEntry;

static const HighKeyEntry high_key_table[] = {
    /* Alt+nav */
    { "kDC3",  kbAltDel,    kbLeftAlt, 0 },
    { "kEND3", kbAltEnd,    kbLeftAlt, 0 },
    { "kHOM3", kbAltHome,   kbLeftAlt, 0 },
    { "kIC3",  kbAltIns,    kbLeftAlt, 0 },
    { "kLFT3", kbAltLeft,   kbLeftAlt, 0 },
    { "kNXT3", kbAltPgDn,   kbLeftAlt, 0 },
    { "kPRV3", kbAltPgUp,   kbLeftAlt, 0 },
    { "kRIT3", kbAltRight,  kbLeftAlt, 0 },
    { "kUP3",  kbAltUp,     kbLeftAlt, 0 },
    { "kDN3",  kbAltDown,   kbLeftAlt, 0 },
    /* Shift+Alt+nav */
    { "kDC4",  kbAltDel,    kbShift | kbLeftAlt, 0 },
    { "kEND4", kbAltEnd,    kbShift | kbLeftAlt, 0 },
    { "kHOM4", kbAltHome,   kbShift | kbLeftAlt, 0 },
    { "kIC4",  kbAltIns,    kbShift | kbLeftAlt, 0 },
    { "kLFT4", kbAltLeft,   kbShift | kbLeftAlt, 0 },
    { "kNXT4", kbAltPgDn,   kbShift | kbLeftAlt, 0 },
    { "kPRV4", kbAltPgUp,   kbShift | kbLeftAlt, 0 },
    { "kRIT4", kbAltRight,  kbShift | kbLeftAlt, 0 },
    { "kUP4",  kbAltUp,     kbShift | kbLeftAlt, 0 },
    { "kDN4",  kbAltDown,   kbShift | kbLeftAlt, 0 },
    /* Ctrl+nav */
    { "kDC5",  kbCtrlDel,   kbLeftCtrl, 0 },
    { "kEND5", kbCtrlEnd,   kbLeftCtrl, 0 },
    { "kHOM5", kbCtrlHome,  kbLeftCtrl, 0 },
    { "kIC5",  kbCtrlIns,   kbLeftCtrl, 0 },
    { "kLFT5", kbCtrlLeft,  kbLeftCtrl, 0 },
    { "kNXT5", kbCtrlPgDn,  kbLeftCtrl, 0 },
    { "kPRV5", kbCtrlPgUp,  kbLeftCtrl, 0 },
    { "kRIT5", kbCtrlRight, kbLeftCtrl, 0 },
    { "kUP5",  kbCtrlUp,    kbLeftCtrl, 0 },
    { "kDN5",  kbCtrlDown,  kbLeftCtrl, 0 },
    /* Ctrl+Shift+nav */
    { "kDC6",  kbCtrlDel,   kbLeftCtrl | kbShift, 0 },
    { "kEND6", kbCtrlEnd,   kbLeftCtrl | kbShift, 0 },
    { "kHOM6", kbCtrlHome,  kbLeftCtrl | kbShift, 0 },
    { "kIC6",  kbCtrlIns,   kbLeftCtrl | kbShift, 0 },
    { "kLFT6", kbCtrlLeft,  kbLeftCtrl | kbShift, 0 },
    { "kNXT6", kbCtrlPgDn,  kbLeftCtrl | kbShift, 0 },
    { "kPRV6", kbCtrlPgUp,  kbLeftCtrl | kbShift, 0 },
    { "kRIT6", kbCtrlRight, kbLeftCtrl | kbShift, 0 },
    { "kUP6",  kbCtrlUp,    kbLeftCtrl | kbShift, 0 },
    { "kDN6",  kbCtrlDown,  kbLeftCtrl | kbShift, 0 },
    /* Ctrl+Alt+nav */
    { "kDC7",  kbAltDel,    kbLeftCtrl | kbLeftAlt, 0 },
    { "kEND7", kbAltEnd,    kbLeftCtrl | kbLeftAlt, 0 },
    { "kHOM7", kbAltHome,   kbLeftCtrl | kbLeftAlt, 0 },
    { "kIC7",  kbAltIns,    kbLeftCtrl | kbLeftAlt, 0 },
    { "kLFT7", kbAltLeft,   kbLeftCtrl | kbLeftAlt, 0 },
    { "kNXT7", kbAltPgDn,   kbLeftCtrl | kbLeftAlt, 0 },
    { "kPRV7", kbAltPgUp,   kbLeftCtrl | kbLeftAlt, 0 },
    { "kRIT7", kbAltRight,  kbLeftCtrl | kbLeftAlt, 0 },
    { "kUP7",  kbAltUp,     kbLeftCtrl | kbLeftAlt, 0 },
    { "kDN7",  kbAltDown,   kbLeftCtrl | kbLeftAlt, 0 },
    /* Keypad keys (produce text) */
    { "kpCMA", '+',         0, '+' },
    { "kpADD", '+',         0, '+' },
    { "kpSUB", '-',         0, '-' },
    { "kpMUL", '*',         0, '*' },
    { "kpDIV", '/',         0, '/' },
    { "kpZRO", '0',         0, '0' },
    { "kpDOT", '.',         0, '.' },
    /* Additional arrow aliases */
    { "ka2",   kbUp,        0, 0 },
    { "kb1",   kbLeft,      0, 0 },
    { "kb3",   kbRight,     0, 0 },
    { "kc2",   kbDown,      0, 0 },
    { NULL, 0, 0, 0 }  /* sentinel */
};

/* Look up a high key by its ncurses name string */
static Boolean from_curses_high_key(const char *name, KeyDownEvent *kd)
{
    const HighKeyEntry *entry;
    memset(kd, 0, sizeof(*kd));

    for (entry = high_key_table; entry->name != NULL; entry++)
    {
        if (strcmp(name, entry->name) == 0)
        {
            kd->keyCode = entry->keyCode;
            kd->controlKeyState = entry->controlKeyState;
            if (entry->textChar)
            {
                kd->text[0] = entry->textChar;
                kd->textLength = 1;
            }
            return True;
        }
    }
    return False;
}

/* Utf8BytesLeft - matches C++ Utf8BytesLeft */
static int utf8_bytes_left(char first_byte)
{
    unsigned char uc = (unsigned char)first_byte;
    if ((uc & 0xE0) == 0xC0) return 1;
    if ((uc & 0xF0) == 0xE0) return 2;
    if ((uc & 0xF8) == 0xF0) return 3;
    return 0;
}

/* Read remaining bytes of a UTF-8 character from ncurses.
 * Matches C++ NcursesInput::readUtf8Char. */
static void read_utf8_char(int keys[4], int *num_keys)
{
    int i;
    *num_keys += utf8_bytes_left((char)keys[0]);
    for (i = 1; i < *num_keys; ++i)
    {
        int c = g_ncurses_getter.base.get(&g_ncurses_getter.base);
        if (c == -1)
        {
            *num_keys = i;
            break;
        }
        keys[i] = c;
    }
}

/* Parse an ncurses mouse event into a TEvent.
 * Matches C++ NcursesInput::parseCursesMouse. */
static Boolean parse_curses_mouse(TEvent *ev, InputState *state)
{
    MEVENT mevent;
    if (getmouse(&mevent) == OK)
    {
        TV_LOG("  getmouse OK: x=%d y=%d bstate=0x%lX\n",
               mevent.x, mevent.y, (unsigned long)mevent.bstate);
        ev->what = evMouse;
        memset(&ev->mouse, 0, sizeof(ev->mouse));
        ev->mouse.where.x = (short)mevent.x;
        ev->mouse.where.y = (short)mevent.y;

        /* Simple PRESSED/RELEASED handling — ncurses mouse is disabled,
         * so this path is only used as a fallback if getmouse() somehow
         * succeeds without mousemask(). Normally mouse events come through
         * termio_parse_event (SGR protocol) in step 1 instead. */
        if (mevent.bstate & BUTTON1_PRESSED)
            state->buttons |= mbLeftButton;
        if (mevent.bstate & BUTTON1_RELEASED)
            state->buttons &= ~mbLeftButton;
        if (mevent.bstate & BUTTON2_PRESSED)
            state->buttons |= mbMiddleButton;
        if (mevent.bstate & BUTTON2_RELEASED)
            state->buttons &= ~mbMiddleButton;
        if (mevent.bstate & BUTTON3_PRESSED)
            state->buttons |= mbRightButton;
        if (mevent.bstate & BUTTON3_RELEASED)
            state->buttons &= ~mbRightButton;
        ev->mouse.buttons = state->buttons;

#if NCURSES_MOUSE_VERSION > 1
        if (mevent.bstate & BUTTON4_PRESSED)
            ev->mouse.wheel = mwUp;
        else if (mevent.bstate & BUTTON5_PRESSED)
            ev->mouse.wheel = mwDown;
#endif
        return True;
    }
    else
    {
        /* Ncurses consumed \x1B[< (SGR prefix) or \x1B[M (X10 prefix)
         * and returned KEY_MOUSE, but getmouse() failed (no mousemask).
         * The remaining bytes are in the input stream.
         *
         * For SGR: remaining = "btn;x;yM" or "btn;x;ym"
         * For X10: remaining = 3 raw bytes (button, x+33, y+33)
         *
         * Try SGR parsing first (more common with modern terminals). */
        int ch = g_ncurses_getter.base.get(&g_ncurses_getter.base);
        if (ch >= '0' && ch <= '9')
        {
            /* Looks like SGR: parse "btn;x;yM/m" */
            uint btn = 0, mx = 0, my = 0;
            char term = 0;
            int c;

            /* Parse btn (first digit already read) */
            btn = (uint)(ch - '0');
            while ((c = g_ncurses_getter.base.get(&g_ncurses_getter.base)) >= '0' && c <= '9')
                btn = btn * 10 + (uint)(c - '0');
            /* c should be ';' */
            if (c != ';') return False;

            /* Parse x */
            while ((c = g_ncurses_getter.base.get(&g_ncurses_getter.base)) >= '0' && c <= '9')
                mx = mx * 10 + (uint)(c - '0');
            if (c != ';') return False;

            /* Parse y */
            while ((c = g_ncurses_getter.base.get(&g_ncurses_getter.base)) >= '0' && c <= '9')
                my = my * 10 + (uint)(c - '0');
            term = (char)c; /* M or m */
            if (term != 'M' && term != 'm') return False;

            /* Build event — use SPECIFIC event type, NOT raw evMouse.
             * teventqueue_get_key_event stashes raw evMouse for later
             * conversion, which causes double-delivery. By using specific
             * types, we bypass the stash entirely. */
            memset(&ev->mouse, 0, sizeof(ev->mouse));
            ev->mouse.where.x = (short)(mx > 0 ? mx - 1 : 0);
            ev->mouse.where.y = (short)(my > 0 ? my - 1 : 0);

            if (term == 'M') { /* press/motion */
                if (btn == 64) {
                    /* SGR btn 64 = wheel up */
                    ev->what = evMouseWheel;
                    ev->mouse.wheel = mwUp;
                } else if (btn == 65) {
                    /* SGR btn 65 = wheel down */
                    ev->what = evMouseWheel;
                    ev->mouse.wheel = mwDown;
                } else if (btn & 32) {
                    ev->what = evMouseMove;
                    ev->mouse.eventFlags |= meMouseMoved;
                    uint button = btn & 3;
                    if (button == 0) state->buttons |= mbLeftButton;
                    else if (button == 1) state->buttons |= mbMiddleButton;
                    else if (button == 2) state->buttons |= mbRightButton;
                } else {
                    ev->what = evMouseDown;
                    uint button = btn & 3;
                    if (button == 0) state->buttons |= mbLeftButton;
                    else if (button == 1) state->buttons |= mbMiddleButton;
                    else if (button == 2) state->buttons |= mbRightButton;
                }
            } else { /* release (term == 'm') */
                ev->what = evMouseUp;
                uint button = btn & 3;
                if (button == 0) state->buttons &= ~mbLeftButton;
                else if (button == 1) state->buttons &= ~mbMiddleButton;
                else if (button == 2) state->buttons &= ~mbRightButton;
            }
            ev->mouse.buttons = state->buttons;
            /* For evMouseUp, preserve which button was released */
            if (ev->what == evMouseUp && ev->mouse.buttons == 0) {
                uint button = btn & 3;
                if (button == 0) ev->mouse.buttons = mbLeftButton;
                else if (button == 1) ev->mouse.buttons = mbMiddleButton;
                else if (button == 2) ev->mouse.buttons = mbRightButton;
            }
            /* Ctrl/Alt modifiers */
            if (btn & 8) ev->mouse.controlKeyState |= kbLeftAlt;
            if (btn & 16) ev->mouse.controlKeyState |= kbLeftCtrl;

            TV_LOG("  SGR fallback: btn=%u x=%u y=%u term=%c -> what=0x%04X buttons=0x%02X at (%d,%d)\n",
                   btn, mx, my, term, ev->what, ev->mouse.buttons, ev->mouse.where.x, ev->mouse.where.y);
            return True;
        }
        else if (ch != -1)
        {
            /* Might be X10: 3 raw bytes (button+32, x+33, y+33) */
            int rawX = g_ncurses_getter.base.get(&g_ncurses_getter.base);
            int rawY = g_ncurses_getter.base.get(&g_ncurses_getter.base);
            if (rawX != -1 && rawY != -1)
            {
                uint btn = (uint)ch - 32;
                ev->what = evMouse;
                memset(&ev->mouse, 0, sizeof(ev->mouse));
                ev->mouse.where.x = (short)(rawX - 33);
                ev->mouse.where.y = (short)(rawY - 33);
                uint button = btn & 3;
                if (button == 0) state->buttons |= mbLeftButton;
                else if (button == 1) state->buttons |= mbMiddleButton;
                else if (button == 2) state->buttons |= mbRightButton;
                else if (button == 3) state->buttons = 0; /* release */
                ev->mouse.buttons = state->buttons;
                return True;
            }
        }
        return False;
    }
}

void tv_terminal_wait_for_events(int timeoutMs)
{
    fd_set rfds;
    int fd;
    struct timeval tv;

    if (!g_term.initialized) return;

    fd = tv_conctl_in(g_term.con);
    FD_ZERO(&rfds);
    FD_SET(fd, &rfds);
    tv.tv_sec = timeoutMs / 1000;
    tv.tv_usec = (timeoutMs % 1000) * 1000;
    select(fd + 1, &rfds, NULL, NULL, timeoutMs >= 0 ? &tv : NULL);
}

/* Main input function - matches C++ NcursesInput::getEvent exactly.
 *
 * Flow:
 * 1. Try TermIO::parseEvent with GetChBuf wrapping wgetch
 *    (handles modifyOtherKeys, Kitty protocol, bracketed paste, etc.)
 * 2. If rejected, push back chars and fall through to wgetch
 * 3. Read via wgetch and map through curses key tables
 * 4. For ESC, detect Alt+key via non-blocking read
 */
void tv_terminal_get_key_event(TEvent *ev)
{
    int k;

    if (!g_term.initialized)
    {
        ev->what = evNothing;
        return;
    }

    /* If a terminal resize was detected, emit cmScreenChanged before
     * processing any other input.  This matches the C++ flow where
     * SigwinchHandler posts cmScreenChanged through the event waiter. */
    if (g_screen_changed)
    {
        g_screen_changed = 0;
        ev->what = evCommand;
        memset(&ev->message, 0, sizeof(ev->message));
        ev->message.command = cmScreenChanged;
        return;
    }

    /* Initialize the ncurses input getter if not yet set up */
    if (g_ncurses_getter.base.get == NULL)
    {
        g_ncurses_getter.base.get = ncurses_getter_get;
        g_ncurses_getter.base.unget = ncurses_getter_unget;
        g_ncurses_getter.pendingCount = 0;
    }

    /* Step 1: Try TermIO::parseEvent first (matching C++ NcursesInput::getEvent
     * lines 324-330). This handles escape sequences that ncurses doesn't know
     * about: modifyOtherKeys, Kitty keyboard protocol, bracketed paste,
     * SGR mouse, far2l, etc. */
    {
        GetChBuf buf;
        getchbuf_init(&buf, &g_ncurses_getter.base);
        switch (termio_parse_event(&buf, ev, &g_term.inputState))
        {
            case ParseResult_Rejected:
                getchbuf_reject(&buf);
                break;
            case ParseResult_Accepted:
                TV_LOG("TERMIO_ACCEPT: what=0x%04X\n", ev->what);
                if ((ev->what & evMouse) != 0)
                    TV_LOG("  mouse at (%d,%d) btn=0x%02X\n",
                           ev->mouse.where.x, ev->mouse.where.y, ev->mouse.buttons);
                return;
            case ParseResult_Ignored:
                ev->what = evNothing;
                return;
        }
    }

    /* Step 2: Read a key via ncurses wgetch (matching C++ line 332) */
    k = g_ncurses_getter.base.get(&g_ncurses_getter.base);

    /* KEY_RESIZE: handled by our SIGWINCH handler (matching C++ line 334-335) */
    if (k == KEY_RESIZE)
    {
        ev->what = evNothing;
        return;
    }

    /* KEY_MOUSE: parse mouse event (matching C++ line 336-337) */
    if (k == KEY_MOUSE)
    {
        TV_LOG("KEY_MOUSE received from ncurses\n");
        if (parse_curses_mouse(ev, &g_term.inputState))
        {
            TV_LOG("  parsed: what=0x%04X at (%d,%d) btn=0x%02X\n",
                   ev->what, ev->mouse.where.x, ev->mouse.where.y, ev->mouse.buttons);
            return;
        }
        TV_LOG("  parse_curses_mouse FAILED\n");
        ev->what = evNothing;
        return;
    }

    if (k != -1)
    {
        /* We have a key - matching C++ lines 341-373 */
        int keys[4];
        int num_keys = 1;
        Boolean isAlt = False;

        keys[0] = k;

        ev->what = evKeyDown;
        memset(&ev->keyDown, 0, sizeof(ev->keyDown));

        /* ESC: detect Alt+key combination.
         * Matches C++ NcursesInput::detectAlt (lines 377-389). */
        if (keys[0] == '\x1B')
        {
            int next = ncurses_get_ch_nb();
            if (next != -1)
            {
                keys[0] = next;
                isAlt = True;
            }
        }

        /* Non-printable ASCII (control chars 0..31)
         * Matches C++ line 351: fromNonPrintableAscii[keys[0]] */
        if ((uint)keys[0] < 32)
        {
            ev->keyDown = from_non_printable_ascii(keys[0]);
        }
        /* DEL - matches C++ line 353 */
        else if (keys[0] == 127)
        {
            ev->keyDown.keyCode = kbBack;
        }
        /* Ncurses special key codes (KEY_MIN < k < KEY_MAX)
         * Matches C++ line 355: fromCursesKeyCode[keys[0]] */
        else if (KEY_MIN < keys[0] && keys[0] < KEY_MAX)
        {
            if (!from_curses_key_code(keys[0], &ev->keyDown))
            {
                ev->what = evNothing;
                return;
            }
        }
        /* Ncurses extended key codes (> KEY_MAX), identified by name
         * Matches C++ line 357: fromCursesHighKey[keyname(keys[0])] */
        else if (keys[0] > KEY_MAX)
        {
            const char *name = keyname(keys[0]);
            if (!name || !from_curses_high_key(name, &ev->keyDown))
            {
                ev->what = evNothing;
                return;
            }
        }

        /* If none of the above tables matched and it's not a curses key,
         * treat it as a printable character.
         * Matches C++ lines 361-404: parsePrintableChar */
        if (ev->keyDown.keyCode == kbNoKey && keys[0] < KEY_MIN)
        {
            /* Read remaining bytes of a possible UTF-8 character */
            read_utf8_char(keys, &num_keys);
            {
                int i;
                for (i = 0; i < num_keys && i < (int)maxCharSize; ++i)
                    ev->keyDown.text[i] = (char)keys[i];
                ev->keyDown.textLength = (uchar)num_keys;
            }
            /* Try to find the CP437 equivalent
             * Matches C++ CpTranslator::fromUtf8 */
            {
                TStringView sv = tv_svn(ev->keyDown.text, ev->keyDown.textLength);
                ev->keyDown.charScan.charCode = (uchar)ttext_to_codepage(sv);
            }
            /* Prevent text from triggering Ctrl+Key shortcuts
             * Matches C++ line 402-403 */
            if (ev->keyDown.keyCode <= kbCtrlZ)
                ev->keyDown.keyCode = kbNoKey;
        }

        /* Apply Alt modifier (matching C++ lines 364-368) */
        if (isAlt)
        {
            ev->keyDown.controlKeyState |= kbLeftAlt;
            termio_normalize_key(&ev->keyDown);
        }

        /* Bracketed paste state (matching C++ lines 369-370) */
        if (g_term.inputState.bracketedPaste)
            ev->keyDown.controlKeyState |= kbPaste;

        /* Only emit if we have a valid key or text
         * Matches C++ line 372 */
        if (ev->keyDown.keyCode == kbNoKey && ev->keyDown.textLength == 0)
            ev->what = evNothing;

    }
    else
    {
        ev->what = evNothing;
    }
}

#else /* !HAVE_NCURSES - raw fd fallback */

/* InputGetter for raw terminal fd */
typedef struct {
    InputGetter base;
    int fd;
    int ungetBuf[16];
    int ungetCount;
} TtyInputGetter;

static int tty_get(InputGetter *self)
{
    TtyInputGetter *ig = (TtyInputGetter *)self;
    unsigned char c;

    /* Check unget buffer first */
    if (ig->ungetCount > 0)
        return ig->ungetBuf[--ig->ungetCount];

    /* With VMIN=0 VTIME=0, read() is non-blocking. For escape sequences
     * that arrive as multiple bytes in quick succession, we need to wait
     * briefly for continuation bytes. Use select() with a short timeout. */
    {
        fd_set rfds;
        struct timeval tv;
        FD_ZERO(&rfds);
        FD_SET(ig->fd, &rfds);
        tv.tv_sec = 0;
        tv.tv_usec = 100000; /* 100ms - enough for escape sequence bytes */
        if (select(ig->fd + 1, &rfds, NULL, NULL, &tv) <= 0)
            return -1;
    }
    if (read(ig->fd, &c, 1) == 1)
        return (int)c;
    return -1;
}

static void tty_unget(InputGetter *self, int ch)
{
    TtyInputGetter *ig = (TtyInputGetter *)self;
    if (ig->ungetCount < 16)
        ig->ungetBuf[ig->ungetCount++] = ch;
}

static TtyInputGetter g_tty_getter;

void tv_terminal_wait_for_events(int timeoutMs)
{
    fd_set rfds;
    int fd;
    struct timeval tv;

    if (!g_term.initialized) return;

    fd = tv_conctl_in(g_term.con);
    FD_ZERO(&rfds);
    FD_SET(fd, &rfds);
    tv.tv_sec = timeoutMs / 1000;
    tv.tv_usec = (timeoutMs % 1000) * 1000;
    select(fd + 1, &rfds, NULL, NULL, timeoutMs >= 0 ? &tv : NULL);
}

void tv_terminal_get_key_event(TEvent *ev)
{
    GetChBuf buf;
    ParseResult res;
    int ch;
    Boolean hasUngetData;

    if (!g_term.initialized)
    {
        ev->what = evNothing;
        return;
    }

    /* Initialize the input getter if not yet set up */
    if (g_tty_getter.base.get == NULL)
    {
        g_tty_getter.base.get = tty_get;
        g_tty_getter.base.unget = tty_unget;
        g_tty_getter.fd = tv_conctl_in(g_term.con);
        g_tty_getter.ungetCount = 0;
    }

    /* Try to parse an escape sequence first */
    getchbuf_init(&buf, &g_tty_getter.base);
    res = termio_parse_event(&buf, ev, &g_term.inputState);
    if (res == ParseResult_Accepted)
        return;
    if (res == ParseResult_Ignored)
    {
        ev->what = evNothing;
        return;
    }

    /* Rejected - the character in the buffer is not ESC,
       or it is ESC but the following characters don't form
       a known escape sequence. Push everything back. */
    getchbuf_reject(&buf);

    /* Read a single character directly */
    ch = tty_get(&g_tty_getter.base);
    if (ch == -1)
    {
        ev->what = evNothing;
        return;
    }

    if (ch == 0x1B)
    {
        /* ESC was read. Check if another key follows (Alt+key).
         * We check both the in-memory unget buffer and the kernel fd. */
        int next;

        hasUngetData = (g_tty_getter.ungetCount > 0) ? True : False;

        if (!hasUngetData)
        {
            /* No unget data - check the kernel fd with a timeout */
            fd_set rfds;
            struct timeval tv_timeout;
            int fd = tv_conctl_in(g_term.con);

            FD_ZERO(&rfds);
            FD_SET(fd, &rfds);
            tv_timeout.tv_sec = 0;
            tv_timeout.tv_usec = 50000; /* 50ms to distinguish Alt vs bare ESC */

            hasUngetData = (select(fd + 1, &rfds, NULL, NULL, &tv_timeout) > 0)
                            ? True : False;
        }

        if (hasUngetData)
        {
            /* More data available: this is Alt+key.
             * Read the next character and combine with Alt modifier. */
            next = tty_get(&g_tty_getter.base);
            if (next != -1)
            {
                memset(ev, 0, sizeof(*ev));
                ev->what = evKeyDown;
                if (next < 32 || next == 127)
                {
                    ev->keyDown = from_non_printable_ascii(next);
                }
                else
                {
                    ev->keyDown.keyCode = (ushort)next;
                    ev->keyDown.text[0] = (char)next;
                    ev->keyDown.textLength = 1;
                }
                ev->keyDown.controlKeyState = kbLeftAlt;
                termio_normalize_key(&ev->keyDown);
                return;
            }
        }

        /* Bare ESC - no following key within timeout */
        memset(ev, 0, sizeof(*ev));
        ev->what = evKeyDown;
        ev->keyDown.keyCode = kbEsc;
        return;
    }

    /* Non-ESC character */
    memset(ev, 0, sizeof(*ev));
    ev->what = evKeyDown;

    if (ch < 32)
    {
        ev->keyDown = from_non_printable_ascii(ch);
    }
    else if (ch == 127)
    {
        ev->keyDown.keyCode = kbBack;
    }
    else
    {
        /* Printable character (possibly first byte of UTF-8) */
        ev->keyDown.keyCode = (ushort)ch;
        ev->keyDown.charScan.charCode = (uchar)ch;
        ev->keyDown.text[0] = (char)ch;
        ev->keyDown.textLength = 1;

        /* Handle multi-byte UTF-8 */
        if ((ch & 0x80) != 0)
        {
            int bytesNeeded = utf8_bytes_left((char)ch);
            int i;

            for (i = 0; i < bytesNeeded && ev->keyDown.textLength < maxCharSize; i++)
            {
                int next = tty_get(&g_tty_getter.base);
                if (next == -1) break;
                ev->keyDown.text[ev->keyDown.textLength++] = (char)next;
            }
            /* For multi-byte chars, keyCode should be kbNoKey (text-only event) */
            ev->keyDown.keyCode = kbNoKey;
        }
    }
}

#endif /* HAVE_NCURSES */

#else /* _WIN32 */

void tv_terminal_wait_for_events(int timeoutMs)
{
    (void)timeoutMs;
}

void tv_terminal_get_key_event(TEvent *ev)
{
    ev->what = evNothing;
}

#endif /* _WIN32 */
