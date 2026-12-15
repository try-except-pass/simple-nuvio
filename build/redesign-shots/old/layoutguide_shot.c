// Pictures of the layout guide cards: banner groups (active rows, card position), the page list. Settings come from the data folder
// (put "homeLayoutLocal 1" in build/redesign-shots/old/user/ajustes.txt for Padrao).
#include "nvtmp.h"
#include "ajustes.h"
#include "catalogo.h"
#include "gfx.h"
#include "text.h"
#include "tex_cache.h"
#include "layoutguide.h"
#include <SDL2/SDL.h>
#include <SDL2/SDL_image.h>
#include <assert.h>
#include <stdio.h>
#include <string.h>
#ifdef _WIN32
#include <stdlib.h>
#include <windows.h>
#endif

static const char *pre;
static void quadros(int n) {
  static Uint32 rel = 100000;
  for (int i = 0; i < n; i++) {
    rel = SDL_GetTicks();
    SDL_PumpEvents(); txt_novo_quadro(); tex_novo_quadro(); tex_bombear(8);
    layoutguide_update(1.f / 60, rel);
    glClearColor(.2f, .25f, .3f, 1); glClear(GL_COLOR_BUFFER_BIT);
    gfx_novo_quadro();
    layoutguide_draw(rel);
    SDL_Delay(1);
  }
}
static void foto(const char *nome) {
  static unsigned char q[1920 * 1080 * 3];
  SDL_Surface *s = SDL_CreateRGBSurface(0, 1920, 1080, 24, 0xff, 0xff00, 0xff0000, 0);
  char cam[700];
  quadros(90);
  glPixelStorei(GL_PACK_ALIGNMENT, 1);
  glReadPixels(0, 0, 1920, 1080, GL_RGB, GL_UNSIGNED_BYTE, q);
  for (int y = 0; y < 1080; y++) memcpy((char *)s->pixels + y * s->pitch, q + (size_t)(1079 - y) * 1920 * 3, 1920 * 3);
  snprintf(cam, sizeof cam, "%s-%s.bmp", pre, nome);
  SDL_SaveBMP(s, cam);
  SDL_FreeSurface(s);
}
static void tecla(SDL_Keycode k) {
  SDL_Event e = {0};
  e.type = SDL_KEYDOWN; e.key.keysym.sym = k; layoutguide_event(&e);
  e.type = SDL_KEYUP; layoutguide_event(&e);
  quadros(2);
}

int main(int argc, char **argv) {
  const char *dir = getenv("NUVIO_DADOS");
#ifdef _WIN32
  _set_abort_behavior(0, _WRITE_ABORT_MSG | _CALL_REPORTFAULT); SetErrorMode(SEM_FAILCRITICALERRORS | SEM_NOGPFAULTERRORBOX);   // no dialog box if an assert fails
#endif
  pre = argc > 1 ? argv[1] : "lg";
  SDL_SetHint(SDL_HINT_OPENGL_ES_DRIVER, "1");
  assert(SDL_Init(SDL_INIT_VIDEO | SDL_INIT_TIMER) == 0);
  IMG_Init(IMG_INIT_PNG | IMG_INIT_JPG);
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_ES); SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 2); SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 0);
  SDL_Window *win = SDL_CreateWindow("lg", 0, 0, 1920, 1080, SDL_WINDOW_OPENGL); assert(win);
  SDL_GLContext gl = SDL_GL_CreateContext(win); assert(gl);
  glViewport(0, 0, 1920, 1080); gfx_tamanho_alvo(1920, 1080); assert(gfx_iniciar());
  assert(txt_iniciar("deploy/app", 1)); tex_iniciar(64);
  gfx_icones_dir("deploy/app/art");
  ajustes_dir(dir); ajustes_iniciar();

  layoutguide_open(-1);
  foto("0-pages");
  tecla(SDLK_ESCAPE);
  layoutguide_open(0);
  foto("1-banner");
  for (int i = 0; i < 4; i++) tecla(SDLK_DOWN);
  tecla(SDLK_RETURN);
  foto("2-what-appears");
  puts("PASS: layoutguide shots");
  return 0;
}
