// The picture cache as it is, with a GPU that only counts: what is on screen always arrives.
#include "t.h"
#include "gl_compat.h"
#include "gfx.h"
#define SDL_MAIN_HANDLED
#include <SDL2/SDL.h>
static GLuint gpuNext = 1;
static void gpuGen(int n, GLuint *t) { while (n--) *t++ = gpuNext++; }
#undef glTexImage2D
#undef glTexSubImage2D
#define glGetError() GL_NO_ERROR
#define glGenTextures(n, t) gpuGen(n, t)
#define glDeleteTextures(n, t) ((void)(t))
#define glBindTexture(a, b) ((void)(b))
#define glTexParameteri(a, b, c) ((void)0)
#define glGenerateMipmap(a) ((void)0)
#define glTexImage2D(a, b, c, d, e, f, g, h, i) ((void)(i))
#define glTexSubImage2D(a, b, c, d, e, f, g, h, i) ((void)(i))
#define glGetString(a) ((const GLubyte *)"test")
#define gfx_tex_esquecer(t) ((void)(t))
#define gfx_tex_aquecer(t) ((void)(t))
#define SDL_GL_GetCurrentContext() ((SDL_GLContext)&gpuNext)
#include "../../src/tex_cache.c"

#define DIR_ "build/test/pictures"
// A picture that is already on disk, as if downloaded before.
static void onDisk(const char *url, int w, int h) {
  char dst[600];
  SDL_Surface *s = SDL_CreateRGBSurfaceWithFormat(0, w, h, 32, SDL_PIXELFORMAT_ABGR8888);
  for (int y = 0; y < h; y++) for (int x = 0; x < w; x++)
    ((Uint32 *)((char *)s->pixels + y * s->pitch))[x] = 0xff000000u | (Uint32)((x ^ y) & 255) * 0x010203u;
  nomeDeCache(url, dst, sizeof dst);
  IMG_SavePNG(s, dst);
  SDL_FreeSurface(s);
}
static void start(void) {   // the owner's TV: 1091 MB, 64 MB of pictures, half of it while memory is short
  tex_iniciar(192);
  orcMemTotal = 1091; orcamento = 64L << 20; pressaoLivrePct = 50;
}
static void frame(void) { tex_bombear(3); tex_novo_quadro(); SDL_Delay(2); }
static GLuint waitFor(const char *url, float w, int ms) {
  Uint32 t0 = SDL_GetTicks(); GLuint t = 0;
  while (!t && SDL_GetTicks() - t0 < (Uint32)ms) { t = tex_obter_larg(url, w); frame(); }
  return t;
}
static void name(char *u, size_t n, const char *kind, int i, int pad) {
  int k = snprintf(u, n, "http://127.0.0.1:9/%s/%d?", kind, i);
  while (pad-- > 0) u[k++] = 'x';
  snprintf(u + k, n - (size_t)k, ".png");
}
static Item *item(const char *url) { int i = acharIndice(url, hashCaminho(url)); return i < 0 ? NULL : &itens[i]; }

static void a_picture_with_a_long_address_arrives(void) {
  char u[NV_TEX_URL_MAX];
  name(u, sizeof u, "long", 1, 900);
  onDisk(u, 1280, 720);
  start();
  CHECK(waitFor(u, 1920, 4000) != 0);
  tex_encerrar();
}
// Sixteen posters that each filled the screen once and are now cards: together over the whole 64 MB. All of them show,
// and they get small.
#define N_BIG 16
static void a_card_held_at_full_screen_size_makes_room(void) {
  char u[N_BIG][NV_TEX_URL_MAX];
  GLuint got = 0;
  start();
  for (int i = 0; i < N_BIG; i++) {
    name(u[i], sizeof u[i], "big", i, 0); onDisk(u[i], 1280, 1080);
    for (Uint32 t0 = SDL_GetTicks(); !tex_obter_larg(u[i], 1920) && SDL_GetTicks() - t0 < 600; frame())
      for (int k = 0; k < i; k++) tex_obter_larg(u[k], 300);   // the ones before stay on screen, as cards
  }
  Uint32 t0 = SDL_GetTicks();
  while (SDL_GetTicks() - t0 < 6000) {
    got = 1;
    for (int k = 0; k < N_BIG; k++) if (!tex_obter_larg(u[k], 300)) got = 0;
    frame();
    if (got && tex_shrunk > 0 && bytesUsados <= limiteBytes()) break;
  }
  CHECK(got);
  CHECK(tex_shrunk > 0);
  CHECK(bytesUsados <= 32L << 20);
  tex_encerrar();
}
// The title of a card is opened while its small copy is on the way: the big picture never leaves the screen.
static void a_title_opened_meanwhile_keeps_its_big_picture(void) {
  char u[N_BIG][NV_TEX_URL_MAX];
  int before, blank = 0;
  start();
  for (int i = 0; i < N_BIG; i++) {
    name(u[i], sizeof u[i], "big", i, 0);
    for (Uint32 t0 = SDL_GetTicks(); !tex_obter_larg(u[i], 1920) && SDL_GetTicks() - t0 < 600; frame())
      for (int k = 0; k < i; k++) tex_obter_larg(u[k], 1920);
  }
  before = tex_shrunk;
  for (Uint32 t0 = SDL_GetTicks(); tex_shrunk == before && SDL_GetTicks() - t0 < 4000; frame())
    for (int k = 0; k < N_BIG; k++) tex_obter_larg(u[k], 300);
  CHECK(tex_shrunk > before);
  for (int f = 0; f < 200; f++) {
    for (int k = 0; k < 8; k++) if (item(u[k]) && item(u[k])->tex && !tex_obter_larg(u[k], 1920)) blank++;
    frame();
  }
  CHECK_EQ(blank, 0);
  tex_encerrar();
}
// Decoded backgrounds for later cannot reach the GPU (it is full of what is on screen): a poster on screen still can.
static void pictures_for_later_do_not_stop_the_one_on_screen(void) {
  char hot[9][NV_TEX_URL_MAX], later[6][NV_TEX_URL_MAX], u[NV_TEX_URL_MAX];
  start();
  for (int i = 0; i < 9; i++) {
    name(hot[i], sizeof hot[i], "hot", i, 0); onDisk(hot[i], 1280, 720);
    for (int k = 0; k < i; k++) tex_obter_larg(hot[k], 1920);
    Uint32 t0 = SDL_GetTicks();
    while (!tex_obter_larg(hot[i], 1920) && SDL_GetTicks() - t0 < 1500) { for (int k = 0; k < i; k++) tex_obter_larg(hot[k], 1920); frame(); }
  }
  for (int i = 0; i < 6; i++) { name(later[i], sizeof later[i], "later", i, 0); onDisk(later[i], 1280, 720); }
  name(u, sizeof u, "poster", 1, 0); onDisk(u, 300, 450);
  Uint32 t0; int cold = 0;
  for (int i = 0; i < 6; i++) {   // each asked for once, like a neighbour in a carousel: never on screen
    tex_obter_hero_quente(later[i]);
    for (t0 = SDL_GetTicks(); SDL_GetTicks() - t0 < 300; frame()) {
      for (int k = 0; k < 9; k++) tex_obter_larg(hot[k], 1920);
      if (item(later[i]) && item(later[i])->estado == DECODIFICADO && !quente(item(later[i]))) { cold++; break; }
    }
  }
  CHECK(cold >= 5);
  CHECK(!decodeCabe());   // the situation is there: no room for another decode
  GLuint t = 0;
  for (t0 = SDL_GetTicks(); !t && SDL_GetTicks() - t0 < 3000; ) {
    for (int k = 0; k < 9; k++) tex_obter_larg(hot[k], 1920);
    t = tex_obter_larg(u, 300);
    frame();
  }
  CHECK(t != 0);
  tex_encerrar();
}

int main(void) {
  mkdir("build", 0777); mkdir("build/test", 0777);
  tex_cache_dir(DIR_);
  RUN(a_picture_with_a_long_address_arrives);
  RUN(a_card_held_at_full_screen_size_makes_room);
  RUN(a_title_opened_meanwhile_keeps_its_big_picture);
  RUN(pictures_for_later_do_not_stop_the_one_on_screen);
  return T_END("pictures");
}
