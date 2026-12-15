// Every removal-guide step, shown and hidden; says which toggles change no pixel.
// Tracked on purpose (git add -f): it was lost once with a deleted worktree. WALK_ONLY=key1,key2 limits the steps.
#include "nvtmp.h"
#include "ajustes.h"
#include "catalogo.h"
#include "gfx.h"
#include "text.h"
#include "tex_cache.h"
#include "sizes.h"
#include "sizeguide.h"
#include "home.h"
#include "pieces.h"
#include "removeguide.h"
#include "layout.h"
#include <SDL2/SDL.h>
#include <SDL2/SDL_image.h>
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static const char *pre;
static void quadros(int n) {
  static Uint32 rel = 100000;
  for (int i = 0; i < n; i++) {
    rel = SDL_GetTicks();
    SDL_PumpEvents(); txt_novo_quadro(); tex_novo_quadro(); tex_bombear(8);
    sizeguide_update(1.f / 60, rel);
    glClearColor(.025f, .025f, .03f, 1); glClear(GL_COLOR_BUFFER_BIT);
    gfx_novo_quadro();
    sizeguide_draw(rel);
    SDL_Delay(8);   // frames run faster than the clock the animations use
  }
}
static void foto(const char *nome) {
  static unsigned char q[1920 * 1080 * 3];
  SDL_Surface *s = SDL_CreateRGBSurface(0, 1920, 1080, 24, 0xff, 0xff00, 0xff0000, 0);
  char cam[700];
  quadros(12);
  glPixelStorei(GL_PACK_ALIGNMENT, 1);
  glReadPixels(0, 0, 1920, 1080, GL_RGB, GL_UNSIGNED_BYTE, q);
  for (int y = 0; y < 1080; y++) memcpy((char *)s->pixels + y * s->pitch, q + (size_t)(1079 - y) * 1920 * 3, 1920 * 3);
  snprintf(cam, sizeof cam, "%s-%s.bmp", pre, nome);
  SDL_SaveBMP(s, cam);
  SDL_FreeSurface(s);
}
static void tecla(SDL_Keycode k) {
  SDL_Event e = {0};
  e.type = SDL_KEYDOWN; e.key.keysym.sym = k; sizeguide_event(&e);
  e.type = SDL_KEYUP; sizeguide_event(&e);
  quadros(2);
}

static unsigned char walked[1024];
static unsigned char A[1920 * 1080 * 3], B[1920 * 1080 * 3], T[1920 * 1080 * 3];
static void ler(unsigned char *q) { quadros(12); glPixelStorei(GL_PACK_ALIGNMENT, 1); glReadPixels(0, 0, 1920, 1080, GL_RGB, GL_UNSIGNED_BYTE, q); }
// Pixels that differ, leaving out the guide's card (its "shown/hidden" word changes).
static int dif(const unsigned char *a, const unsigned char *b) {
  int n = 0, topo = removeguide_card_top();
  for (int y = 0; y < 1080; y++) for (int x = 0; x < 1920; x++) {
    int sy = 1079 - y, cartao = topo ? (sy >= 32 && sy < 222 && x >= 1208 && x < 1888) : (sy >= 858 && sy < 1048 && x >= 430 && x < 1110);   // the guide's card
    size_t i = ((size_t)y * 1920 + x) * 3;
    if (!cartao && (abs(a[i] - b[i]) > 8 || abs(a[i + 1] - b[i + 1]) > 8)) n++;
  }
  return n;
}
// A picture of the settled screen: capture until two in a row agree (animations done).
static void le(unsigned char *q) {
  ler(q);
  for (int k = 0; k < 40; k++) { ler(T); if (dif(q, T) <= 12) return; memcpy(q, T, sizeof A); }
}
static int difere(void) { return dif(A, B); }

int main(int argc, char **argv) {
  const char *dir = getenv("NUVIO_DADOS"), *only = getenv("WALK_ONLY");
  char nome[64];
  pre = argc > 1 ? argv[1] : "remove";
  if (only && !*only) only = 0;
  SDL_SetHint(SDL_HINT_OPENGL_ES_DRIVER, "1");   // ANGLE: harmless on Linux
  assert(SDL_Init(SDL_INIT_VIDEO | SDL_INIT_TIMER) == 0);
  IMG_Init(IMG_INIT_PNG | IMG_INIT_JPG);
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_ES); SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 2); SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 0);
  SDL_Window *win = SDL_CreateWindow("remove", 0, 0, 1920, 1080, SDL_WINDOW_OPENGL); assert(win);
  SDL_GLContext gl = SDL_GL_CreateContext(win); assert(gl);
  glViewport(0, 0, 1920, 1080); gfx_tamanho_alvo(1920, 1080); assert(gfx_iniciar());
  assert(txt_iniciar("deploy/app", 1)); tex_iniciar(64);
  gfx_icones_dir("deploy/app/art");
  ajustes_dir(dir); ajustes_iniciar();
  for (int i = 0; i < PIECE_COUNT; i++) piece_set((PieceId)i, 1);
  removeguide_todos(1);   // the sample world draws every row-borne element
  removeguide_open();
  foto("00-menu");
  tecla(SDLK_RETURN);   // all
  { int s = 0, falhas = 0;
    for (;;) {
      int id = removeguide_piece_now(), n;
      if (id < 0 || s > 400) break;
      s++; walked[id] = 1;
      if (only && !strstr(only, piece_key((PieceId)id))) { tecla(SDLK_RETURN); continue; }
      quadros(30);
      le(A);
      snprintf(nome, sizeof nome, "%02d-a", s); foto(nome);
      tecla(SDLK_DOWN);
      le(B);
      snprintf(nome, sizeof nome, "%02d-b", s); foto(nome);
      n = difere();
      printf("step %02d %-52s changed %6d px%s\n", s, piece_name((PieceId)id), n, n < 30 ? "   <-- FAIL" : "");
      if (n < 30) falhas++;
      tecla(SDLK_UP);
      tecla(SDLK_RETURN);
    }
    if (!only)
      for (int k = 0; k < removeguide_steps(); k++) {
        int pc = removeguide_step_piece(k);
        if (removeguide_step_offered(k) && pc >= 0 && !walked[pc]) { printf("NOT WALKED: step %d %s\n", k, piece_name((PieceId)pc)); falhas++; }
      }
    printf("steps %d, steps with no visible change %d\n", s, falhas);
    if (falhas) { puts("FAIL: remove"); return 1; } }
  puts("PASS: remove");
  return 0;
}
