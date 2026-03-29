/*------------------------------------------------------------*/
/* filename - conctl.c                                       */
/*                                                           */
/* Console control - terminal I/O management                 */
/*------------------------------------------------------------*/

#include <tvision/internal/conctl.h>
#include <stdlib.h>
#include <string.h>

#ifndef _WIN32

#include <unistd.h>
#include <fcntl.h>
#include <sys/ioctl.h>
#include <limits.h>
#ifdef __linux__
#if __has_include(<linux/kd.h>)
#include <linux/kd.h>
#endif
#endif

static ConsoleCtl *conctl_instance = NULL;

static void conctl_init(ConsoleCtl *con)
{
    const char *use_stdio = getenv("TVISION_USE_STDIO");

    memset(con, 0, sizeof(*con));

    if (!use_stdio || use_stdio[0] == '\0')
    {
        con->files[0] = fopen("/dev/tty", "r");
        con->files[1] = fopen("/dev/tty", "w");
    }

    if (con->files[0] && con->files[1])
    {
        con->ownsFiles = True;
        con->fds[0] = fileno(con->files[0]);
        con->fds[1] = fileno(con->files[1]);
        /* Subprocesses must not inherit these file descriptors */
        fcntl(con->fds[0], F_SETFD, FD_CLOEXEC);
        fcntl(con->fds[1], F_SETFD, FD_CLOEXEC);
    }
    else
    {
        /* Clean up any partially opened files */
        if (con->files[0]) fclose(con->files[0]);
        if (con->files[1]) fclose(con->files[1]);

        con->fds[0] = STDIN_FILENO;
        con->fds[1] = STDOUT_FILENO;
        con->files[0] = stdin;
        con->files[1] = stdout;
        con->ownsFiles = False;
    }
}

static void conctl_cleanup(ConsoleCtl *con)
{
    if (con->ownsFiles)
    {
        if (con->files[0]) fclose(con->files[0]);
        if (con->files[1]) fclose(con->files[1]);
    }
}

ConsoleCtl *tv_conctl_get_instance(void)
{
    if (!conctl_instance)
    {
        conctl_instance = (ConsoleCtl *)malloc(sizeof(ConsoleCtl));
        if (conctl_instance)
            conctl_init(conctl_instance);
    }
    return conctl_instance;
}

void tv_conctl_destroy_instance(void)
{
    if (conctl_instance)
    {
        conctl_cleanup(conctl_instance);
        free(conctl_instance);
        conctl_instance = NULL;
    }
}

void tv_conctl_write(const ConsoleCtl *con, const char *data, size_t bytes)
{
    size_t written = 0;
    ssize_t r;

    if (!con) return;
    fflush(tv_conctl_fout(con));
    while (written < bytes)
    {
        r = write(tv_conctl_out(con), data + written, bytes - written);
        if (r < 0) break;
        written += (size_t)r;
    }
}

TPoint tv_conctl_get_size(const ConsoleCtl *con)
{
    struct winsize w;
    TPoint result = {0, 0};
    int i;

    if (!con) return result;

    for (i = 0; i < 2; ++i)
    {
        if (ioctl(con->fds[i], TIOCGWINSZ, &w) != -1)
        {
            int env_col = INT_MAX, env_row = INT_MAX;
            const char *cols_env = getenv("COLUMNS");
            const char *rows_env = getenv("LINES");
            if (cols_env) env_col = atoi(cols_env);
            if (rows_env) env_row = atoi(rows_env);

            result.x = w.ws_col;
            if (env_col < result.x && env_col > 0) result.x = env_col;
            result.y = w.ws_row;
            if (env_row < result.y && env_row > 0) result.y = env_row;
            return result;
        }
    }
    return result;
}

TPoint tv_conctl_get_font_size(const ConsoleCtl *con)
{
    struct winsize w;
    TPoint result = {0, 0};
    int i;

    if (!con) return result;

#ifdef KDFONTOP
    {
        struct console_font_op cfo;
        memset(&cfo, 0, sizeof(cfo));
        cfo.op = KD_FONT_OP_GET;
        cfo.width = cfo.height = 32;
        for (i = 0; i < 2; ++i)
        {
            if (ioctl(con->fds[i], KDFONTOP, &cfo) != -1)
            {
                result.x = (int)cfo.width;
                result.y = (int)cfo.height;
                return result;
            }
        }
    }
#endif

    for (i = 0; i < 2; ++i)
    {
        if (ioctl(con->fds[i], TIOCGWINSZ, &w) != -1)
        {
            int cols = w.ws_col > 0 ? w.ws_col : 1;
            int rows = w.ws_row > 0 ? w.ws_row : 1;
            result.x = w.ws_xpixel / cols;
            result.y = w.ws_ypixel / rows;
            return result;
        }
    }
    return result;
}

#ifdef __linux__
Boolean tv_conctl_is_linux_console(const ConsoleCtl *con)
{
    int i;
    if (!con) return False;
    for (i = 0; i < 2; ++i)
    {
        char subcode = 6;
        if (ioctl(con->fds[i], TIOCLINUX, &subcode) != -1)
            return True;
    }
    return False;
}
#endif

#else /* _WIN32 */

/* Windows stub - minimal implementation */
static ConsoleCtl win32_instance;

ConsoleCtl *tv_conctl_get_instance(void)
{
    return &win32_instance;
}

void tv_conctl_destroy_instance(void)
{
    /* Nothing to do for Windows stub */
}

void tv_conctl_write(const ConsoleCtl *con, const char *data, size_t bytes)
{
    (void)con; (void)data; (void)bytes;
}

TPoint tv_conctl_get_size(const ConsoleCtl *con)
{
    TPoint p = {80, 25};
    (void)con;
    return p;
}

TPoint tv_conctl_get_font_size(const ConsoleCtl *con)
{
    TPoint p = {0, 0};
    (void)con;
    return p;
}

#endif /* _WIN32 */
