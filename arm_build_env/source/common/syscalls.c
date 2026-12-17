/*============================================================================
 *  syscalls.c  -  minimal newlib system calls for bare-metal use
 *  Replace _write() with a UART transmit loop to make printf() work.
 *  Linked before libnosys, so these definitions take priority.
 *===========================================================================*/
#include <errno.h>
#include <sys/stat.h>
#include <stdint.h>

int  _close(int fd);
int  _lseek(int fd, int ptr, int dir);
int  _read(int fd, char *buf, int len);
int  _write(int fd, const char *buf, int len);
int  _fstat(int fd, struct stat *st);
int  _isatty(int fd);
int  _getpid(void);
int  _kill(int pid, int sig);
void _exit(int status);

int _close(int fd)
{
    (void)fd;
    return -1;
}

int _lseek(int fd, int ptr, int dir)
{
    (void)fd; (void)ptr; (void)dir;
    return 0;
}

int _read(int fd, char *buf, int len)
{
    (void)fd; (void)buf; (void)len;
    return 0;                        /* EOF */
}

int _write(int fd, const char *buf, int len)
{
    (void)fd; (void)buf;
    /* TODO: send buf[0..len-1] to a UART / ITM here */
    return len;
}

int _fstat(int fd, struct stat *st)
{
    (void)fd;
    st->st_mode = S_IFCHR;           /* character device: unbuffered stdio */
    return 0;
}

int _isatty(int fd)
{
    (void)fd;
    return 1;
}

int _getpid(void)
{
    return 1;
}

int _kill(int pid, int sig)
{
    (void)pid; (void)sig;
    errno = EINVAL;
    return -1;
}

void _exit(int status)
{
    (void)status;
    for (;;) { }
}
