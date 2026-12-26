#define _GNU_SOURCE
#include "benchprof.h"
#include <stdio.h>
#include <string.h>
#if defined(__linux__) && (defined(__arm__) || defined(__aarch64__) || defined(__x86_64__))
#include <dlfcn.h>
#include <signal.h>
#include <stdint.h>
#include <sys/syscall.h>
#include <time.h>
#include <ucontext.h>
#include <unistd.h>
#ifndef sigev_notify_thread_id
#define sigev_notify_thread_id _sigev_un._tid
#endif
#define RING 256       // a quarter of a second; a frame longer than that keeps its end
#define CALLERS 4
#define SCAN 600       // words of stack looked at
typedef BenchNote Note;
static Note ring[RING];
static volatile int n;
static timer_t timer;
static int on;
static uintptr_t stackTop;
extern char __executable_start, etext;

static int inProgram(uintptr_t a) { return a >= (uintptr_t)&__executable_start && a < (uintptr_t)&etext; }
static void note(int sig, siginfo_t *info, void *context) {
  const ucontext_t *u = context;
  Note *x = &ring[n % RING];
  uintptr_t sp, link = 0;
  int k = 1, i;
  (void)sig; (void)info;
  memset(x, 0, sizeof *x);
#if defined(__arm__)
  x->at[0] = u->uc_mcontext.arm_pc; link = u->uc_mcontext.arm_lr; sp = u->uc_mcontext.arm_sp;
#elif defined(__aarch64__)
  x->at[0] = u->uc_mcontext.pc; link = u->uc_mcontext.regs[30]; sp = u->uc_mcontext.sp;
#else
  x->at[0] = (uintptr_t)u->uc_mcontext.gregs[REG_RIP]; sp = (uintptr_t)u->uc_mcontext.gregs[REG_RSP];
#endif
  if (inProgram(link)) x->at[k++] = link;
  for (i = 0; i < SCAN && k <= CALLERS && sp + sizeof(uintptr_t) <= stackTop; i++, sp += sizeof(uintptr_t)) {
    uintptr_t v = *(const uintptr_t *)sp;
    if (inProgram(v) && v != x->at[k - 1]) x->at[k++] = v;
  }
  n++;
}
void benchprof_start(void) {
  struct sigaction a;
  struct sigevent e;
  struct itimerspec every = { { 0, 1000000 }, { 0, 1000000 } };
  if (on) return;
  stackTop = (uintptr_t)&a;
  memset(&a, 0, sizeof a); memset(&e, 0, sizeof e);
  a.sa_sigaction = note; a.sa_flags = SA_SIGINFO | SA_RESTART;
  sigaction(SIGRTMIN + 5, &a, NULL);
  e.sigev_notify = SIGEV_THREAD_ID; e.sigev_signo = SIGRTMIN + 5;
  e.sigev_notify_thread_id = (int)syscall(SYS_gettid);
  if (timer_create(CLOCK_MONOTONIC, &e, &timer)) return;
  timer_settime(timer, 0, &every, NULL);
  on = 1;
}
// The handler stays: a signal already on its way must not find the default action, which ends the program.
void benchprof_stop(void) { if (on) { timer_delete(timer); on = 0; } }
int benchprof_mark(void) { return n; }
static int place(uintptr_t a, char *dst, int cap) {
  Dl_info d;
  const char *file;
  if (inProgram(a)) return snprintf(dst, (size_t)cap, "%lx", (unsigned long)(a - (uintptr_t)&__executable_start));
  if (!dladdr((void *)a, &d) || !d.dli_fname) return snprintf(dst, (size_t)cap, "?");
  file = strrchr(d.dli_fname, '/');
  file = file ? file + 1 : d.dli_fname;
  if (d.dli_sname) return snprintf(dst, (size_t)cap, "%.12s:%.24s", file, d.dli_sname);
  return snprintf(dst, (size_t)cap, "%.12s+%lx", file, (unsigned long)(a - (uintptr_t)d.dli_fbase));
}
int benchprof_copy(int from, int to, BenchNote dst[BENCHPROF_KEEP]) {
  int k = 0;
  if (to - from > BENCHPROF_KEEP) from = to - BENCHPROF_KEEP;
  for (; from < to; from++) dst[k++] = ring[from % RING];
  return k;
}
void benchprof_text(const BenchNote *v, int n, char *dst, int cap) {
  int i, k, run, at = 0;
  dst[0] = 0;
  for (i = 0; i < n && at < cap - 90; i += run) {
    const Note *x = &v[i];
    char one[160];
    int m;
    for (run = 1; i + run < n; run++) {   // same place, or the same callers from inside a library
      const Note *y = &v[i + run];
      if (memcmp(&x->at[1], &y->at[1], sizeof x->at - sizeof x->at[0]) || (inProgram(x->at[0]) && x->at[0] != y->at[0])) break;
    }
    m = place(x->at[0], one, 60);
    for (k = 1; k <= CALLERS && x->at[k]; k++) { one[m++] = '<'; m += place(x->at[k], one + m, 24); }
    at += snprintf(dst + at, (size_t)(cap - at), " %dx%s", run, one);
    if (at >= cap) at = cap - 1;
  }
}
#else
void benchprof_start(void) {}
void benchprof_stop(void) {}
int  benchprof_mark(void) { return 0; }
int  benchprof_copy(int from, int to, BenchNote dst[BENCHPROF_KEEP]) { (void)from; (void)to; (void)dst; return 0; }
void benchprof_text(const BenchNote *v, int n, char *dst, int cap) { (void)v; (void)n; if (cap > 0) dst[0] = 0; }
#endif
