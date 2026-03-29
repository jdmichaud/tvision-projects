#ifndef TVISION_CONCTL_H
#define TVISION_CONCTL_H

#include <tvision/ttypes.h>
#include <stdio.h>

/* ConsoleCtl - console I/O controller */
typedef struct ConsoleCtl {
#ifndef _WIN32
    int fds[2];
    FILE *files[2];
    Boolean ownsFiles;
#endif
} ConsoleCtl;

/* Singleton management */
ConsoleCtl *tv_conctl_get_instance(void);
void tv_conctl_destroy_instance(void);

/* Console operations */
void tv_conctl_write(const ConsoleCtl *con, const char *data, size_t bytes);
TPoint tv_conctl_get_size(const ConsoleCtl *con);
TPoint tv_conctl_get_font_size(const ConsoleCtl *con);

#ifndef _WIN32
static inline int tv_conctl_in(const ConsoleCtl *con) { return con->fds[0]; }
static inline int tv_conctl_out(const ConsoleCtl *con) { return con->fds[1]; }
static inline FILE *tv_conctl_fin(const ConsoleCtl *con) { return con->files[0]; }
static inline FILE *tv_conctl_fout(const ConsoleCtl *con) { return con->files[1]; }
#ifdef __linux__
Boolean tv_conctl_is_linux_console(const ConsoleCtl *con);
#endif
#endif /* !_WIN32 */

#endif /* TVISION_CONCTL_H */
