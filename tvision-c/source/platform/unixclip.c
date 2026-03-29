/*------------------------------------------------------------*/
/* filename - unixclip.c                                     */
/*                                                           */
/* Unix clipboard - copy/paste via external tools            */
/*------------------------------------------------------------*/

#ifndef _WIN32

#include <tvision/tv.h>
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <errno.h>
#include <unistd.h>
#include <fcntl.h>
#include <signal.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <sys/stat.h>
#include <poll.h>
#include <limits.h>

enum { clipboardTimeoutMs = 1500 };

typedef struct {
    const char *const *argv;
    const char *requiredEnv;
} ClipCommand;

#ifdef __APPLE__
static const char *pbcopyArgv[] = {"pbcopy", NULL};
static const char *pbpasteArgv[] = {"pbpaste", NULL};
#else
static const char *wlCopyArgv[] = {"wl-copy", NULL};
static const char *xselCopyArgv[] = {"xsel", "--input", "--clipboard", NULL};
static const char *xclipCopyArgv[] = {"xclip", "-in", "-selection", "clipboard", NULL};

static const char *wlPasteArgv[] = {"wl-paste", "--no-newline", NULL};
static const char *xselPasteArgv[] = {"xsel", "--output", "--clipboard", NULL};
static const char *xclipPasteArgv[] = {"xclip", "-out", "-selection", "clipboard", NULL};
#endif

static const ClipCommand copyCommands[] = {
#ifdef __APPLE__
    {pbcopyArgv, NULL},
#else
    {wlCopyArgv, "WAYLAND_DISPLAY"},
    {xselCopyArgv, "DISPLAY"},
    {xclipCopyArgv, "DISPLAY"},
#endif
};

static const ClipCommand pasteCommands[] = {
#ifdef __APPLE__
    {pbpasteArgv, NULL},
#else
    {wlPasteArgv, "WAYLAND_DISPLAY"},
    {xselPasteArgv, "DISPLAY"},
    {xclipPasteArgv, "DISPLAY"},
#endif
};

static Boolean executable_exists(const char *name)
{
    const char *path = "";
    const char *end, *p;
    size_t nameLen;

    if (name[0] != '/')
    {
        path = getenv("PATH");
        if (!path) path = "/usr/local/bin:/bin:/usr/bin";
    }
    end = path + strlen(path);
    nameLen = strlen(name);
    p = path;

    do
    {
        char buf[PATH_MAX];
        const char *q = strchr(p, ':');
        if (!q) q = end;
        if ((size_t)(q - p) + nameLen + 2 <= PATH_MAX)
        {
            struct stat st;
            memcpy(buf, p, (size_t)(q - p));
            buf[q - p] = '/';
            memcpy(buf + (q - p) + 1, name, nameLen);
            buf[(q - p) + nameLen + 1] = '\0';

            if (stat(buf, &st) == 0 && (st.st_mode & S_IFREG) && (st.st_mode & S_IXOTH))
                return True;
        }
        p = q;
    } while (p < end && *p++);

    return False;
}

static Boolean command_available(const ClipCommand *cmd)
{
    if (cmd->requiredEnv)
    {
        const char *env = getenv(cmd->requiredEnv);
        if (!env || !env[0])
            return False;
    }
    return executable_exists(cmd->argv[0]);
}

typedef struct {
    pid_t pid;
    int fd;
} SubProcess;

typedef enum { sp_read, sp_write } SubProcessMode;

static SubProcess run_subprocess(const char *const argv[], SubProcessMode mode)
{
    SubProcess result = {-1, -1};
    int fds[2];
    pid_t pid;

    if (pipe(fds) == -1)
        return result;

    pid = fork();
    if (pid == 0)
    {
        int nul = open("/dev/null", O_RDWR);
        int new_in  = (mode == sp_read) ? nul : fds[0];
        int new_out = (mode == sp_read) ? fds[1] : nul;

        if (nul != -1
            && dup2(new_in, STDIN_FILENO) != -1
            && dup2(new_out, STDOUT_FILENO) != -1
            && dup2(nul, STDERR_FILENO) != -1
            && close(fds[0]) != -1
            && close(fds[1]) != -1
            && close(nul) != -1)
        {
            execvp(argv[0], (char *const *)argv);
        }
        _exit(1);
    }
    else if (pid > 0)
    {
        int pipe_end = (mode == sp_read) ? 0 : 1;
        close(fds[1 - pipe_end]);
        result.pid = pid;
        result.fd = fds[pipe_end];
    }
    else
    {
        close(fds[0]);
        close(fds[1]);
    }
    return result;
}

static Boolean close_subprocess(SubProcess *proc)
{
    int status;
    int res;
    close(proc->fd);
    res = waitpid(proc->pid, &status, 0);
    return (res > 0 && WIFEXITED(status) && WEXITSTATUS(status) == 0) ? True : False;
}

/* ---- Public API ---- */

Boolean tv_unix_clipboard_set(TStringView text)
{
    size_t i;
    size_t nCmds = sizeof(copyCommands) / sizeof(copyCommands[0]);

    for (i = 0; i < nCmds; ++i)
    {
        if (command_available(&copyCommands[i]))
        {
            SubProcess proc = run_subprocess(copyCommands[i].argv, sp_write);
            if (proc.pid != -1)
            {
                size_t written = 0;
                int flags;

                flags = fcntl(proc.fd, F_GETFL);
                if (flags != -1)
                    fcntl(proc.fd, F_SETFL, flags | O_NONBLOCK);

                while (written < text.len)
                {
                    ssize_t r = write(proc.fd, text.str + written, text.len - written);
                    if (r > 0)
                        written += (size_t)r;
                    else if (r == -1 && errno == EAGAIN)
                    {
                        struct pollfd pfd;
                        pfd.fd = proc.fd;
                        pfd.events = POLLOUT;
                        if (poll(&pfd, 1, clipboardTimeoutMs) <= 0)
                            break;
                    }
                    else
                        break;
                }

                if (close_subprocess(&proc) && written == text.len)
                    return True;
            }
            break;
        }
    }
    return False;
}

Boolean tv_unix_clipboard_get(void (*accept)(TStringView))
{
    size_t i;
    size_t nCmds = sizeof(pasteCommands) / sizeof(pasteCommands[0]);

    for (i = 0; i < nCmds; ++i)
    {
        if (command_available(&pasteCommands[i]))
        {
            SubProcess proc = run_subprocess(pasteCommands[i].argv, sp_read);
            if (proc.pid != -1)
            {
                enum { minReadSize = 4096 };
                char *buf = (char *)malloc(minReadSize);
                size_t bytesRead = 0;
                size_t capacity = minReadSize;
                int flags;

                flags = fcntl(proc.fd, F_GETFL);
                if (flags != -1)
                    fcntl(proc.fd, F_SETFL, flags | O_NONBLOCK);

                if (buf)
                {
                    for (;;)
                    {
                        ssize_t r = read(proc.fd, buf + bytesRead, capacity - bytesRead);
                        if (r > 0)
                        {
                            bytesRead += (size_t)r;
                            if (capacity - bytesRead < minReadSize)
                            {
                                void *tmp = realloc(buf, capacity * 2);
                                if (tmp)
                                {
                                    buf = (char *)tmp;
                                    capacity *= 2;
                                }
                                else
                                    break;
                            }
                        }
                        else if (r == 0)
                            break;
                        else if (errno == EAGAIN)
                        {
                            struct pollfd pfd;
                            pfd.fd = proc.fd;
                            pfd.events = POLLIN;
                            if (poll(&pfd, 1, clipboardTimeoutMs) <= 0)
                                break;
                        }
                        else
                            break;
                    }
                }

                close_subprocess(&proc);

                if (buf && bytesRead > 0)
                {
                    accept(tv_svn(buf, bytesRead));
                    free(buf);
                    return True;
                }
                free(buf);
            }
            break;
        }
    }
    return False;
}

#endif /* !_WIN32 */
