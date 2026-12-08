#include "window.h"
#include "../app.h"
#include "../gfx.h"
#include "../gl_compat.h"
#include "../layout.h"
#include "../player.h"
#include "../ponteiro.h"
#include "../spotlight.h"
#include "../teclado.h"
#include "../trailer.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static SDL_Window *window;
static GLuint fbo, tex;
static int renderW = 1920, renderH = 1080;

// Largest 16:9 rectangle inside W x H, centred.
static void fit(int W, int H, int *x, int *y, int *w, int *h) {
  *w = W; *h = W * 9 / 16;
  if (*h > H) { *h = H; *w = H * 16 / 9; }
  *x = (W - *w) / 2; *y = (H - *h) / 2;
}

static SDL_GLContext tryOpen(const char *title, int w, int h) {
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_ES);
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 2);
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 0);
  SDL_GL_SetAttribute(SDL_GL_RED_SIZE, 8);
  SDL_GL_SetAttribute(SDL_GL_GREEN_SIZE, 8);
  SDL_GL_SetAttribute(SDL_GL_BLUE_SIZE, 8);
  SDL_GL_SetAttribute(SDL_GL_ALPHA_SIZE, 8);
  window = SDL_CreateWindow(title, SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED, w, h,
                            SDL_WINDOW_OPENGL | SDL_WINDOW_RESIZABLE | SDL_WINDOW_ALLOW_HIGHDPI);
  return window ? SDL_GL_CreateContext(window) : NULL;
}

SDL_Window *nv_win_open(const char *title) {
  SDL_Rect area = { 0, 0, 1280, 720 };
  SDL_DisplayMode mode;
  int x, y, w, h;
  SDL_GetDisplayUsableBounds(0, &area);
  fit(area.w * 85 / 100, area.h * 85 / 100, &x, &y, &w, &h);
  if (SDL_GetDesktopDisplayMode(0, &mode) == 0) {
    fit(mode.w, mode.h, &x, &y, &renderW, &renderH);
    if (renderW < 1280) { renderW = 1280; renderH = 720; }
    if (renderW > 3840) { renderW = 3840; renderH = 2160; }
  }
  if (tryOpen(title, w, h)) return window;
  // ANGLE's Direct3D backend can refuse (no desktop, odd driver): use OpenGL.
  // It reads the variable when EGL loads, so video restarts from scratch.
  printf("[windows] contexto D3D11 falhou (%s): tentando ANGLE_DEFAULT_PLATFORM=gl\n", SDL_GetError());
  if (window) SDL_DestroyWindow(window);
  SDL_QuitSubSystem(SDL_INIT_VIDEO);
  setenv("ANGLE_DEFAULT_PLATFORM", "gl", 1);
  if (SDL_InitSubSystem(SDL_INIT_VIDEO) == 0 && tryOpen(title, w, h)) return window;
  if (window) SDL_DestroyWindow(window);
  return window = NULL;
}

void nv_win_render_size(int *w, int *h) { *w = renderW; *h = renderH; }
unsigned nv_win_fbo(void) { return fbo; }

void nv_win_frame_begin(void) {
  if (!fbo) {
    glGenTextures(1, &tex);
    glBindTexture(GL_TEXTURE_2D, tex);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, renderW, renderH, 0, GL_RGBA, GL_UNSIGNED_BYTE, NULL);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glGenFramebuffers(1, &fbo);
    glBindFramebuffer(GL_FRAMEBUFFER, fbo);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, tex, 0);
    if (glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE)
      printf("[windows] offscreen %dx%d incompleto\n", renderW, renderH);
    glBindTexture(GL_TEXTURE_2D, 0);
    gfx_tex_esquecer(0);
  }
  glBindFramebuffer(GL_FRAMEBUFFER, fbo);
  glViewport(0, 0, renderW, renderH);
}

// NUVIO_FRAME_DUMP=file.bmp saves the window once, NUVIO_FRAME_DUMP_MS after
// start (default 10000), to check the drawing without a visible desktop.
static void dumpFrame(int w, int h) {
  static int done;
  const char *path = getenv("NUVIO_FRAME_DUMP"), *ms = getenv("NUVIO_FRAME_DUMP_MS");
  if (done || !path || SDL_GetTicks() < (Uint32)(ms ? atoi(ms) : 10000)) return;
  done = 1;
  SDL_Surface *s = SDL_CreateRGBSurfaceWithFormat(0, w, h, 32, SDL_PIXELFORMAT_RGBA32);
  unsigned char *row = malloc((size_t)w * 4);
  if (s && row) {
    glReadPixels(0, 0, w, h, GL_RGBA, GL_UNSIGNED_BYTE, s->pixels);
    // GL rows come bottom-up; the window's alpha is not part of the picture.
    for (int y = 0; y < h / 2; y++) {
      unsigned char *a = (unsigned char *)s->pixels + (size_t)y * s->pitch;
      unsigned char *b = (unsigned char *)s->pixels + (size_t)(h - 1 - y) * s->pitch;
      memcpy(row, a, (size_t)w * 4); memcpy(a, b, (size_t)w * 4); memcpy(b, row, (size_t)w * 4);
    }
    for (int y = 0; y < h; y++)
      for (int x = 0; x < w; x++) ((unsigned char *)s->pixels)[(size_t)y * s->pitch + x * 4 + 3] = 255;
    printf("[windows] frame %dx%d -> %s: %s\n", w, h, path,
           SDL_SaveBMP(s, path) ? SDL_GetError() : "ok");
    fflush(stdout);
  }
  free(row);
  SDL_FreeSurface(s);
}

void nv_win_present(void) {
  int W = 0, H = 0, x, y, w, h;
  float aspect = gfx_tex_aspect_atual, opacity = gfx_opacidade_grupo;
  SDL_GL_GetDrawableSize(window, &W, &H);
  fit(W, H, &x, &y, &w, &h);
  int video[4];
  unsigned videoTex = video_win_quadro(w, h, video);
  glBindFramebuffer(GL_FRAMEBUFFER, 0);
  glDisable(GL_SCISSOR_TEST);
  glViewport(0, 0, W, H);
  glClearColor(0, 0, 0, 1);
  glClear(GL_COLOR_BUFFER_BIT);
  glViewport(x, y, w, h);
  glDisable(GL_BLEND);
  gfx_tex_aspect_atual = 0.0f;
  gfx_opacidade_grupo = 1.0f;
  if (videoTex) {
    // The picture first, then the UI over it: the frame is premultiplied, so its
    // transparent hole (gfx_furo) lets the video through.
    gfx_rect((GfxRect){ video[0], video[1], video[2], video[3] }, videoTex, GFX_COPIA,
             0, 0.0f, 1.0f, 0.0f, 1, 1, 1, 1);
    glEnable(GL_BLEND);
    glBlendFuncSeparate(GL_ONE, GL_ONE_MINUS_SRC_ALPHA, GL_ONE, GL_ONE_MINUS_SRC_ALPHA);
  }
  gfx_rect((GfxRect){ 0, 0, NV_TELA_W, NV_TELA_H }, tex, GFX_COPIA, 0, 0.0f, 1.0f, 0.0f, 1, 1, 1, 1);
  if (videoTex) glBlendFuncSeparate(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA, GL_ONE, GL_ONE_MINUS_SRC_ALPHA);
  glBindTexture(GL_TEXTURE_2D, 0);
  gfx_tex_esquecer(0);
  gfx_tex_aspect_atual = aspect;
  gfx_opacidade_grupo = opacity;
  glEnable(GL_BLEND);
  dumpFrame(W, H);
  // Vsync is not honoured everywhere (hidden or minimised window): without a
  // floor the loop spins at thousands of frames per second.
  static Uint32 last;
  Uint32 spent = SDL_GetTicks() - last;
  if (SDL_GetWindowFlags(window) & SDL_WINDOW_MINIMIZED) SDL_Delay(50);
  else if (spent < 4) SDL_Delay(4 - spent);   // at most 250 fps
  last = SDL_GetTicks();
}

void nv_win_map(int *x, int *y, int *w, int *h) {
  int ox, oy, fw, fh;
  fit(*w, *h, &ox, &oy, &fw, &fh);
  *x -= ox; *y -= oy; *w = fw; *h = fh;
}

static void toggleFullscreen(void) {
  int full = SDL_GetWindowFlags(window) & SDL_WINDOW_FULLSCREEN;
  SDL_SetWindowFullscreen(window, full ? 0 : SDL_WINDOW_FULLSCREEN_DESKTOP);
}

// "Empty video" = no pointer target under the cursor, or only the full-screen one.
static int overEmptyVideo(void) {
  const PonteiroAlvo *v;
  int n, i;
  if (!player_aberto() && !trailer_aberto()) return 0;
  n = ponteiro_teste_lista(&v);
  i = ponteiro_achar(v, n, ponteiro_x(), ponteiro_y());
  return i < 0 || (v[i].w >= NV_TELA_W && v[i].h >= NV_TELA_H);
}

// Screens where Backspace erases text instead of going back.
static int typing(void) {
  return teclado_aberto() || spot_aberto() || !strcmp(app_tela_nome(), "busca") ||
         !strcmp(app_tela_nome(), "escolha-perfil");
}

int nv_win_event(SDL_Event *e) {
  SDL_Keysym *k;
  if (e->type == SDL_MOUSEBUTTONDOWN && e->button.button == SDL_BUTTON_LEFT &&
      e->button.clicks == 2 && overEmptyVideo()) {
    toggleFullscreen();
    return 0;   // the second click still reaches the player, undoing the first
  }
  if (e->type != SDL_KEYDOWN && e->type != SDL_KEYUP) return 0;
  k = &e->key.keysym;
  if (k->sym == SDLK_F11) {
    if (e->type == SDL_KEYDOWN && !e->key.repeat) toggleFullscreen();
    return 1;
  }
  if (k->sym == SDLK_ESCAPE || (k->sym == SDLK_BACKSPACE && !typing())) {
    k->sym = SDLK_AC_BACK;
  } else if (k->sym == SDLK_f && (k->mod & KMOD_CTRL)) {
    // Ctrl+F: the quick search the TV opens from the microphone button.
    k->sym = SPOT_TECLA_ABRIR;
    k->scancode = SDL_SCANCODE_F5;
    k->mod = KMOD_NONE;
  }
  return 0;
}
