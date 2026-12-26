// See subfetch.h.
#include "subfetch.h"
#include "rede.h"
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <time.h>
#include <unistd.h>

#define SUB_KEEP 24
#define SUB_KEEP_BYTES (4L * 1024 * 1024)
#ifndef SUB_GAP_MS
#define SUB_GAP_MS 400        // between the end of a request and the next one
#endif
#ifndef SUB_RETRY_MS
#define SUB_RETRY_MS 1500     // after a refusal: this, then twice, then four times as long
#endif
#ifndef SUB_NOTICE_MS
#define SUB_NOTICE_MS 800     // after a notice: the server failed to get the file once, and the next try usually works
#endif
#define SUB_TRIES 4

static pthread_mutex_t lock = PTHREAD_MUTEX_INITIALIZER;
static pthread_cond_t freed = PTHREAD_COND_INITIALIZER;
static int busy, urgentWaiting;
static double nextAt;         // no request before this moment
static struct { char *url, *body; long n; unsigned used; } kept[SUB_KEEP];
static long keptBytes;
static unsigned tick;

static double now(void) {
  struct timespec t;
  clock_gettime(CLOCK_MONOTONIC, &t);
  return (double)t.tv_sec * 1000.0 + (double)t.tv_nsec / 1e6;
}

int sub_is_notice(const char *body, long size) {
  static const char *const WORDS[] = { "error", "sub id", "rate limit", "too many", "failed", "try again" };
  char text[700];
  int arrows = 0, words = 0;
  size_t n = 0;
  if (!body || size <= 0 || size >= (long)sizeof text) return 0;
  for (long i = 0; i < size; i++) if (body[i]) text[n++] = body[i] >= 'A' && body[i] <= 'Z' ? (char)(body[i] + 32) : body[i];
  text[n] = 0;
  for (const char *p = text; (p = strstr(p, "-->")) != NULL; p += 3) arrows++;
  for (size_t i = 0; i < sizeof WORDS / sizeof *WORDS; i++) if (strstr(text, WORDS[i])) words++;
  return arrows <= 2 && words > 0;
}

static char *copyOf(const char *b, long n) {
  char *c = malloc((size_t)n + 1);
  if (c) { memcpy(c, b, (size_t)n); c[n] = 0; }
  return c;
}
// Both under `lock`.
static char *fromKept(const char *url, long *size) {
  for (int i = 0; i < SUB_KEEP; i++)
    if (kept[i].url && !strcmp(kept[i].url, url)) {
      kept[i].used = ++tick;
      if (size) *size = kept[i].n;
      return copyOf(kept[i].body, kept[i].n);
    }
  return NULL;
}
static void drop(int i) {
  if (kept[i].url) keptBytes -= kept[i].n;
  free(kept[i].url); free(kept[i].body);
  memset(&kept[i], 0, sizeof kept[i]);
}
static void keep(const char *url, const char *body, long n) {
  int at = 0;
  if (n > SUB_KEEP_BYTES / 4) return;
  for (;;) {
    at = 0;
    for (int i = 0; i < SUB_KEEP; i++) {
      if (!kept[i].url) { at = i; break; }
      if (kept[i].used < kept[at].used) at = i;
    }
    if (!kept[at].url && keptBytes + n <= SUB_KEEP_BYTES) break;
    if (!kept[at].url) {   // room for one more, not for its bytes: the oldest one leaves
      int old = -1;
      for (int i = 0; i < SUB_KEEP; i++) if (kept[i].url && (old < 0 || kept[i].used < kept[old].used)) old = i;
      if (old < 0) return;
      at = old;
    }
    drop(at);
  }
  kept[at].url = strdup(url);
  kept[at].body = copyOf(body, n);
  if (!kept[at].url || !kept[at].body) { free(kept[at].url); free(kept[at].body); memset(&kept[at], 0, sizeof kept[at]); return; }
  kept[at].n = n; kept[at].used = ++tick;
  keptBytes += n;
}

// Waits for `until`, in short steps so that giving up is quick. 1 = told to stop.
static int waitUntil(double until, int (*stop)(void *), void *user) {
  double left;
  while ((left = until - now()) > 0.0) {
    if (stop && stop(user)) return 1;
    usleep((useconds_t)((left < 100.0 ? left : 100.0) * 1000.0));
  }
  return stop && stop(user);
}

char *sub_fetch(const char *url, int seconds, int urgent, int (*stop)(void *), void *user, long *size) {
  char *body = NULL;
  long n = 0;
  if (size) *size = 0;
  if (!url || !*url) return NULL;
  for (int attempt = 0; attempt < SUB_TRIES; attempt++) {
    RedeMedida m;
    double at;
    int refused, notice;
    pthread_mutex_lock(&lock);
    urgentWaiting += urgent;
    while (busy || (!urgent && urgentWaiting)) pthread_cond_wait(&freed, &lock);
    urgentWaiting -= urgent;
    if ((body = fromKept(url, &n)) != NULL) {   // another thread brought it meanwhile
      pthread_cond_broadcast(&freed);
      pthread_mutex_unlock(&lock);
      if (size) *size = n;
      return body;
    }
    busy = 1;
    at = nextAt;
    pthread_mutex_unlock(&lock);
    if (waitUntil(at, stop, user)) { refused = notice = 0; attempt = SUB_TRIES; }
    else {
      memset(&m, 0, sizeof m);
      n = 0;
      body = rede_baixar_bin_medido_controle(url, seconds, NULL, NULL, &n, &m);
      refused = !body && (m.status == 429 || m.status == 503);
      notice = body && sub_is_notice(body, n);
    }
    pthread_mutex_lock(&lock);
    busy = 0;
    nextAt = now() + (refused ? SUB_RETRY_MS * (double)(1 << (attempt < 2 ? attempt : 2)) : notice ? SUB_NOTICE_MS : SUB_GAP_MS);
    if (body && !notice && n > 0) keep(url, body, n);
    pthread_cond_broadcast(&freed);
    pthread_mutex_unlock(&lock);
    if (!refused && !notice) break;
    printf("[subtitle] the server %s: try %d of %d\n", refused ? "refused (too many requests)" : "sent an error notice instead of the subtitle",
           attempt + 1, SUB_TRIES);
    fflush(stdout);
    free(body);
    body = NULL;
  }
  if (body && size) *size = n;
  return body;
}
