// POSIX gaps of the Windows build. tools/windows.sh force-includes this in every
// file (-include), so the shared sources need no per-call #ifdef.
#ifndef NV_WIN_COMPAT_H
#define NV_WIN_COMPAT_H
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <sys/time.h>
#include <unistd.h>
#include <fcntl.h>
#include <io.h>
#include <direct.h>

// rename() replaces an existing target, as POSIX does. Returns 0 or -1 (errno).
int nv_rename(const char *from, const char *to);
// open() that also takes O_DIRECTORY (for directory fsync) and /dev/urandom.
int nv_open(const char *path, int flags, ...);
int nv_fsync(int fd);
#define O_DIRECTORY 0x400000
#define rename nv_rename
#define open(...) nv_open(__VA_ARGS__)
#define fsync(fd) nv_fsync(fd)
#define mkdir(path, ...) _mkdir(path)
#define lstat(path, st) stat(path, st)

int setenv(const char *name, const char *value, int overwrite);
char *strndup(const char *s, size_t n);
char *strcasestr(const char *s, const char *needle);
time_t timegm(struct tm *tm);
char *realpath(const char *path, char *out);
FILE *fmemopen(void *buf, size_t size, const char *mode);

#include <errno.h>
#ifndef EDQUOT
#define EDQUOT ENOSPC
#endif
#define fchmod(fd, mode) 0   // the user's profile folder is already private
#define LOCK_EX 2
#define LOCK_UN 8
int flock(int fd, int operation);
static inline int readlink(const char *p, char *b, size_t n) { (void)p; (void)b; (void)n; return -1; }

// Process setup (compat.c): data folder, log file and device id defaults.
void nv_win_paths(void);
// 1 = this process owns the data folder; 0 = another copy already runs on it (shown to the person).
int nv_win_instance_lock(int quiet);
void nv_win_slashes(char *path);
#endif
