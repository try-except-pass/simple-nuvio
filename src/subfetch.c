// See subfetch.h.
#include "subfetch.h"
#include "rede.h"
#include "vazao.h"
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <time.h>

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
#define SUB_MAX_BYTES (8u * 1024u * 1024u)

static pthread_mutex_t lock = PTHREAD_MUTEX_INITIALIZER;
static pthread_cond_t freed = PTHREAD_COND_INITIALIZER;
// One queue per server: a slow or refusing add-on does not hold the others'.
typedef struct { char name[128]; int busy, urgentWaiting, waiting; double nextAt; } Host;
static Host hosts[12];
static struct { char *url, *body; long n; unsigned used; } kept[SUB_KEEP];
static long keptBytes;
static unsigned tick;

static double now(void) {
  struct timespec t;
  clock_gettime(CLOCK_MONOTONIC, &t);
  return (double)t.tv_sec * 1000.0 + (double)t.tv_nsec / 1e6;
}

// Something a server says and a film does not is enough; the common words count only where there is no subtitle at all
// (a forced one of two lines may well read "MISSION FAILED").
int sub_is_notice(const char *body, long size) {
  static const char *const SURE[] = { "error getting sub", "sub id:", "rate limit", "too many requests" };
  static const char *const WORDS[] = { "error", "too many", "failed", "try again", "not found" };
  char text[700];
  int arrows = 0, words = 0, sure = 0;
  size_t n = 0;
  if (!body || size <= 0 || size >= (long)sizeof text) return 0;
  for (long i = 0; i < size; i++) if (body[i]) text[n++] = body[i] >= 'A' && body[i] <= 'Z' ? (char)(body[i] + 32) : body[i];
  text[n] = 0;
  for (const char *p = text; (p = strstr(p, "-->")) != NULL; p += 3) arrows++;
  for (size_t i = 0; i < sizeof WORDS / sizeof *WORDS; i++) if (strstr(text, WORDS[i])) words++;
  for (size_t i = 0; i < sizeof SURE / sizeof *SURE; i++) if (strstr(text, SURE[i])) sure++;
  return (arrows <= 2 && sure > 0) || (!arrows && words > 0);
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
static int oldest(void) {   // an empty place has `used` 0
  int at = 0;
  for (int i = 1; i < SUB_KEEP; i++) if (kept[i].used < kept[at].used) at = i;
  return at;
}
static void keep(const char *url, const char *body, long n) {
  int at;
  if (n > SUB_KEEP_BYTES / 4) return;
  while (keptBytes + n > SUB_KEEP_BYTES) {
    at = -1;
    for (int i = 0; i < SUB_KEEP; i++) if (kept[i].url && (at < 0 || kept[i].used < kept[at].used)) at = i;
    drop(at);
  }
  drop(at = oldest());
  kept[at].url = strdup(url);
  kept[at].body = copyOf(body, n);
  if (!kept[at].url || !kept[at].body) { free(kept[at].url); free(kept[at].body); memset(&kept[at], 0, sizeof kept[at]); return; }
  kept[at].n = n; kept[at].used = ++tick;
  keptBytes += n;
}

static Host *hostOf(const char *url) {   // under `lock`
  char name[sizeof hosts[0].name];
  Host *free_ = NULL;
  if (!vazao_host_publico(url, name, sizeof name)) snprintf(name, sizeof name, "-");
  for (size_t i = 0; i < sizeof hosts / sizeof *hosts; i++) {
    Host *h = &hosts[i];
    if (h->name[0] && !strcasecmp(h->name, name)) return h;
    if (!h->busy && !h->waiting && (!free_ || h->nextAt < free_->nextAt)) free_ = h;
  }
  if (!free_) return &hosts[0];   // twelve servers at once: share one
  memset(free_, 0, sizeof *free_);
  snprintf(free_->name, sizeof free_->name, "%s", name);
  return free_;
}

// Under `lock`: the turn of this request. Nothing is held while waiting, neither for the one ahead nor for a pause after
// a refusal, so what the person picked passes in front of the background check. 0 = told to stop.
static int takeTurn(Host *h, int urgent, int (*stop)(void *), void *user) {
  int ok = 0;
  h->waiting++; h->urgentWaiting += urgent;
  for (;;) {
    struct timespec t;
    if (stop) {
      int stopped;
      pthread_mutex_unlock(&lock);   // the caller's own lock is taken in there
      stopped = stop(user);
      pthread_mutex_lock(&lock);
      if (stopped) break;
    }
    if (!h->busy && now() >= h->nextAt && (urgent || !h->urgentWaiting)) { h->busy = 1; ok = 1; break; }
    clock_gettime(CLOCK_REALTIME, &t);
    t.tv_nsec += 50 * 1000000L;
    if (t.tv_nsec >= 1000000000L) { t.tv_sec++; t.tv_nsec -= 1000000000L; }
    pthread_cond_timedwait(&freed, &lock, &t);
  }
  h->waiting--; h->urgentWaiting -= urgent;
  return ok;
}

// Asked while a request runs: the caller's own reason to stop, or a pick of the person waiting behind a background one.
typedef struct { Host *host; int urgent, yielded; int (*stop)(void *); void *user; } Run;
static int stopNow(void *u) {
  Run *r = u;
  if (r->stop && r->stop(r->user)) return 1;
  if (r->urgent) return 0;
  pthread_mutex_lock(&lock);
  if (r->host->urgentWaiting) r->yielded = 1;
  pthread_mutex_unlock(&lock);
  return r->yielded;
}

// One request; it ends at once when told to stop. The older request (its own rules for certificates and addresses) is
// the second chance when the server was not reached at all. It cannot be told to stop, so its time is short.
#define SUB_SECOND_CHANCE_S 10
static char *request(const char *url, int seconds, int secure, int (*stop)(void *), void *user, long *size, int *status, int *wait) {
  RedePedido p;
  RedeResposta r;
  char *body = NULL;
  memset(&p, 0, sizeof p);
  p.url = url; p.seguir = 1; p.rebaixar_midia = 1; p.prazo_ms = (unsigned)seconds * 1000u;
  p.max_bytes = SUB_MAX_BYTES; p.parar = stop; p.parar_usuario = user;
  *status = *wait = 0; *size = 0;
  if (rede_pedir(&p, &r)) {
    *status = r.status; *wait = r.retry_after_s;
    if (r.status >= 200 && r.status <= 299 && r.corpo && r.n_corpo) { body = r.corpo; *size = (long)r.n_corpo; r.corpo = NULL; }
    rede_resposta_limpar(&r);
    return body;
  }
  { int again = (r.erro == REDE_TRANSPORTE || r.erro == REDE_ENTRADA || r.erro == REDE_INDISPONIVEL) && !secure && !stop(user);
    rede_resposta_limpar(&r);
    if (again) {
      RedeMedida m;
      memset(&m, 0, sizeof m);
      body = rede_baixar_bin_medido_controle(url, seconds < SUB_SECOND_CHANCE_S ? seconds : SUB_SECOND_CHANCE_S, NULL, NULL, size, &m);
      *status = m.status;
      if (body && (m.status < 200 || m.status > 299)) { free(body); body = NULL; *size = 0; }   // the server's error page
    } }
  return body;
}

char *sub_fetch(const char *url, int seconds, int flags, int (*stop)(void *), void *user, long *size) {
  const int urgent = flags & SUB_URGENT ? 1 : 0;
  if (size) *size = 0;
  if (!url || !*url) return NULL;
  for (int attempt = 0; attempt < SUB_TRIES; attempt++) {
    Host *h;
    Run run = { NULL, urgent, 0, stop, user };
    char *body;
    long n = 0;
    int status, wait, refused, notice;
    double pause;
    pthread_mutex_lock(&lock);
    h = hostOf(url);
    if ((body = fromKept(url, &n)) == NULL) {
      if (!takeTurn(h, urgent, stop, user)) { pthread_mutex_unlock(&lock); return NULL; }
      if ((body = fromKept(url, &n)) != NULL) h->busy = 0;   // another thread brought it meanwhile
    }
    if (body) {
      pthread_cond_broadcast(&freed);
      pthread_mutex_unlock(&lock);
      if (size) *size = n;
      return body;
    }
    pthread_mutex_unlock(&lock);
    run.host = h;
    body = request(url, seconds, flags & SUB_SECURE, stopNow, &run, &n, &status, &wait);
    refused = !body && (status == 429 || status == 503);
    notice = body && sub_is_notice(body, n);
    pause = refused ? SUB_RETRY_MS * (double)(1 << (attempt < 2 ? attempt : 2)) : notice ? SUB_NOTICE_MS : SUB_GAP_MS;
    if (refused && wait > 0 && wait * 1000.0 > pause) pause = wait > 10 ? 10000.0 : wait * 1000.0;
    if (run.yielded && !body) pause = 0;
    pthread_mutex_lock(&lock);
    h->busy = 0;
    if (now() + pause > h->nextAt) h->nextAt = now() + pause;
    if (body && !notice) keep(url, body, n);
    pthread_cond_broadcast(&freed);
    pthread_mutex_unlock(&lock);
    if (run.yielded && !body) { attempt--; continue; }   // it queues again, behind the pick
    if (!refused && !notice) { if (size) *size = n; return body; }
    printf("[subtitle] the server %s: try %d of %d\n", refused ? "refused (too many requests)" : "sent an error notice instead of the subtitle",
           attempt + 1, SUB_TRIES);
    fflush(stdout);
    free(body);
  }
  return NULL;
}
