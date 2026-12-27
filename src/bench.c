// Smoothness test. See bench.h.
#include "bench.h"
#include "benchprof.h"
#include <SDL2/SDL.h>
#include <math.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "ajustes.h"
#include "app.h"
#include "ctxmenu.h"
#include "dados.h"
#include "detail.h"
#include "gfx.h"
#include "gpunivel.h"
#include "home.h"
#include "idioma.h"
#include "ilha.h"
#include "menu.h"
#include "player.h"
#include "resolucao.h"
#include "salvospainel.h"
#include "tex_cache.h"
#include "text.h"
#include "vertudo.h"

// ---- script -----------------------------------------------------------------
// Times are in milliseconds, not frames: at 1080p the TV draws about half the frames of 720p, and a script in
// frames pressed keys at half the speed there, so the two resolutions measured different motions.
//
// One step lasts `ms`; `key` is sent every `every` ms following `pattern`; `measure` collects its frames, and
// consecutive measured steps make one result line. A step with an action that waits (ACT_ACTOR) or a pattern that
// stops on its own (PAT_TO_END) can end early.
// ROW_FIXED: the same row in every pass and both resolutions, so the passes compare the same cards. ROW_NEW: a row
// this run has not walked yet (row-to-end: the posters that were never loaded). ROW_LATER: the third row, another one
// in each pass, so that the actor there is not the one actor-open left in memory.
enum { ACT_NONE, ACT_TOP, ACT_HOME_VIEW, ACT_GALLERY_ON, ACT_GALLERY_OFF, ACT_MENU_TOGGLE, ACT_MENU_CLOSE,
       ACT_BACK_HOME, ACT_ROW_FIXED, ACT_ROW_NEW, ACT_OPEN_TITLE, ACT_SEE_ALL, ACT_ACTOR, ACT_CHPLUS,
       ACT_CHPLUS_CLOSE, ACT_BACK, ACT_ROW_LATER };
// SWING: 3 one way, 3 back. SWING5: 5 and 5. DOWN_UP: 5 down, 5 up. LONG: 12 down, 12 up (a panel to its bottom).
// BROWSE: three cards along each row, six rows down and the same six up, as a person looks for something to watch.
// TO_END: right until the focus stops moving (the end of the row: posters that were never loaded).
enum { PAT_SAME, PAT_SWING, PAT_SWING5, PAT_DOWN_UP, PAT_LONG, PAT_BROWSE, PAT_TO_END };
enum { NEED_ANY, NEED_HOME, NEED_TITLE, NEED_SEEALL, NEED_ACTOR, NEED_BUBBLE };
typedef struct { int ms, key, every, pattern, measure, action; } Step;
typedef struct { const char *name; int need; const Step *steps; int n; int core; } Scene;

#define N(a) ((int)(sizeof a / sizeof *a))
static const Step WARM[] = {
  { 1, 0, 0, 0, 0, ACT_HOME_VIEW }, { 4000, 0, 0, 0, 0, 0 },
};
static const Step IDLE[] = {
  { 1, 0, 0, 0, 0, ACT_TOP }, { 2000, 0, 0, 0, 0, 0 }, { 2500, 0, 0, 0, 1, 0 },
};
static const Step HERO[] = {
  { 1, 0, 0, 0, 0, ACT_TOP }, { 1000, 0, 0, 0, 0, 0 }, { 5000, SDLK_RIGHT, 750, PAT_SAME, 1, 0 },
};
static const Step ROWS[] = {
  { 1, 0, 0, 0, 0, ACT_TOP }, { 1000, 0, 0, 0, 0, 0 }, { 5000, SDLK_DOWN, 470, PAT_DOWN_UP, 1, 0 },
};
static const Step ROW[] = {
  { 1, 0, 0, 0, 0, ACT_ROW_FIXED }, { 1000, 0, 0, 0, 0, 0 }, { 5000, SDLK_RIGHT, 200, PAT_SWING, 1, 0 },
};
// Along a row that this pass has not visited yet, to its end, then the time the posters take to arrive.
static const Step TO_END[] = {
  { 1, 0, 0, 0, 0, ACT_ROW_NEW }, { 1000, 0, 0, 0, 0, 0 }, { 20000, SDLK_RIGHT, 150, PAT_TO_END, 1, 0 },
  { 4000, 0, 0, 0, 1, 0 },
};
static const Step SEEALL_OPEN[] = {
  { 1, 0, 0, 0, 0, ACT_SEE_ALL }, { 2500, 0, 0, 0, 1, 0 },
};
static const Step SEEALL_SCROLL[] = {
  { 7500, SDLK_DOWN, 300, PAT_LONG, 1, 0 }, { 1, 0, 0, 0, 0, ACT_BACK }, { 1500, 0, 0, 0, 0, ACT_BACK_HOME },
};
static const Step MENU[] = {
  { 1, 0, 0, 0, 0, ACT_TOP }, { 1000, 0, 0, 0, 0, 0 }, { 5000, 0, 660, PAT_SAME, 1, ACT_MENU_TOGGLE },
  { 1, 0, 0, 0, 0, ACT_MENU_CLOSE }, { 1000, 0, 0, 0, 0, 0 },
};
// The bubble of the clock pill, by the same route as CH+ (owner, 2026-12-23: "i use the channel + button"): with a
// card in the pill it grows into the card's modal, otherwise the Saved panel grows from the pill. Scrolled, then
// closed. Never OK there: OK plays.
static const Step BUBBLE_OPEN[] = {
  { 1, 0, 0, 0, 0, ACT_TOP }, { 1500, 0, 0, 0, 0, 0 }, { 1, 0, 0, 0, 1, ACT_CHPLUS }, { 2500, 0, 0, 0, 1, 0 },
};
static const Step BUBBLE_SCROLL[] = {
  { 6500, SDLK_DOWN, 250, PAT_LONG, 1, 0 }, { 1, 0, 0, 0, 1, ACT_CHPLUS_CLOSE }, { 1500, 0, 0, 0, 1, 0 },
  { 1000, 0, 0, 0, 0, ACT_BACK_HOME },
};
static const Step GALLERY_ROW[] = {
  { 1, 0, 0, 0, 0, ACT_GALLERY_ON }, { 2000, 0, 0, 0, 0, 0 }, { 1, SDLK_DOWN, 1, PAT_SAME, 0, 0 },
  { 1000, 0, 0, 0, 0, 0 }, { 5000, SDLK_RIGHT, 200, PAT_SWING, 1, 0 },
};
static const Step GALLERY_ROWS[] = {
  { 1, 0, 0, 0, 0, ACT_TOP }, { 1000, 0, 0, 0, 0, 0 }, { 5000, SDLK_DOWN, 470, PAT_DOWN_UP, 1, 0 },
  { 1, 0, 0, 0, 0, ACT_GALLERY_OFF }, { 2000, 0, 0, 0, 0, 0 },
};
// OK only on a card of a row that opens a title page (never Continue: OK there resumes playback).
static const Step TITLE_OPEN[] = {
  { 1, 0, 0, 0, 0, ACT_ROW_FIXED }, { 1000, 0, 0, 0, 0, 0 }, { 1, 0, 0, 0, 0, ACT_OPEN_TITLE },
  { 2500, 0, 0, 0, 1, 0 },
};
// The preview card: left and right move to the neighbouring titles of the row.
static const Step PREVIEW[] = {
  { 6500, SDLK_RIGHT, 600, PAT_SWING5, 1, 0 }, { 1000, 0, 0, 0, 0, 0 },
};
static const Step TITLE_SCROLL[] = {
  { 1000, 0, 0, 0, 0, 0 }, { 5000, SDLK_DOWN, 330, PAT_DOWN_UP, 1, 0 },
};
// The cast needs the title's details: up to 12 s for a member with an id, or a lookup that finds one.
static const Step ACTOR_OPEN[] = {
  { 12000, 0, 0, 0, 0, ACT_ACTOR }, { 2500, 0, 0, 0, 1, 0 },
};
static const Step ACTOR_SCROLL[] = {
  { 5000, SDLK_RIGHT, 250, PAT_SWING, 1, 0 }, { 1, 0, 0, 0, 0, ACT_BACK }, { 1000, 0, 0, 0, 0, 0 },
};
static const Step TITLE_CLOSE[] = {
  { 1, 0, 0, 0, 0, ACT_BACK_HOME }, { 2000, 0, 0, 0, 0, 0 },
};
// REAL USE (#87: the drops the owner saw and the scenes above missed): many rows of the Gallery, then an actor's whole
// filmography scrolled while its posters are still arriving, then the same rows of the Gallery again. Last in the
// route, so that every scene before them measures what it always did.
static const Step GALLERY_BROWSE[] = {
  { 1, 0, 0, 0, 0, ACT_GALLERY_ON }, { 2000, 0, 0, 0, 0, 0 }, { 1, 0, 0, 0, 0, ACT_ROW_FIXED },
  { 14400, SDLK_RIGHT, 300, PAT_BROWSE, 1, 0 },
};
static const Step ACTOR_FILMS[] = {
  { 1, 0, 0, 0, 0, ACT_ROW_LATER }, { 1000, 0, 0, 0, 0, 0 }, { 1, 0, 0, 0, 0, ACT_OPEN_TITLE }, { 2500, 0, 0, 0, 0, 0 },
  { 12000, 0, 0, 0, 0, ACT_ACTOR }, { 9600, SDLK_DOWN, 400, PAT_LONG, 1, 0 },
};
static const Step GALLERY_AGAIN[] = {
  { 14400, SDLK_RIGHT, 300, PAT_BROWSE, 1, 0 }, { 1, 0, 0, 0, 0, ACT_GALLERY_OFF }, { 2000, 0, 0, 0, 0, 0 },
};
// `core`, the shorter routes a scene is also in: 1 = the core route, 2 = the backdrop route (the screens with a
// full-screen backdrop, for the pass that draws them without the backdrop cache).
static const Scene SCENES[] = {
  { "warm-up", NEED_HOME, WARM, N(WARM), 3 },
  { "home-idle", NEED_HOME, IDLE, N(IDLE), 3 },
  { "hero-slides", NEED_HOME, HERO, N(HERO), 3 },
  { "rows-down-up", NEED_HOME, ROWS, N(ROWS), 3 },
  { "row-left-right", NEED_HOME, ROW, N(ROW), 1 },
  { "row-to-end", NEED_HOME, TO_END, N(TO_END), 1 },
  { "see-all-open", NEED_HOME, SEEALL_OPEN, N(SEEALL_OPEN), 1 },
  { "see-all-scroll", NEED_SEEALL, SEEALL_SCROLL, N(SEEALL_SCROLL), 1 },
  { "menu-open-close", NEED_HOME, MENU, N(MENU), 0 },
  { "bubble-open", NEED_HOME, BUBBLE_OPEN, N(BUBBLE_OPEN), 1 },
  { "bubble-scroll", NEED_BUBBLE, BUBBLE_SCROLL, N(BUBBLE_SCROLL), 1 },
  { "gallery-row", NEED_HOME, GALLERY_ROW, N(GALLERY_ROW), 0 },
  { "gallery-rows", NEED_HOME, GALLERY_ROWS, N(GALLERY_ROWS), 0 },
  { "title-open", NEED_HOME, TITLE_OPEN, N(TITLE_OPEN), 3 },
  { "preview-titles", NEED_TITLE, PREVIEW, N(PREVIEW), 3 },
  { "title-scroll", NEED_TITLE, TITLE_SCROLL, N(TITLE_SCROLL), 3 },
  { "actor-open", NEED_TITLE, ACTOR_OPEN, N(ACTOR_OPEN), 0 },
  { "actor-scroll", NEED_ACTOR, ACTOR_SCROLL, N(ACTOR_SCROLL), 0 },
  { "title-close", NEED_ANY, TITLE_CLOSE, N(TITLE_CLOSE), 3 },
  { "gallery-browse", NEED_HOME, GALLERY_BROWSE, N(GALLERY_BROWSE), 0 },
  { "actor-films", NEED_HOME, ACTOR_FILMS, N(ACTOR_FILMS), 0 },
  { "gallery-again", NEED_HOME, GALLERY_AGAIN, N(GALLERY_AGAIN), 0 },
};
#define NSCENES N(SCENES)

// THE PASSES (owner, 2026-12-23: 720p with the glass off, and 60 fps everywhere). All run at the person's resolution
// with the glass off: the whole route timing each draw's GL calls (`gl`); the whole route again with the GPU probe
// (glFinish before every swap, `fin`: how long the GPU still needed after the CPU was done); then the whole route once
// more without the sampler (benchprof.h), which the first pass runs: late frames in both are the app's own. The
// probe takes the CPU/GPU overlap away, so its frame times are not the person's; only its `fin` numbers are read.
// -1 = the person's setting. route: 0 = every scene, else the scenes whose `core` has that bit.
typedef struct { const char *name; int glass, frost, effects, route, probe, cache, sampler; } Pass;
static const Pass PASSES[] = {
  { "glass-off", 0, -1, -1, 0, 0, 1, 1 },
  { "gpu-probe", 0, -1, -1, 0, 1, 1, 0 },
  { "no-sampler", 0, -1, -1, 0, 0, 1, 0 },
};
#define NPASSES N(PASSES)

// ---- state ------------------------------------------------------------------
#define MAXF 1500
#define RESULTS_FILE "bench-resultados.txt"
#define RESUME_FILE "bench-retomar.txt"
#define NWORST 5
typedef struct { double ms, draw, cpu, gl, out, swap, fin, txtMs, txtPrep, lock, ev, bomb, upd, clr, post; int upl, txt, rects, progs, bakes, at, notes; BenchNote note[BENCHPROF_KEEP]; } Worst;
// Every frame, short: what the frames before a late one were doing (the TV shows a late frame up to two frames after
// the one that caused it).
typedef struct { float ms, cpu, gl, swap, upl, upd, txt, fill, full; unsigned char strips, copies, up, gone; } Brief;
static Brief brief[MAXF];
// What each frame filled, by drawing mode (gfx.h GfxModo), in screens: names what a frame heavy for the GPU was drawing.
static float modeFill[MAXF][GFX_NMODOS];
typedef struct {
  double ms[MAXF], swapv[MAXF], cpuv[MAXF], glv[MAXF], finv[MAXF], draw, drawCpu, swap, fill, gl, txtMs;
  long upl, txt, rects, progs, binds, copies, bakes;
  long gone0, back0, small0, packed0, packMs0;   // pictures thrown out, back within 10 s, made smaller, compressed: before the scene
  unsigned missing0;           // pictures asked for that were not there yet
  int goneMost; double goneMs; // most thrown out in one frame, and the longest that took
  int n, closed0, pend0, pendLast, pendFrames;   // text lines the budget deferred (txt_pendentes), frames with any
  Uint32 lastMove, pendZero;   // settle: from the last key that moved something to no texture pending
  Worst worst[NWORST];
} Sample;
// The split main.c hands over just before bench_frame, for the same frame (bench_frame_detalhe).
static struct { double gl, txtMs, outMs, fin, ev, bomb, upd, clr, post; int upl, bakes; } D;
static struct {
  int requested, active, waitHome, phase, checkedResume;
  int pass, scene, step, pat, skipScene, rowK;
  Uint32 stepAt, nextKeyAt, waitAt, exitAt;
  int lastCol, stuck, backTries, actionDone;
  Uint32 lastRightAt;
  int rowsLogged;
  int savedPref, savedView, origRes, otherRes;
  Sample s;
} B;

void bench_request(void) { B.requested = 1; B.waitHome = 0; B.phase = 1; }
int  bench_active(void) { return B.active; }
int  bench_sonda_gpu(void) { return B.active && PASSES[B.pass].probe; }
void bench_frame_detalhe(double glMs, double txtMs, double outMs, double finMs, int uploads) {
  D.gl = glMs; D.txtMs = txtMs; D.outMs = outMs; D.fin = finMs; D.upl = uploads;
}
void bench_frame_fases(double evMs, double uplMs, double updMs, double clrMs, double postMs, int bakes) {
  D.ev = evMs; D.bomb = uplMs; D.upd = updMs; D.clr = clrMs; D.post = postMs; D.bakes = bakes;
}

static int cmpd(const void *a, const void *b) {
  double x = *(const double *)a, y = *(const double *)b;
  return x < y ? -1 : x > y;
}
static double pct(const double *v, int n, double p) {
  static double t[MAXF];
  int k;
  if (n <= 0) return 0.0;
  memcpy(t, v, sizeof *t * (size_t)n);
  qsort(t, (size_t)n, sizeof *t, cmpd);
  k = (int)ceil(p / 100.0 * n) - 1;
  return t[k < 0 ? 0 : k >= n ? n - 1 : k];
}

// Every result line also goes to a file in the data folder: the LAN log only holds the current session, and the
// run spans two (one per resolution). Each start prints what the file already holds.
static void out(const char *fmt, ...) __attribute__((format(printf, 1, 2)));
static void out(const char *fmt, ...) {
  char line[1600], path[600];
  va_list ap;
  FILE *f;
  va_start(ap, fmt);
  vsnprintf(line, sizeof line, fmt, ap);
  va_end(ap);
  printf("%s\n", line);
  fflush(stdout);
  if (dados_caminho(path, sizeof path, RESULTS_FILE) && (f = fopen(path, "a"))) { fprintf(f, "%s\n", line); fclose(f); }
}
static void printEarlier(void) {
  char path[600], line[700];
  FILE *f;
  if (!dados_caminho(path, sizeof path, RESULTS_FILE) || !(f = fopen(path, "r"))) return;
  while (fgets(line, sizeof line, f)) { line[strcspn(line, "\n")] = 0; printf("[bench] earlier: %s\n", line); }
  fclose(f);
  fflush(stdout);
}
static void resumeWrite(int phase) {
  char path[600];
  FILE *f;
  if (!dados_caminho(path, sizeof path, RESUME_FILE) || !(f = fopen(path, "w"))) return;
  fprintf(f, "%d %d %d %d %d %d\n", phase, B.origRes, B.otherRes, B.savedPref, B.savedView, B.rowK);
  fclose(f);
}
static int resumeRead(void) {
  char path[600];
  FILE *f;
  int ph = 0;
  if (!dados_caminho(path, sizeof path, RESUME_FILE) || !(f = fopen(path, "r"))) return 0;
  if (fscanf(f, "%d %d %d %d %d %d", &ph, &B.origRes, &B.otherRes, &B.savedPref, &B.savedView, &B.rowK) != 6) ph = 0;
  fclose(f);
  return ph;
}
static void resumeDelete(void) {
  char path[600];
  if (dados_caminho(path, sizeof path, RESUME_FILE)) remove(path);
}

static int onScreen(int need) {
  switch (need) {
    case NEED_HOME: return app_home_recebe_teclas();
    case NEED_TITLE: return detail_aberto() && !detail_pessoa_aberta();
    case NEED_SEEALL: return vertudo_aberta();
    case NEED_ACTOR: return detail_pessoa_aberta();
    case NEED_BUBBLE: return spainel_aberto() || ilha_modal_aberto();
    default: return 1;
  }
}

// One Back toward the Home, or 0. Never on the plain Home: there the first Back asks to leave and a second one
// closes the app. Back only where it closes something known: a page over the Home (title, actor, Settings...),
// See all, the Continue panel, the card menu. The side menu closes by call.
static int backKey(void) {
  if (menu_aberto()) { menu_fechar(); return 0; }
  if (ilha_modal_aberto()) { ilha_modal_fechar(0); return 0; }
  if (!app_na_home() || vertudo_aberta() || spainel_aberto() || ctx_aberto()) return SDLK_ESCAPE;
  return 0;
}

static void applyPass(void) {
  const Pass *p = &PASSES[B.pass];
  ajustes_bench_vidro(p->glass, p->frost);
  gpun_preferencia(p->effects >= 0 ? p->effects : B.savedPref);
  gfx_medir_gl = !p->probe;
  gfx_assar_desligado = !p->cache;
}

// The TV's own refresh, in ms: 60, 50 or 48 Hz (a TV fed 24p content stays at 48), whichever is nearest to the usual
// frame. Taken from the whole run, not from each scene: a scene that really runs slow must not hide its own misses.
static double tvRefresh;
static double refreshOf(double usual) {
  static const double known[] = { 1000.0 / 60.0, 20.0, 1000.0 / 48.0 };
  double best = known[0];
  for (int i = 1; i < 3; i++) if (fabs(usual - known[i]) < fabs(usual - best)) best = known[i];
  if (tvRefresh <= 0.0 || best < tvRefresh) tvRefresh = best;
  return tvRefresh;
}
static int reported;   // the results were just written
static void report(const char *suffix) {
  reported = 1;
  const Scene *sc = &SCENES[B.scene];
  Sample *s = &B.s;
  int i, miss = 0;
  char settle[24];
  if (s->n <= 0) return;
  for (i = 0; i < s->n; i++) if (s->ms[i] > 17.5) miss++;
  if (s->pendZero && s->lastMove) snprintf(settle, sizeof settle, "%u", (unsigned)(s->pendZero - s->lastMove));
  else snprintf(settle, sizeof settle, s->lastMove ? "pending" : "-");
  out("[bench] %s %s%s n=%d p50=%.1f p95=%.1f p99=%.1f max=%.1f miss60=%.0f%% draw=%.1f draw-cpu=%.1f swap=%.1f "
      "swap95=%.1f fill=%.2f rects=%.0f progs=%.0f binds=%.0f upl=%ld txt=%ld txt-wait=%d/%df closed=%d settle=%s cache=%.2f bakes=%ld",
      PASSES[B.pass].name, sc->name, suffix, s->n, pct(s->ms, s->n, 50), pct(s->ms, s->n, 95), pct(s->ms, s->n, 99),
      pct(s->ms, s->n, 100), 100.0 * miss / s->n, s->draw / s->n, s->drawCpu / s->n, s->swap / s->n,
      pct(s->swapv, s->n, 95), s->fill / s->n, (double)s->rects / s->n, (double)s->progs / s->n,
      (double)s->binds / s->n, s->upl, s->txt, s->pendLast - s->pend0, s->pendFrames, txt_camadas_fechadas_total - s->closed0, settle,
      (double)s->copies / s->n, s->bakes);
  // Where the CPU time went: `gl` inside the draws' GL calls, `app` the rest of the draw, `txt-ms` rasterizing text
  // (part of app); cpu95/gl95 are the tails. In the probe pass, fin = the GPU's time after the CPU.
  // A picture thrown out (or arrived) in the late frame or the two before it: the TV shows a late frame up to two after
  // its cause. "of" is every frame like that, late or not: only a higher share than `none` points at pictures.
  { double period = refreshOf(pct(s->ms, s->n, 50));
    int late[3] = { 0 }, all[3] = { 0 };
    for (i = 0; i < s->n; i++) {
      int kind = 2;
      for (int k = i < 2 ? 0 : i - 2; k <= i; k++) { if (brief[k].gone) kind = 0; else if (brief[k].up && kind) kind = 1; }
      all[kind]++;
      if (brief[i].ms > period * 1.25) late[kind]++;
    }
    out("[bench] %s %s%s pictures: thrown-out=%ld back=%ld made-smaller=%ld compressed=%ld/%ldms most-at-once=%d/%.1fms missing=%.1f | late after: thrown-out %d of %d, arrived %d of %d, none %d of %d",
        PASSES[B.pass].name, sc->name, suffix, tex_despejos_total - s->gone0, tex_reloads - s->back0, tex_shrunk - s->small0,
        tex_packed - s->packed0, tex_pack_ms - s->packMs0, s->goneMost, s->goneMs, (double)(tex_n_falta - s->missing0) / s->n,
        late[0], all[0], late[1], all[1], late[2], all[2]); }
  if (PASSES[B.pass].probe)
    out("[bench] %s %s%s gpu: fin50=%.1f fin95=%.1f fin99=%.1f", PASSES[B.pass].name, sc->name, suffix,
        pct(s->finv, s->n, 50), pct(s->finv, s->n, 95), pct(s->finv, s->n, 99));
  else
    out("[bench] %s %s%s split: cpu95=%.1f gl=%.1f gl95=%.1f app=%.1f txt-ms=%.2f", PASSES[B.pass].name, sc->name,
        suffix, pct(s->cpuv, s->n, 95), s->gl / s->n, pct(s->glv, s->n, 95), (s->drawCpu - s->gl) / s->n,
        s->txtMs / s->n);
  // Late frames against the TV's own rhythm (it may run at 50 Hz): longer than the usual frame by over a quarter.
  { double period = refreshOf(pct(s->ms, s->n, 50));
    int late = 0;
    if (txt_slow.ms > 0.0)
      out("[bench] %s %s%s slowest text: %.1f (font %.1f clean %.1f evict %.1f draw %.1f) style %d font %d layer %d opened %d chars %d", PASSES[B.pass].name,
          sc->name, suffix, txt_slow.ms, txt_slow.font, txt_slow.clean, txt_slow.evict, txt_slow.draw, txt_slow.style, txt_slow.family,
          txt_slow.layer, txt_slow.opened, txt_slow.chars);
    memset(&txt_slow, 0, sizeof txt_slow);
    for (i = 0; i < s->n; i++) if (brief[i].ms > period * 1.25) late++;
    // `late` also counts a long frame made up for by a short one right after it, which nobody sees. `lost` is what the
    // screen really missed: the refreshes that went by in the scene's whole time, less the frames shown.
    { double total = 0.0;
      int lost;
      for (i = 0; i < s->n; i++) total += brief[i].ms;
      lost = (int)(total / period + 0.5) - s->n;
      out("[bench] %s %s%s late=%d/%d refresh=%.1f lost=%d", PASSES[B.pass].name, sc->name, suffix, late, s->n, period, lost > 0 ? lost : 0); }
  }
  { char w[1000];
    size_t o = 0;
    for (i = 0; i < NWORST && s->worst[i].ms > 0.0 && o < sizeof w - 120; i++) {
      const Worst *x = &s->worst[i];
      // out = GL time in clips and offscreen targets (part of draw); other = the frame's time outside draw, probe and
      // swap: events, uploads, updates (taken apart in worst-other below).
      o += (size_t)snprintf(w + o, sizeof w - o, " %.1f(draw %.1f cpu %.1f gl %.1f out %.1f swap %.1f fin %.1f other %.1f upl %d txt %d/%.1fms r%d p%d)",
                            x->ms, x->draw, x->cpu, x->gl, x->out, x->swap, x->fin, x->ms - x->draw - x->swap - x->fin,
                            x->upl, x->txt, x->txtMs, x->rects, x->progs);
    }
    if (o) out("[bench] %s %s%s worst:%s", PASSES[B.pass].name, sc->name, suffix, w);
    // The same frames' `other` taken apart: events, texture uploads, updates, the clear with its preparation (where
    // the backdrop bakes run), the end of the loop after the swap (the 3 s report), and how many bakes.
    o = 0;
    for (i = 0; i < NWORST && s->worst[i].ms > 0.0 && o < sizeof w - 100; i++) {
      const Worst *x = &s->worst[i];
      o += (size_t)snprintf(w + o, sizeof w - o, " %.1f(ev %.1f upl %.1f upd %.1f clr %.1f post %.1f bake %d tprep %.1f lock %.1f)",
                            x->ms, x->ev, x->bomb, x->upd, x->clr, x->post, x->bakes, x->txtPrep, x->lock);
    }
    if (o) out("[bench] %s %s%s worst-other:%s", PASSES[B.pass].name, sc->name, suffix, w);
    // The three frames before each: art = big pictures drawn with their full shader (in screens), strips = background
    // saving, copies = saved pictures used.
    for (i = 0; i < 3 && s->worst[i].ms > 0.0; i++) {
      int k;
      o = 0;
      for (k = s->worst[i].at - 3; k < s->worst[i].at; k++) if (k >= 0) {
        const Brief *b = &brief[k];
        o += (size_t)snprintf(w + o, sizeof w - o, " %.1f(cpu %.1f gl %.1f swap %.1f upl %.1f upd %.1f txt %.1f fill %.2f art %.2f strips %d copies %d)",
                              b->ms, b->cpu, b->gl, b->swap, b->upl, b->upd, b->txt, b->fill, b->full, b->strips, b->copies);
      }
      if (s->worst[i].ms > pct(s->ms, s->n, 50) * 1.1) {
        char where[1100];
        benchprof_text(s->worst[i].note, s->worst[i].notes, where, sizeof where);
        if (where[0]) out("[bench] %s %s%s where %.1f:%s", PASSES[B.pass].name, sc->name, suffix, s->worst[i].ms, where);
      }
      if (o) out("[bench] %s %s%s before %.1f:%s", PASSES[B.pass].name, sc->name, suffix, s->worst[i].ms, w);
    }
    // The three frames the GPU needed longest for (gpu-probe), else the three that filled most: screens per mode.
    { int seen[3] = { -1, -1, -1 }, k, m;
      for (i = 0; i < 3; i++) {
        double top = 0.0;
        for (k = 0; k < s->n; k++) {
          double v = PASSES[B.pass].probe ? s->finv[k] : brief[k].fill;
          if (v > top && k != seen[0] && k != seen[1]) { top = v; seen[i] = k; }
        }
        if (seen[i] < 0) break;
        k = seen[i];
        for (o = 0, m = 0; m < GFX_NMODOS && o < sizeof w - 24; m++)
          if (modeFill[k][m] >= 0.02f) o += (size_t)snprintf(w + o, sizeof w - o, " %d=%.2f", m, modeFill[k][m]);
        if (o) out("[bench] %s %s%s modes frame %d fin %.1f fill %.2f:%s", PASSES[B.pass].name, sc->name, suffix, k, s->finv[k],
                   brief[k].fill, w);
      } }
  }
}

static void restoreSettings(void) {
  gfx_medir_gl = 0;
  gfx_assar_desligado = 0;
  ajustes_bench_vidro(-1, -1);
  gpun_preferencia(B.savedPref);
  if (menu_aberto()) menu_fechar();
  if (ilha_modal_aberto()) ilha_modal_fechar(0);
  home_definir_vista(B.savedView);
  home_ir_topo();
}

static void finishPhase(void) {
  restoreSettings();
  B.active = 0;
  out("[bench] end of phase %d: glass, effects choice %d and view %d restored", B.phase, B.savedPref, B.savedView);
  if (B.phase == 1 && B.otherRes >= 0) {
    // The other resolution only applies at launch: save it, tell the person, close; the next launch resumes.
    resumeWrite(2);
    ajustes_bench_definir_resolucao(B.otherRes);
    out("[bench] next: resolution %d after the app is opened again (was %d)", B.otherRes, B.origRes);
    ilha_avisar("bench", ILHA_INFO, NULL, i18n("Teste de fluidez: o app vai fechar; abra de novo para continuar"), 9000u, 0);
    B.exitAt = SDL_GetTicks() + 7000u;
    return;
  }
  if (B.phase == 2) {
    ajustes_bench_definir_resolucao(B.origRes);
    resumeDelete();
    out("[bench] finished: resolution %d restored for the next launch", B.origRes);
    ilha_avisar("bench", ILHA_OK, NULL,
                i18n("Teste de fluidez concluído: o app vai fechar; abra de novo para voltar à sua resolução"), 9000u, 0);
    B.exitAt = SDL_GetTicks() + 7000u;
    return;
  }
  ilha_avisar("bench", ILHA_OK, NULL, i18n("Teste de fluidez concluído"), 6000u, 0);
}

static void abortRun(const char *why) {
  out("[bench] stopped: %s (pass %s, scene %s)", why, PASSES[B.pass].name, SCENES[B.scene].name);
  restoreSettings();
  B.active = 0;
  if (B.phase == 2) { ajustes_bench_definir_resolucao(B.origRes); resumeDelete(); }
  ilha_avisar("bench", ILHA_INFO, NULL, i18n("Teste de fluidez interrompido: um vídeo começou"), 8000u, 0);
}

static void resetStep(Uint32 now) {
  B.stepAt = now; B.nextKeyAt = now; B.pat = 0; B.lastCol = -1; B.stuck = 0; B.backTries = 0; B.actionDone = 0;
  B.lastRightAt = 0;
}
static void nextScene(Uint32 now) {
  memset(&B.s, 0, sizeof B.s);
  B.step = 0; B.skipScene = 0; B.waitAt = 0;
  resetStep(now);
  do {
    if (++B.scene >= NSCENES) {
      B.scene = 0;
      if (++B.pass >= NPASSES) { finishPhase(); return; }
      applyPass();
      out("[bench] pass %s (glass %d, frost %d, effects %d)", PASSES[B.pass].name, PASSES[B.pass].glass,
          PASSES[B.pass].frost, PASSES[B.pass].effects);
    }
  } while (PASSES[B.pass].route && !(SCENES[B.scene].core & PASSES[B.pass].route));
}

static void start(Uint32 now) {
  int w = 0, h = 0;
  SDL_Window *win = SDL_GL_GetCurrentWindow();
  if (win) SDL_GL_GetDrawableSize(win, &w, &h);
  B.active = 1; B.requested = 0;
  B.pass = 0; B.scene = 0; B.step = 0; B.skipScene = 0; B.waitAt = 0; B.exitAt = 0; B.rowsLogged = 0;
  memset(&B.s, 0, sizeof B.s);
  resetStep(now);
  if (B.phase == 1) {
    char path[600];
    B.savedPref = ajustes_gpu_efeitos();
    B.savedView = home_vista();
    B.origRes = ajustes_bench_resolucao();
    // One phase, at the person's resolution: no second launch (the resume path stays for a run of an older build).
    B.otherRes = -1;
    if (dados_caminho(path, sizeof path, RESULTS_FILE)) remove(path);
  } else {
    printEarlier();
  }
  // Row-to-end walks a different row each pass; phase 2 goes on from where phase 1 stopped (the resume file).
  if (B.phase == 1) B.rowK = 0;
  out("[bench] start: phase %d app=%s drawable=%dx%d layout=%d effects-choice=%d view=%d resolution=%d",
      B.phase, NV_VERSAO, w, h, ajustes_home_layout(), B.savedPref, B.savedView, ajustes_bench_resolucao());
  { const char *ext = (const char *)glGetString(GL_EXTENSIONS);
    char custos[300];
    out("[bench] gpu: %s | %s | timer-query=%s", (const char *)glGetString(GL_RENDERER),
        (const char *)glGetString(GL_VERSION), ext && strstr(ext, "GL_EXT_disjoint_timer_query") ? "yes" : "no");
    gfx_bench_custos(custos, sizeof custos);
    out("[bench] gl-costs: %s", custos[0] ? custos : "not measured (no offscreen target)"); }
  ilha_avisar("bench", ILHA_INFO, NULL, i18n("Teste de fluidez: não mexa no controle"), 5000u, 0);
  applyPass();
}

// The end of a PAT_TO_END step: its frames are reported, and the next step (no keys) measures the posters
// arriving, reported as "-settle" with the time from the last moving key to no texture pending.
static void endToEnd(Uint32 now) {
  Uint32 lm = B.s.lastMove, pz = B.s.pendZero;
  report("");
  memset(&B.s, 0, sizeof B.s);
  B.s.lastMove = lm;
  B.s.pendZero = pz;
  B.step++;
  resetStep(now);
}

static int keyFor(const Step *p, Uint32 now) {
  int k = p->key;
  if (!k || !p->every || now < B.nextKeyAt) return 0;
  B.nextKeyAt += (Uint32)p->every;
  if (B.nextKeyAt < now) B.nextKeyAt = now + (Uint32)p->every;   // a long frame must not fire a burst
  switch (p->pattern) {
    case PAT_SWING: k = (B.pat / 3) % 2 ? (k == SDLK_RIGHT ? SDLK_LEFT : SDLK_UP) : k; break;
    case PAT_SWING5: k = (B.pat / 5) % 2 ? (k == SDLK_RIGHT ? SDLK_LEFT : SDLK_UP) : k; break;
    case PAT_DOWN_UP: k = (B.pat / 5) % 2 ? SDLK_UP : SDLK_DOWN; break;
    case PAT_BROWSE: k = B.pat % 4 < 3 ? SDLK_RIGHT : (B.pat / 24) % 2 ? SDLK_UP : SDLK_DOWN; break;
    case PAT_LONG: k = (B.pat / 12) % 2 ? SDLK_UP : SDLK_DOWN; break;
    default: break;
  }
  B.pat++;
  // Up from the top of the Home goes to the top bar, and a Down there opens what it focuses: with fewer rows than
  // the pattern (a row limit) the Downs stop early and the Ups would overshoot.
  if (k == SDLK_UP && ((app_home_recebe_teclas() && home_foco_no_topo()) || detail_bench_ator_topo())) return 0;
  return k;
}

// Runs a step's action once, at its first frame. Returns 0 when the scene cannot go on (it is skipped).
static int runAction(const Step *p) {
  int r, c, n, vt, abre;
  switch (p->action) {
    case ACT_TOP: if (menu_aberto()) menu_fechar(); home_ir_topo(); break;
    case ACT_HOME_VIEW: if (menu_aberto()) menu_fechar(); home_definir_vista(0); home_ir_topo(); break;
    case ACT_GALLERY_ON: home_definir_vista(1); break;
    case ACT_GALLERY_OFF: home_definir_vista(0); break;
    case ACT_MENU_CLOSE: if (menu_aberto()) menu_fechar(); break;
    case ACT_ROW_FIXED: if (home_bench_fileira(0) < 0) return 0; break;
    case ACT_ROW_LATER: if (home_bench_fileira(2 + B.pass) < 0) return 0; break;
    case ACT_ROW_NEW: {
      // Never the fixed row (its posters are cached) while there is another one.
      int t = home_bench_fileiras(), row;
      if (!B.rowsLogged) {
        static char rows[1200];
        B.rowsLogged = 1;
        home_bench_fileiras_texto(rows, sizeof rows);
        out("[bench] rows (index:type:cards, * = usable, %d usable): %s", t, rows);
      }
      row = home_bench_fileira(t > 1 ? 1 + B.rowK++ % (t - 1) : 0);
      if (row < 0) return 0;
      home_bench_foco(&r, &c, &n, &vt, &abre);
      out("[bench] %s %s: row %d (%d cards%s)", PASSES[B.pass].name, SCENES[B.scene].name, row, n,
          vt ? " and See all" : "");
      break;
    }
    case ACT_OPEN_TITLE:
      home_bench_foco(&r, &c, &n, &vt, &abre);
      return abre ? 2 : 0;   // 2 = send OK now
    case ACT_SEE_ALL:
      home_bench_foco(&r, &c, &n, &vt, &abre);
      return (r >= 0 && vt && c == n) ? 2 : 0;
    case ACT_CHPLUS: app_bench_ch_mais(); if (!spainel_aberto() && !ilha_modal_aberto()) return 0; break;
    case ACT_CHPLUS_CLOSE:
      if (ilha_modal_aberto()) ilha_modal_fechar(0);
      else if (spainel_aberto()) app_bench_ch_mais();
      break;
    default: break;
  }
  return 1;
}

int bench_frame(double frameMs, double drawMs, double drawCpuMs, double swapMs, double fill, int uploads,
                int textLines, int rects, int progs, int binds) {
  const Scene *sc;
  const Step *p;
  Uint32 now = SDL_GetTicks();
  int key = 0, noteFrom;
  static int noteAt;
  const int afterReport = reported;   // this frame paid for writing the results: it is not the app's
  reported = 0;
  noteFrom = noteAt; noteAt = benchprof_mark();
  if (B.active && PASSES[B.pass].sampler) benchprof_start(); else benchprof_stop();
  if (B.exitAt && now >= B.exitAt) { B.exitAt = 0; home_bench_sair(); return 0; }
  if (!B.active) {
    if (!B.checkedResume && app_home_recebe_teclas()) {
      // A launch after phase 1 resumes at the other resolution. The marker moves to 3 before the pass starts, so
      // a crash in phase 2 cannot keep the person in the test's resolution: phase 3 only puts theirs back.
      int ph = resumeRead();
      B.checkedResume = 1;
      if (ph == 2) { resumeWrite(3); B.requested = 1; B.waitHome = 0; B.phase = 2; }
      else if (ph == 3) {
        ajustes_bench_definir_resolucao(B.origRes);
        resumeDelete();
        printEarlier();
        out("[bench] the second phase did not finish; resolution %d restored for the next launch", B.origRes);
      }
    }
    if (!B.requested) return 0;
    // Settings closes first; the run starts after a second of the Home owning the remote.
    B.waitHome = app_home_recebe_teclas() ? B.waitHome + 1 : 0;
    if (B.waitHome < 60) return 0;
    start(now);
    return 0;
  }
  // Never measure, and never press anything, over a video: OK somewhere unexpected started playback.
  if (player_aberto()) { abortRun("a video opened"); return 0; }
  sc = &SCENES[B.scene];
  p = &sc->steps[B.step];
  // An actor who had to be looked up opens by itself, while this step still waits: that is the screen it wants.
  if (B.step == 0 && !B.skipScene && B.waitAt == 0 && !onScreen(sc->need) &&
      !(p->action == ACT_ACTOR && detail_pessoa_aberta())) B.waitAt = now;
  if (B.waitAt) {
    // Up to 5 s for the screen to arrive (a title page opens once its data is in). A scene that needs the Home may
    // step back to it, one Back every 750 ms; the others wait.
    if (onScreen(sc->need)) { B.waitAt = 0; resetStep(now); }
    else if (now - B.waitAt < 5000u) {
      if (sc->need == NEED_HOME && now >= B.nextKeyAt) { B.nextKeyAt = now + 750u; return backKey(); }
      return 0;
    } else {
      out("[bench] %s %s SKIP: not on the expected screen (%s)", PASSES[B.pass].name, sc->name, app_tela_nome());
      nextScene(now);
      return 0;
    }
  }
  // The step's action, once at its first frame.
  if (p->action && p->action != ACT_MENU_TOGGLE && p->action != ACT_BACK_HOME && p->action != ACT_ACTOR &&
      p->action != ACT_BACK && !B.actionDone) {
    int r = runAction(p);
    B.actionDone = 1;
    if (!r) {
      out("[bench] %s %s SKIP: %s", PASSES[B.pass].name, sc->name,
          p->action == ACT_SEE_ALL ? "no See all card at the end of this row" :
          p->action == ACT_OPEN_TITLE ? "no card that opens a title page" :
          p->action == ACT_CHPLUS ? "CH+ opened nothing" : "no row to use");
      // The scenes that need what this one opens skip on their own (their screen never comes).
      nextScene(now);
      return 0;
    }
    if (r == 2) key = SDLK_RETURN;
  }
  if (p->action == ACT_BACK && !B.actionDone) { B.actionDone = 1; key = backKey(); }
  if (p->action == ACT_MENU_TOGGLE && p->every && now >= B.nextKeyAt) {
    B.nextKeyAt += (Uint32)p->every;
    if (menu_aberto()) menu_fechar(); else menu_abrir();
  }
  if (p->action == ACT_ACTOR) {
    // Waits for the cast's first id (up to the step's length), then the actor page is the next step.
    if (!detail_aberto()) { nextScene(now); return 0; }
    if (detail_pessoa_aberta() || detail_bench_ator()) {
      if (++B.step >= sc->n) nextScene(now); else resetStep(now);
      return 0;
    }
    if (now - B.stepAt >= (Uint32)p->ms) {
      out("[bench] %s %s SKIP: the cast had no id after %d s", PASSES[B.pass].name, sc->name, p->ms / 1000);
      nextScene(now);
    }
    return 0;
  }
  if (p->action == ACT_BACK_HOME && !app_home_recebe_teclas()) {
    // Stays until the Home owns the remote again: Back every 750 ms where it closes something, 10 tries at most.
    // The first one waits 500 ms: a Back just sent may still be closing its screen.
    if (now - B.stepAt >= 500u && now >= B.nextKeyAt && B.backTries < 10) { B.nextKeyAt = now + 750u; B.backTries++; return backKey(); }
    if (B.backTries < 10 || now - B.stepAt < 8000u) return 0;
  }
  if (p->measure && B.s.n < MAXF && !afterReport) {
    Sample *s = &B.s;
    int pend = 0;
    static long gone;
    static double goneMs;
    if (s->n == 0) { gone = s->gone0 = tex_despejos_total; s->back0 = tex_reloads; s->small0 = tex_shrunk; s->packed0 = tex_packed; s->packMs0 = tex_pack_ms; s->missing0 = tex_n_falta; goneMs = tex_gone_ms; }
    if (s->n == 0) { s->closed0 = txt_camadas_fechadas_total; s->pend0 = s->pendLast = txt_pendentes; }
    if (txt_pendentes != s->pendLast) { s->pendFrames++; s->pendLast = txt_pendentes; }
    s->ms[s->n] = frameMs; s->swapv[s->n] = swapMs;
    s->cpuv[s->n] = drawCpuMs; s->glv[s->n] = D.gl; s->finv[s->n] = D.fin;
    s->draw += drawMs; s->drawCpu += drawCpuMs; s->swap += swapMs; s->fill += fill;
    s->gl += D.gl; s->txtMs += D.txtMs;
    // The slowest frames, each with its own split (the means hide what one bad frame was made of).
    { int k = NWORST - 1, j;
      if (frameMs > s->worst[k].ms) {
        Worst x = { frameMs, drawMs, drawCpuMs, D.gl, D.outMs, swapMs, D.fin, D.txtMs, txt_prep_ms, tex_espera_ms, D.ev, D.bomb, D.upd, D.clr, D.post,
                    D.upl, textLines, rects, progs, D.bakes, s->n, 0, { { { 0 } } } };
        x.notes = benchprof_copy(noteFrom, noteAt, x.note);   // named later, in report()
        while (k > 0 && frameMs > s->worst[k - 1].ms) k--;
        for (j = NWORST - 1; j > k; j--) s->worst[j] = s->worst[j - 1];
        s->worst[k] = x;
      } }
    brief[s->n] = (Brief){ (float)frameMs, (float)drawCpuMs, (float)D.gl, (float)swapMs, (float)D.bomb, (float)D.upd, (float)D.txtMs,
                           (float)fill, (float)gfx_art_uncached,
                           (unsigned char)gfx_bake_strips, (unsigned char)gfx_assar_copias,
                           uploads > 0, tex_despejos_total > gone };
    if (tex_despejos_total - gone > s->goneMost) s->goneMost = (int)(tex_despejos_total - gone);
    if (tex_gone_ms - goneMs > s->goneMs) s->goneMs = tex_gone_ms - goneMs;
    gone = tex_despejos_total; goneMs = tex_gone_ms;
    for (int m = 0; m < GFX_NMODOS; m++) modeFill[s->n][m] = (float)gfx_fill_modo[m];
    s->upl += uploads; s->txt += textLines; s->rects += rects; s->progs += progs; s->binds += binds;
    s->copies += gfx_assar_copias; s->bakes += gfx_assar_assados;
    s->n++;
    tex_estatisticas(NULL, &pend, NULL, NULL, NULL);
    // Settle ends at the first frame with nothing pending that stays so: a new request starts it over.
    if (pend > 0) s->pendZero = 0;
    else if (!s->pendZero && s->lastMove) s->pendZero = now;
  }
  if (!key) key = keyFor(p, now);
  if (key && key != SDLK_ESCAPE && p->measure && p->pattern != PAT_TO_END) { B.s.lastMove = now; B.s.pendZero = 0; }
  if (p->pattern == PAT_TO_END && key == SDLK_RIGHT) {
    // Two presses in a row that did not move the focus: the end of the row. Settle counts from the last press
    // that moved it (the presses at the end move nothing).
    int r, c, n, vt, abre;
    home_bench_foco(&r, &c, &n, &vt, &abre);
    B.stuck = (c == B.lastCol) ? B.stuck + 1 : 0;
    if (c != B.lastCol && B.lastRightAt) { B.s.lastMove = B.lastRightAt; B.s.pendZero = 0; }
    B.lastCol = c;
    B.lastRightAt = now;
    if (B.stuck >= 2) {
      if (vt && c == n) out("[bench] %s %s: end of the row: the See all card after %d cards", PASSES[B.pass].name, sc->name, n);
      else out("[bench] %s %s: end of the row at card %d of %d", PASSES[B.pass].name, sc->name, c + 1, n);
      endToEnd(now);
      return 0;
    }
  }
  if (p->pattern == PAT_TO_END && now - B.stepAt >= (Uint32)p->ms) { endToEnd(now); return key; }
  if (now - B.stepAt >= (Uint32)p->ms) {
    int last = B.step + 1 >= sc->n;
    if (p->measure && (last || !sc->steps[B.step + 1].measure)) {
      // A measured window that ended off its screen measured something else. The opening scenes end on what
      // they opened; bubble-scroll ends with the bubble closing.
      int valid = sc->need == NEED_ANY || onScreen(sc->need) || sc->steps == BUBBLE_SCROLL ||
                  (sc->steps == TITLE_OPEN && detail_aberto()) || (sc->steps == SEEALL_OPEN && vertudo_aberta()) ||
                  (sc->steps == BUBBLE_OPEN && (spainel_aberto() || ilha_modal_aberto())) ||
                  ((sc->steps == ACTOR_OPEN || sc->steps == ACTOR_FILMS) && detail_pessoa_aberta());
      if (!valid)
        out("[bench] %s %s SKIP: left the expected screen (%s)", PASSES[B.pass].name, sc->name, app_tela_nome());
      else report(B.step > 0 && sc->steps[B.step - 1].pattern == PAT_TO_END ? "-settle" : "");
      memset(&B.s, 0, sizeof B.s);
    }
    if (last) nextScene(now);
    else { B.step++; resetStep(now); }
  }
  return key;
}
