// Smoothness test. See bench.h.
#include "bench.h"
#include <SDL2/SDL.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "ajustes.h"
#include "app.h"
#include "detail.h"
#include "gpunivel.h"
#include "home.h"
#include "idioma.h"
#include "ilha.h"
#include "menu.h"
#include "resolucao.h"

// ---- script -----------------------------------------------------------------
// One step: `frames` long; `key` is sent every `every` frames following `pattern`; `measure` collects the frames.
enum { ACT_NONE, ACT_TOP, ACT_GALLERY_ON, ACT_GALLERY_OFF, ACT_MENU_TOGGLE, ACT_BACK_HOME, ACT_MENU_CLOSE };
enum { PAT_SAME, PAT_SWING, PAT_DOWN_UP };   // SWING: 3 right, 3 left. DOWN_UP: 5 down, 5 up.
enum { NEED_ANY, NEED_HOME, NEED_TITLE };
typedef struct { int frames, key, every, pattern, measure, action; } Step;
typedef struct { const char *name; int need; const Step *steps; int n; } Scene;

#define SETTLE 60
#define WINDOW 300
static const Step IDLE[] = {
  { 1, 0, 0, 0, 0, ACT_TOP }, { SETTLE * 2, 0, 0, 0, 0, 0 }, { WINDOW / 2, 0, 0, 0, 1, 0 },
};
static const Step HERO[] = {
  { 1, 0, 0, 0, 0, ACT_TOP }, { SETTLE, 0, 0, 0, 0, 0 }, { WINDOW, SDLK_RIGHT, 45, PAT_SAME, 1, 0 },
};
static const Step ROWS[] = {
  { 1, 0, 0, 0, 0, ACT_TOP }, { SETTLE, 0, 0, 0, 0, 0 }, { WINDOW, SDLK_DOWN, 28, PAT_DOWN_UP, 1, 0 },
};
static const Step ROW[] = {
  { 1, 0, 0, 0, 0, ACT_TOP }, { SETTLE, 0, 0, 0, 0, 0 }, { 1, SDLK_DOWN, 1, PAT_SAME, 0, 0 },
  { SETTLE, 0, 0, 0, 0, 0 }, { WINDOW, SDLK_RIGHT, 12, PAT_SWING, 1, 0 },
};
static const Step MENU[] = {
  { 1, 0, 0, 0, 0, ACT_TOP }, { SETTLE, 0, 0, 0, 0, 0 }, { WINDOW, 0, 40, PAT_SAME, 1, ACT_MENU_TOGGLE },
  { 1, 0, 0, 0, 0, ACT_MENU_CLOSE }, { SETTLE, 0, 0, 0, 0, 0 },
};
static const Step GALLERY_ROW[] = {
  { 1, 0, 0, 0, 0, ACT_GALLERY_ON }, { SETTLE * 2, 0, 0, 0, 0, 0 }, { 1, SDLK_DOWN, 1, PAT_SAME, 0, 0 },
  { SETTLE, 0, 0, 0, 0, 0 }, { WINDOW, SDLK_RIGHT, 12, PAT_SWING, 1, 0 },
};
static const Step GALLERY_ROWS[] = {
  { 1, 0, 0, 0, 0, ACT_TOP }, { SETTLE, 0, 0, 0, 0, 0 }, { WINDOW, SDLK_DOWN, 28, PAT_DOWN_UP, 1, 0 },
  { 1, 0, 0, 0, 0, ACT_GALLERY_OFF }, { SETTLE * 2, 0, 0, 0, 0, 0 },
};
static const Step TITLE_OPEN[] = {
  { 1, 0, 0, 0, 0, ACT_TOP }, { SETTLE, 0, 0, 0, 0, 0 }, { 1, SDLK_DOWN, 1, PAT_SAME, 0, 0 },
  { SETTLE, 0, 0, 0, 0, 0 }, { 150, SDLK_RETURN, 1000, PAT_SAME, 1, 0 },
};
static const Step TITLE_SCROLL[] = {
  { SETTLE, 0, 0, 0, 0, 0 }, { WINDOW, SDLK_DOWN, 20, PAT_DOWN_UP, 1, 0 },
  { 1, 0, 0, 0, 0, ACT_BACK_HOME }, { SETTLE * 2, 0, 0, 0, 0, 0 },
};
#define N(a) ((int)(sizeof a / sizeof *a))
static const Scene SCENES[] = {
  { "home-idle", NEED_HOME, IDLE, N(IDLE) },
  { "hero-slides", NEED_HOME, HERO, N(HERO) },
  { "rows-down-up", NEED_HOME, ROWS, N(ROWS) },
  { "row-left-right", NEED_HOME, ROW, N(ROW) },
  { "menu-open-close", NEED_HOME, MENU, N(MENU) },
  { "gallery-row", NEED_HOME, GALLERY_ROW, N(GALLERY_ROW) },
  { "gallery-rows", NEED_HOME, GALLERY_ROWS, N(GALLERY_ROWS) },
  { "title-open", NEED_HOME, TITLE_OPEN, N(TITLE_OPEN) },
  { "title-scroll", NEED_TITLE, TITLE_SCROLL, N(TITLE_SCROLL) },
};
#define NSCENES N(SCENES)
// gpun_preferencia: 1 complete, 2 light, 3 minimal.
static const int EFFECTS[] = { 1, 2, 3 };
static const char *const EFFECTS_NAME[] = { "complete", "light", "minimal" };
#define NEFFECTS N(EFFECTS)

// ---- state ------------------------------------------------------------------
#define MAXF 600
typedef struct { double ms[MAXF], draw, swap, swapv[MAXF], fill; long upl, txt; int n; } Sample;
typedef struct { double p50, p95, miss; int ok; } Result;
static struct {
  int requested, active, waitHome;
  int effect, scene, step, q, pat;
  int savedPref, savedView, backTries;
  Sample s;
  Result res[NEFFECTS][NSCENES];
} B;

void bench_request(void) { B.requested = 1; B.waitHome = 0; }
int  bench_active(void) { return B.active; }

static int cmpd(const void *a, const void *b) {
  double x = *(const double *)a, y = *(const double *)b;
  return x < y ? -1 : x > y;
}
static double pct(const double *v, int n, double p) {
  double t[MAXF];
  int k;
  if (n <= 0) return 0.0;
  memcpy(t, v, sizeof *t * (size_t)n);
  qsort(t, (size_t)n, sizeof *t, cmpd);
  k = (int)ceil(p / 100.0 * n) - 1;
  return t[k < 0 ? 0 : k >= n ? n - 1 : k];
}

static int onScreen(int need) {
  if (need == NEED_HOME) return app_home_recebe_teclas();
  if (need == NEED_TITLE) return detail_aberto();
  return 1;
}

static void report(void) {
  const Scene *sc = &SCENES[B.scene];
  Sample *s = &B.s;
  Result *r = &B.res[B.effect][B.scene];
  int i, miss = 0;
  for (i = 0; i < s->n; i++) if (s->ms[i] > 17.5) miss++;
  r->p50 = pct(s->ms, s->n, 50); r->p95 = pct(s->ms, s->n, 95);
  r->miss = s->n ? 100.0 * miss / s->n : 0.0; r->ok = s->n > 0;
  printf("[bench] %s %s n=%d p50=%.1f p95=%.1f p99=%.1f max=%.1f miss60=%.0f%% draw=%.1f swap=%.1f swap95=%.1f "
         "fill=%.2f upl=%ld txt=%ld\n",
         EFFECTS_NAME[B.effect], sc->name, s->n, r->p50, r->p95, pct(s->ms, s->n, 99), pct(s->ms, s->n, 100),
         r->miss, s->n ? s->draw / s->n : 0.0, s->n ? s->swap / s->n : 0.0, pct(s->swapv, s->n, 95),
         s->n ? s->fill / s->n : 0.0, s->upl, s->txt);
  fflush(stdout);
}

static void finish(void) {
  int e, c;
  gpun_preferencia(B.savedPref);
  if (menu_aberto()) menu_fechar();
  home_definir_vista(B.savedView);
  home_ir_topo();
  printf("[bench] end: effects choice %d and view %d restored\n", B.savedPref, B.savedView);
  for (c = 0; c < NSCENES; c++) {
    char line[400];
    int n = snprintf(line, sizeof line, "[bench] summary %-16s", SCENES[c].name);
    for (e = 0; e < NEFFECTS && n > 0 && n < (int)sizeof line; e++) {
      const Result *r = &B.res[e][c];
      n += r->ok ? snprintf(line + n, sizeof line - (size_t)n, " | %s p50=%.1f p95=%.1f miss60=%.0f%%",
                            EFFECTS_NAME[e], r->p50, r->p95, r->miss)
                 : snprintf(line + n, sizeof line - (size_t)n, " | %s skipped", EFFECTS_NAME[e]);
    }
    printf("%s\n", line);
  }
  fflush(stdout);
  B.active = 0;
  ilha_avisar("bench", ILHA_OK, NULL, i18n("Teste de fluidez concluído"), 6000u, 0);
}

static void nextScene(void) {
  B.scene++; B.step = 0; B.q = 0; B.pat = 0; B.backTries = 0;
  memset(&B.s, 0, sizeof B.s);
  if (B.scene >= NSCENES) {
    B.scene = 0;
    if (++B.effect >= NEFFECTS) { finish(); return; }
    gpun_preferencia(EFFECTS[B.effect]);
  }
}

static void start(void) {
  int w = 0, h = 0;
  SDL_Window *win = SDL_GL_GetCurrentWindow();
  if (win) SDL_GL_GetDrawableSize(win, &w, &h);
  memset(&B.res, 0, sizeof B.res);
  B.active = 1; B.requested = 0;
  B.effect = 0; B.scene = 0; B.step = 0; B.q = 0; B.pat = 0; B.backTries = 0;
  memset(&B.s, 0, sizeof B.s);
  B.savedPref = ajustes_gpu_efeitos();
  B.savedView = home_vista();
  printf("[bench] start: app=%s drawable=%dx%d layout=%d effects-choice=%d view=%d (720p needs a restart: "
         "Settings > Resolution, reopen, run again)\n", NV_VERSAO, w, h, ajustes_home_layout(), B.savedPref, B.savedView);
  fflush(stdout);
  ilha_avisar("bench", ILHA_INFO, NULL, i18n("Teste de fluidez: não mexa no controle"), 5000u, 0);
  gpun_preferencia(EFFECTS[0]);
}

static int keyFor(const Step *p) {
  int k = p->key;
  if (!k || !p->every || B.q % p->every) return 0;
  if (p->pattern == PAT_SWING) k = (B.pat / 3) % 2 ? SDLK_LEFT : SDLK_RIGHT;
  else if (p->pattern == PAT_DOWN_UP) k = (B.pat / 5) % 2 ? SDLK_UP : SDLK_DOWN;
  B.pat++;
  return k;
}

int bench_frame(double frameMs, double drawMs, double swapMs, double fill, int uploads, int textLines) {
  const Scene *sc;
  const Step *p;
  int key = 0;
  if (!B.active) {
    if (!B.requested) return 0;
    // Settings closes first; the run starts after a second of Home owning the remote.
    B.waitHome = app_home_recebe_teclas() ? B.waitHome + 1 : 0;
    if (B.waitHome < 60) return 0;
    start();
    return 0;
  }
  sc = &SCENES[B.scene];
  p = &sc->steps[B.step];
  if (B.q == 0 && B.step == 0 && !onScreen(sc->need)) {
    printf("[bench] %s %s SKIP: not on the expected screen (%s)\n", EFFECTS_NAME[B.effect], sc->name, app_tela_nome());
    fflush(stdout);
    // Back to the Home before the next scene: up to 5 Back presses, one every 30 frames.
    if (!app_home_recebe_teclas() && B.backTries < 150) { B.backTries++; return B.backTries % 30 == 1 ? SDLK_ESCAPE : 0; }
    nextScene();
    return 0;
  }
  if (B.q == 0) {
    switch (p->action) {
      case ACT_TOP: if (menu_aberto()) menu_fechar(); home_ir_topo(); break;
      case ACT_GALLERY_ON: home_definir_vista(1); break;
      case ACT_GALLERY_OFF: home_definir_vista(B.savedView); break;
      case ACT_MENU_CLOSE: if (menu_aberto()) menu_fechar(); break;
      default: break;
    }
  }
  if (p->action == ACT_MENU_TOGGLE && p->every && B.q % p->every == 0) {
    if (menu_aberto()) menu_fechar(); else menu_abrir();
  }
  if (p->action == ACT_BACK_HOME && !app_home_recebe_teclas()) {
    // Stay on this step until the Home owns the remote again (Back every 30 frames, 10 tries at most).
    if (B.q % 30 == 0 && B.backTries++ < 10) key = SDLK_ESCAPE;
    if (B.backTries < 10) { B.q++; return key; }
  }
  if (p->measure && B.s.n < MAXF) {
    Sample *s = &B.s;
    s->ms[s->n] = frameMs; s->swapv[s->n] = swapMs;
    s->draw += drawMs; s->swap += swapMs; s->fill += fill; s->upl += uploads; s->txt += textLines;
    s->n++;
  }
  key = keyFor(p);
  if (++B.q >= p->frames) {
    if (p->measure) {
      // A measured window that ended off its screen measured something else.
      if (!onScreen(sc->need) && !(sc->need == NEED_HOME && detail_aberto() && !strcmp(sc->name, "title-open"))) {
        printf("[bench] %s %s SKIP: left the expected screen (%s)\n", EFFECTS_NAME[B.effect], sc->name, app_tela_nome());
        fflush(stdout);
      } else report();
      memset(&B.s, 0, sizeof B.s);
    }
    B.q = 0; B.pat = 0;
    if (++B.step >= sc->n) nextScene();
  }
  return key;
}
