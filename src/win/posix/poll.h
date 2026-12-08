#ifndef NV_WIN_POLL_H
#define NV_WIN_POLL_H
#include <sys/socket.h>
#define poll(fds, n, ms) WSAPoll(fds, n, ms)
#endif
