/* <sys/file.h> para MinGW-w64 (The Rainbow Shell): flock() sobre LockFileEx (src/ct_win_posix.c). */
#ifndef CT_COMPAT_SYS_FILE_H
#define CT_COMPAT_SYS_FILE_H
#define LOCK_SH 1
#define LOCK_EX 2
#define LOCK_NB 4
#define LOCK_UN 8
int ct_win_flock(int fd, int op);
#define flock(fd, op) ct_win_flock((fd), (op))
#endif
