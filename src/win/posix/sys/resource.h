#ifndef NV_WIN_RESOURCE_H
#define NV_WIN_RESOURCE_H
#include <sys/time.h>
#define RUSAGE_SELF 0
struct rusage { struct timeval ru_utime, ru_stime; };
int getrusage(int who, struct rusage *usage);
#endif
