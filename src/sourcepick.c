#include "subfetch.h"
#include "sourcepick.h"
#include "addons.h"
#include "fontesinc.h"
#include "legenda.h"
#include "legsync.h"
#include "linguas.h"
#include "naovideo.h"
#include "perfisessao.h"
#include <SDL2/SDL.h>
#include <pthread.h>
#include <stdatomic.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define KNOWN_MAX 128             // streams remembered in one playback
#define LEFT_MAX 64               // streams left by holding OK, the oldest goes first
#define SUB_WAIT_MS 30000         // for the add-ons to answer with subtitles

// What is known about one stream. Kept by identity, not by list position: the
// list is replaced while playing when a late add-on answers.
typedef struct {
  uint64_t key;                   // 0 = free
  int link, played, retried, checked, audioRead;
  long durationMs;
  char audio[64];                 // language tags of the file, "" = none
  char embLang[24];               // built-in subtitle track, "" = none
  int embForced;
  struct { uint64_t hash; int check; } sub[LEG_MAX];
  int nSub;
} Known;

static pthread_mutex_t lock = PTHREAD_MUTEX_INITIALIZER;
static Known known[KNOWN_MAX];
static struct { uint64_t key; unsigned gen; int index; } wanted[SEL_CHECK_MAX];
static int nWanted, running;      // under `lock`
static _Atomic unsigned token;    // bumped by begin/stop: an old worker leaves
static _Atomic unsigned serial;   // bumped on each new result

// The playback's own state (main thread).
static struct {
  uint32_t start;
  long deadline;
  int switched, picked, chosen;
  int subPicked;            // a subtitle was picked by hand this playback (R5)
  uint64_t remembered, preferred, trusted;   // by identity: the list may be replaced
  unsigned told;            // list whose other-title files were already logged
  unsigned seen;
  long fired;               // deadline already reported
  int asked;                // the person asked for another stream (sourcepick_next)
} play;

// Streams the person left, by title: the same file can be the right one under another title. Outlives the playback.
static struct { uint64_t title, stream; } left[LEFT_MAX];
static int leftAt;
static uint64_t about;      // hash of the id that is playing
static TitleWanted wantedTitle;
static char wantedName[160];

static uint64_t hashStr(const char *s) {
  uint64_t h = 1469598103934665603ull;
  while (*s) h = (h ^ (unsigned char)*s++) * 1099511628211ull;
  return h ? h : 1;
}
// A stream is known by what it is, never by its link: debrid links change (R24).
static uint64_t keyOf(const Stream *s) {
  static char id[4096 + 1024];
  if (s->arquivo[0])
    snprintf(id, sizeof id, "%s\n%s\n%s\n%s\n%s:%d\n%ld %d", s->addonChave, s->provedor, s->arquivo,
             s->rotulo, s->infoHash, s->fileIdx, s->tamanhoMB, s->altura);
  else stream_falha_identidade(s, id, sizeof id);   // no file name: only the link tells them apart
  return hashStr(id);
}
static uint64_t keyAt(int i) { const Stream *s = stream_item(i); return s ? keyOf(s) : 0; }

// Under `lock`. NULL = table full or key 0.
static Known *entry(uint64_t key) {
  if (!key) return NULL;
  for (int i = 0; i < KNOWN_MAX; i++) {
    if (known[i].key == key) return &known[i];
    if (!known[i].key) { known[i].key = key; return &known[i]; }
  }
  return NULL;
}
static void subResult(Known *k, uint64_t hash, int check) {
  int i;
  for (i = 0; i < k->nSub && k->sub[i].hash != hash; i++) {}
  if (i == LEG_MAX) return;
  if (i == k->nSub) k->nSub++;
  k->sub[i].hash = hash;
  k->sub[i].check = check;
}

void sourcepick_map(const Stream *s, SelStream *out) {
  memset(out, 0, sizeof *out);
  out->notice = s->naoVideo || naovideo_nome(s->rotulo, s->descricao, s->altura, s->tamanhoMB);
  out->uncached = !s->filtro.naoVod && s->foraCache;
  out->torrentOnly = s->urlP2P || !s->url[0];
  out->filtered = !stream_filtro_permite(s);
  out->addonAudio = s->audioIdiomas;
  out->filename = s->arquivo;
}

void sourcepick_stop(void) {
  atomic_fetch_add(&token, 1);
  pthread_mutex_lock(&lock);
  nWanted = 0;
  running = 0;
  pthread_mutex_unlock(&lock);
}

void sourcepick_begin(int remembered, int preferred) {
  sourcepick_stop();
  pthread_mutex_lock(&lock);
  memset(known, 0, sizeof known);
  pthread_mutex_unlock(&lock);
  memset(&play, 0, sizeof play);
  play.start = SDL_GetTicks();
  play.picked = -1;
  play.remembered = keyAt(remembered);
  play.preferred = keyAt(preferred);
  play.seen = atomic_load(&serial);
}

void sourcepick_about(const char *target, const TitleWanted *want) {
  about = hashStr(target);
  wantedTitle = *want;
  snprintf(wantedName, sizeof wantedName, "%s", want->name ? want->name : "");
  wantedTitle.name = wantedName;
}
void sourcepick_trust(int i) { play.trusted = keyAt(i); }

static int leftFind(uint64_t stream) {
  for (int i = 0; stream && i < LEFT_MAX; i++)
    if (left[i].stream == stream && left[i].title == about) return i;
  return -1;
}
void sourcepick_left(int current) {
  uint64_t key = keyAt(current);
  if (key && leftFind(key) < 0) {
    left[leftAt].title = about;
    left[leftAt].stream = key;
    leftAt = (leftAt + 1) % LEFT_MAX;
  }
  // the person decided: nothing picked before counts, and the app does not move away from the new one on its own
  play.picked = -1;
  play.remembered = play.preferred = 0;
  play.switched = 1;
  play.chosen = 0;
}

void sourcepick_manual(int i) {
  int at = leftFind(keyAt(i));
  if (at >= 0) left[at].stream = 0;   // picked again by hand
  play.picked = i;
}
void sourcepick_sub_manual(void) { play.subPicked = 1; }

static void note(int i, int link, int played, long durationMs) {
  uint64_t key = keyAt(i);
  pthread_mutex_lock(&lock);
  Known *k = entry(key);
  if (k) {
    if (link >= 0) k->link = link;
    if (played) k->played = 1;
    if (durationMs > 0) k->durationMs = durationMs;
  }
  pthread_mutex_unlock(&lock);
}
void sourcepick_failed(int i) { note(i, SEL_LINK_BROKEN, 0, 0); }
void sourcepick_playing(int i) { note(i, SEL_LINK_OK, 1, 0); }
void sourcepick_duration(int i, long ms) { note(i, -1, 0, ms); }

void sourcepick_decide(int current, int runtimeSec, SelSourceOut *out) {
  int n = stream_n(), nSub = 0, i, u, nOther = 0;
  SelSourceIn in = { 0 };
  Legenda *leg = malloc(sizeof *leg * LEG_MAX);
  SelStream *st = calloc((size_t)(n > 0 ? n : 1), sizeof *st);
  SelSub *subs = calloc((size_t)(n > 0 ? n : 1) * (LEG_MAX + 1), sizeof *subs);
  uint64_t *keys = calloc((size_t)(n > 0 ? n : 1), sizeof *keys);
  int *at = calloc((size_t)(n > 0 ? n : 1), sizeof *at), current0 = current;   // selector position -> list index
  uint64_t hash[LEG_MAX];
  char id[LEG_MAX][20];

  memset(out, 0, sizeof *out);
  out->index = -1;
  if (!leg || !st || !subs || !keys || !at) goto end;
  nSub = addons_legendas_copiar(leg, LEG_MAX, NULL, NULL);
  for (u = 0; u < nSub; u++) {
    hash[u] = leg[u].url[0] ? legsync_hash_url(leg[u].url) : 0;
    snprintf(id[u], sizeof id[u], "%016llx", (unsigned long long)hash[u]);
  }
  for (i = 0; i < n; i++) {   // stable sort by add-on
    int q = i, order = stream_item(i)->addonOrdem;
    while (q > 0 && stream_item(at[q - 1])->addonOrdem > order) { at[q] = at[q - 1]; q--; }
    at[q] = i;
  }
  for (i = 0; i < n; i++) {
    const Stream *s = stream_item(at[i]);
    sourcepick_map(s, &st[i]);
    keys[i] = keyOf(s);
    // refused earlier: too big for this decoder, or died in a previous playback
    if (!stream_automatico_disponivel(at[i])) st[i].filtered = 1;
    st[i].left = leftFind(keys[i]) >= 0;
    st[i].otherTitle = keys[i] != play.trusted && othertitle_is(s->arquivo, &wantedTitle);
    if (st[i].otherTitle && play.told != stream_lista_geracao()) {
      printf("[fonte] another title by its file name, kept for last: %s\n", s->arquivo);
      nOther++;
    }
  }

  play.told = stream_lista_geracao();
  if (nOther) fflush(stdout);

  pthread_mutex_lock(&lock);
  for (i = 0; i < n; i++) {
    SelStream *t = &st[i];
    SelSub *sv = &subs[(size_t)i * (LEG_MAX + 1)];
    const Known *k = NULL;
    int m = 0, e;
    for (e = 0; e < KNOWN_MAX && known[e].key; e++)
      if (known[e].key == keys[i]) { k = &known[e]; break; }
    if (k) {
      // one that broke while playing keeps its place, so it can be retried
      if (k->link == SEL_LINK_BROKEN || k->link == SEL_LINK_NO_ANSWER) t->filtered = 0;
      t->link = k->link;
      t->played = k->played;
      t->retried = k->retried;
      t->checked = k->checked;
      t->durationMs = k->durationMs;
      t->fileAudio = k->audioRead ? k->audio : NULL;
      if (k->embLang[0]) {
        sv[m].id = "file";
        sv[m].lang = k->embLang;
        sv[m].name = "";
        sv[m].embedded = 1;
        sv[m].forced = k->embForced;
        m++;
      }
    }
    for (u = 0; u < nSub; u++, m++) {
      sv[m].id = id[u];
      sv[m].lang = leg[u].idioma;
      sv[m].name = leg[u].arquivo;
      if (k)
        for (e = 0; e < k->nSub; e++)
          if (k->sub[e].hash == hash[u]) sv[m].check = k->sub[e].check;
    }
    t->subs = sv;
    t->nSubs = m;
  }
  in.c.streams = st;
  in.c.n = n;
  in.c.originalLang = ling_original();
  in.c.sub1 = ling_legenda();
  in.c.sub2 = ling_legenda2();
  in.current = in.picked = in.preferred = in.remembered = -1;
  for (i = 0; i < n; i++) {
    if (at[i] == current0) in.current = i;
    if (at[i] == play.picked) in.picked = i;
    if (play.preferred && keys[i] == play.preferred) in.preferred = i;
    if (play.remembered && keys[i] == play.remembered) in.remembered = i;
  }
  in.runtimeSec = runtimeSec;
  in.elapsedMs = (long)(SDL_GetTicks() - play.start);
  in.deadlineMs = play.deadline;
  in.switched = play.switched;
  in.chosenLevel = play.chosen;
  in.subPicked = play.subPicked;
  in.askedNext = play.asked;
  sel_source(&in, out);
  play.deadline = out->deadlineMs;
  if (out->index >= 0) out->index = at[out->index];
  for (i = 0; i < out->nCheck; i++) out->check[i] = at[out->check[i]];
  pthread_mutex_unlock(&lock);
end:
  free(leg); free(st); free(subs); free(keys); free(at);
}

void sourcepick_next(int current, int runtimeSec, SelSourceOut *out) {
  play.asked = 1;
  sourcepick_decide(current, runtimeSec, out);
  play.asked = 0;
}

void sourcepick_applied(const SelSourceOut *out) {
  if (out->action == SEL_SWITCH) {
    if (!out->regain) play.switched = 1;
    play.chosen = out->level;
  } else if (out->action == SEL_RETRY) {
    uint64_t key = keyAt(out->index);
    pthread_mutex_lock(&lock);
    Known *k = entry(key);
    if (k) { k->retried = 1; k->link = SEL_LINK_UNKNOWN; }
    pthread_mutex_unlock(&lock);
  } else if (out->action == SEL_PLAY) {
    play.chosen = 0;
  }
}

int sourcepick_changed(void) {
  unsigned now = atomic_load(&serial);
  if (play.deadline > 0 && play.fired != play.deadline && (long)(SDL_GetTicks() - play.start) >= play.deadline) {
    play.fired = play.deadline;
    return 1;
  }
  if (now == play.seen) return 0;
  play.seen = now;
  return 1;
}

int sourcepick_synced_subs(int i, uint64_t *hash, int max) {
  uint64_t key = keyAt(i);
  int found = 0;
  pthread_mutex_lock(&lock);
  for (int e = 0; key && e < KNOWN_MAX && known[e].key; e++)
    if (known[e].key == key)
      for (int u = 0; u < known[e].nSub; u++)
        if (known[e].sub[u].check == SEL_SUB_SYNCED && found < max) hash[found++] = known[e].sub[u].hash;
  pthread_mutex_unlock(&lock);
  return found;
}

// ------------------------------------------------------------------ checks
// One worker thread: link, audio tags, built-in subtitle and length of each
// wanted stream, then the add-on subtitles of the two languages against it.
// Nothing touches the player or the subtitle on screen.

typedef struct {
  unsigned tok;
  uint64_t session;
  FonteSincLeitor *reader;
  char url[4096];
  Legenda subs[LEG_MAX];
  int nSubs;
  LegendaDocumento *doc[LEG_MAX];
  char fetched[LEG_MAX];
  char sub1[24], sub2[24];
} Worker;

static int cancelled(void *u) {
  const Worker *w = u;
  return atomic_load(&token) != w->tok || !nv_perfil_sessao_atual(w->session);
}

// Downloads subtitle u once, as a loose document. NULL = not there or not a subtitle.
static LegendaDocumento *fetch(Worker *w, int u) {
  LegendaDocumentoInfo info;
  long n = 0;
  char *body;
  if (w->fetched[u]) return w->doc[u];
  w->fetched[u] = 1;
  body = sub_fetch(w->subs[u].url, 15, 0, cancelled, w, &n);
  if (body && n > 0) {
    memset(&info, 0, sizeof info);
    info.sessao = w->session;
    info.flags = LEGENDA_DOC_COMPLETO;
    snprintf(info.idioma, sizeof info.idioma, "%s", w->subs[u].idioma);
    snprintf(info.origem, sizeof info.origem, "%s", w->subs[u].provedor);
    snprintf(info.identidade, sizeof info.identidade, "%s", w->subs[u].id[0] ? w->subs[u].id : w->subs[u].url);
    w->doc[u] = legenda_documento_bytes(body, n, &info);
  }
  free(body);
  return w->doc[u];
}

typedef struct { Worker *w; int u, result; } Compare;
static void *compareThread(void *a) {
  Compare *c = a;
  int offset = 0;
  const char *why = "";
  c->result = fontesinc_comparar(c->w->reader, c->w->doc[c->u], cancelled, c->w, &offset, &why);
  return NULL;
}

// The subtitles of one language against the reference just read, three at a
// time, until one syncs. Returns through `known`.
static void compareLanguage(Worker *w, uint64_t key, int index, const char *lang) {
  int order[LEG_MAX], n = 0, done = 0;
  if (!lang[0] || !strcasecmp(lang, "none")) return;
  for (int u = 0; u < w->nSubs; u++)
    if (ling_nivel(w->subs[u].idioma, lang)) order[n++] = u;
  for (int at = 0; at < n && !done && !cancelled(w); at += 3) {
    Compare c[3];
    pthread_t th[3];
    int m = n - at < 3 ? n - at : 3, started[3] = { 0 };
    for (int j = 0; j < m; j++) { c[j].w = w; c[j].u = order[at + j]; c[j].result = -1; fetch(w, c[j].u); }
    for (int j = 1; j < m; j++)
      if (w->doc[c[j].u]) {
        started[j] = pthread_create(&th[j], NULL, compareThread, &c[j]) == 0;
        if (!started[j]) compareThread(&c[j]);
      }
    if (w->doc[c[0].u]) compareThread(&c[0]);
    for (int j = 1; j < m; j++) if (started[j]) pthread_join(th[j], NULL);
    if (cancelled(w)) return;
    pthread_mutex_lock(&lock);
    Known *k = entry(key);
    for (int j = 0; k && j < m; j++) {
      const Legenda *l = &w->subs[c[j].u];
      int check = !w->doc[c[j].u] ? SEL_SUB_FAILED
                  : c[j].result == FSINC_CONFIRMADA ? SEL_SUB_SYNCED
                  : c[j].result == FSINC_NAO ? SEL_SUB_NOFIT : SEL_SUB_UNTESTED;
      subResult(k, legsync_hash_url(l->url), check);
      if (check == SEL_SUB_SYNCED) done = 1;
      printf("[check] stream %d, %s subtitle %d: %s, at %u ms\n", index, lang, c[j].u,
             check == SEL_SUB_SYNCED ? "in sync" : check == SEL_SUB_NOFIT ? "does not fit"
             : check == SEL_SUB_FAILED ? "not downloaded" : "not judged", (unsigned)(SDL_GetTicks() - play.start));
      fflush(stdout);
    }
    pthread_mutex_unlock(&lock);
    atomic_fetch_add(&serial, 1);
  }
}

static void checkStream(Worker *w, uint64_t key, unsigned gen, int i) {
  char *url = w->url;
  char audio[64] = "", lang[24] = "";
  int dialogue = 0, hasAudio = 0, ref = 0;
  long ms = 0;
  if (!stream_sinc_link(gen, i, url, sizeof w->url)) {   // no direct link to read
    printf("[check] stream %d: not checkable, at %u ms\n", i, (unsigned)(SDL_GetTicks() - play.start));
    fflush(stdout);
    return;
  }
  int alive = stream_url_serve(url, "");   // such a link needs no headers
  if (cancelled(w)) return;
  if (alive) {
    hasAudio = fontesinc_audio(w->reader, url, w->session, cancelled, w, audio, sizeof audio) == 1;
    ref = fontesinc_faixa(w->reader, url, w->session, w->sub1, cancelled, w, lang, sizeof lang, &dialogue) == 1;
    ms = fontesinc_duracao_ms(w->reader);
    if (cancelled(w)) return;
  }
  pthread_mutex_lock(&lock);
  Known *k = entry(key);
  if (k) {
    // a stream that is playing answered already; the probe cannot overrule that
    if (!k->played && k->link != SEL_LINK_BROKEN) k->link = alive ? SEL_LINK_OK : SEL_LINK_NO_ANSWER;
    if (hasAudio) { k->audioRead = 1; snprintf(k->audio, sizeof k->audio, "%s", audio); }
    if (ref) { snprintf(k->embLang, sizeof k->embLang, "%s", lang); k->embForced = !dialogue; }
    if (ms > 0 && !k->durationMs) k->durationMs = ms;
  }
  pthread_mutex_unlock(&lock);
  atomic_fetch_add(&serial, 1);
  printf("[check] stream %d: %s, audio [%s], built-in subtitle [%s], at %u ms\n", i, alive ? "answers" : "no answer",
         audio, lang, (unsigned)(SDL_GetTicks() - play.start));
  fflush(stdout);
  if (!ref) return;
  compareLanguage(w, key, i, w->sub1);
  compareLanguage(w, key, i, w->sub2);
}

static void *workerThread(void *arg) {
  Worker *w = arg;
  int ready = 0;
  for (int waited = 0; !cancelled(w); waited += 250) {
    w->nSubs = addons_legendas_copiar(w->subs, LEG_MAX, NULL, &ready);
    if (ready || waited >= SUB_WAIT_MS) break;
    SDL_Delay(250);
  }
  printf("[check] %d add-on subtitles (%s), languages '%s' '%s', at %u ms\n", w->nSubs,
         ready ? "all answered" : "stopped waiting", w->sub1, w->sub2, (unsigned)(SDL_GetTicks() - play.start));
  fflush(stdout);
  w->reader = fontesinc_leitor_criar(NULL, NULL);
  while (w->reader && !cancelled(w)) {
    uint64_t key = 0;
    unsigned gen = 0;
    int index = -1;
    pthread_mutex_lock(&lock);
    for (int q = 0; q < nWanted && index < 0; q++) {
      Known *k = entry(wanted[q].key);
      if (k && !k->checked) { key = wanted[q].key; gen = wanted[q].gen; index = wanted[q].index; }
    }
    if (index < 0 && atomic_load(&token) == w->tok) running = 0;   // decided under the lock: nothing is lost
    pthread_mutex_unlock(&lock);
    if (index < 0) break;
    checkStream(w, key, gen, index);
    if (cancelled(w)) break;
    pthread_mutex_lock(&lock);
    Known *k = entry(key);
    if (k) k->checked = 1;
    pthread_mutex_unlock(&lock);
    atomic_fetch_add(&serial, 1);
  }
  fflush(stdout);
  if (w->reader) fontesinc_leitor_destruir(w->reader);
  for (int u = 0; u < LEG_MAX; u++) legenda_documento_liberar(w->doc[u]);
  free(w);
  return NULL;
}

void sourcepick_check(const int *index, int n) {
  uint64_t keys[SEL_CHECK_MAX];
  unsigned gen = stream_lista_geracao();
  int start;
  pthread_t t;
  if (n > SEL_CHECK_MAX) n = SEL_CHECK_MAX;
  if (n <= 0) return;
  for (int q = 0; q < n; q++) keys[q] = keyAt(index[q]);
  pthread_mutex_lock(&lock);
  for (int q = 0; q < n; q++) { wanted[q].key = keys[q]; wanted[q].gen = gen; wanted[q].index = index[q]; }
  nWanted = n;
  start = !running;
  running = 1;
  pthread_mutex_unlock(&lock);
  if (!start) return;
  Worker *w = calloc(1, sizeof *w);
  if (w) {
    w->tok = atomic_load(&token);
    w->session = nv_perfil_sessao_ler();
    // copies: the settings strings may change under a long check
    snprintf(w->sub1, sizeof w->sub1, "%s", ling_legenda());
    snprintf(w->sub2, sizeof w->sub2, "%s", ling_legenda2());
    if (pthread_create(&t, NULL, workerThread, w) == 0) { pthread_detach(t); return; }
    free(w);
  }
  pthread_mutex_lock(&lock);
  running = 0;
  pthread_mutex_unlock(&lock);
}
