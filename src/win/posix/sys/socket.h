// BSD sockets over Winsock, only for the files that include a socket header.
#ifndef NV_WIN_SOCKET_H
#define NV_WIN_SOCKET_H
#define WIN32_LEAN_AND_MEAN
#define NOGDI
#define NOUSER
#include <winsock2.h>
#include <ws2tcpip.h>
#include <stdint.h>
#include <sys/types.h>
#include <unistd.h>
#define SHUT_RDWR SD_BOTH
#define SHUT_WR SD_SEND
typedef uint32_t in_addr_t;
#define MSG_NOSIGNAL 0
#define MSG_DONTWAIT 0
#define F_SETFD 2
#define FD_CLOEXEC 1
#define fcntl(...) 0
int nv_close(int fd);
int nv_read(int fd, void *buf, size_t n);
int nv_write(int fd, const void *buf, size_t n);
int nv_recv(int fd, void *buf, size_t n, int flags);
int nv_send(int fd, const void *buf, size_t n, int flags);
int nv_setsockopt(int fd, int level, int opt, const void *value, int len);
int pipe(int fd[2]);
#define close(fd) nv_close(fd)
#define read(fd, b, n) nv_read(fd, b, n)
#define write(fd, b, n) nv_write(fd, b, n)
#define recv(fd, b, n, f) nv_recv(fd, b, n, f)
#define send(fd, b, n, f) nv_send(fd, b, n, f)
#define setsockopt(fd, l, o, v, n) nv_setsockopt(fd, l, o, v, n)
#endif
