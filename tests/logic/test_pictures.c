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
#undef glCompressedTexImage2D
// What the chip says about compressed pictures: 0 = does not know them, 1 = takes them, 2 = lists them and refuses them.
static int gpuPacks, gpuPacked, gpuWhole;
static GLenum gpuErr;
static GLenum gpuError(void) { GLenum e = gpuErr; gpuErr = GL_NO_ERROR; return e; }
static void gpuGet(GLenum what, GLint *v) {
  if (what == 0x86A2) *v = gpuPacks ? 1 : 0;   // GL_NUM_COMPRESSED_TEXTURE_FORMATS
  else if (what == 0x86A3) *v = 0x9274;        // GL_COMPRESSED_TEXTURE_FORMATS: ETC2 RGB8
}
static void gpuPack(int level, long given, int w, int h) {
  if (gpuPacks != 1 || given != (long)((w + 3) / 4) * ((h + 3) / 4) * 8) gpuErr = GL_INVALID_ENUM;
  else if (!level) gpuPacked++;
}
#define glGetError() gpuError()
#define glGetIntegerv(a, b) gpuGet(a, b)
#define glCompressedTexImage2D(a, b, c, d, e, f, g, h) ((void)(h), gpuPack(b, g, d, e))
#define glGenTextures(n, t) gpuGen(n, t)
#define glDeleteTextures(n, t) ((void)(t))
#define glBindTexture(a, b) ((void)(b))
#define glTexParameteri(a, b, c) ((void)0)
#define glGenerateMipmap(a) ((void)0)
#define glTexImage2D(a, b, c, d, e, f, g, h, i) ((void)(i), gpuWhole += (b) == 0)
#define glTexSubImage2D(a, b, c, d, e, f, g, h, i) ((void)(i))
#define glGetString(a) ((const GLubyte *)"test")
#define gfx_tex_esquecer(t) ((void)(t))
#define gfx_tex_aquecer(t) ((void)(t))
#define SDL_GL_GetCurrentContext() ((SDL_GLContext)&gpuNext)
#include "../../src/tex_cache.c"

#define DIR_ "build/test/pictures"
// A picture that is already on disk, as if downloaded before.
static unsigned onDiskAlpha = 255;
static int onDiskSmooth;   // like a photograph; otherwise a hard pattern, which compresses badly
static void onDisk(const char *url, int w, int h) {
  char dst[600];
  SDL_Surface *s = SDL_CreateRGBSurfaceWithFormat(0, w, h, 32, SDL_PIXELFORMAT_ABGR8888);
  for (int y = 0; y < h; y++) for (int x = 0; x < w; x++)
    ((Uint32 *)((char *)s->pixels + y * s->pitch))[x] = onDiskAlpha << 24 | (onDiskSmooth ? (Uint32)((x + y) / 12 & 255) * 0x010101u : (Uint32)((x ^ y) & 255) * 0x010203u);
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
    if (got && tex_shrunk > 0 && bytesUsados <= 32L << 20) break;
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
// Compressed, an opaque picture takes an eighth, its smaller copies included; one with transparency or that would lose too
// much stays as it is.
static void an_opaque_picture_takes_an_eighth(void) {
  char u[NV_TEX_URL_MAX], v[NV_TEX_URL_MAX], w[NV_TEX_URL_MAX];
  name(w, sizeof w, "pattern", 1, 0); onDisk(w, 300, 450);
  onDiskSmooth = 1;
  name(u, sizeof u, "opaque", 1, 0); onDisk(u, 300, 450);
  name(v, sizeof v, "clear", 1, 0); onDiskAlpha = 128; onDisk(v, 300, 450); onDiskAlpha = 255;
  gpuPacks = 1; gpuPacked = 0;
  start();
  CHECK(waitFor(u, 300, 4000) != 0);
  CHECK_EQ(gpuPacked, 1);
  CHECK(item(u)->mip);
  CHECK_EQ(bytesUsados, item(u)->bytes);
  CHECK(bytesUsados < 300 * 450 * 4 * 4 / 3 / 7);
  CHECK(waitFor(v, 300, 4000) != 0);
  CHECK_EQ(gpuPacked, 1);
  CHECK_EQ(item(v)->bytes, bytesTexturaMip(300, 450, 1));
  CHECK(waitFor(w, 300, 4000) != 0);   // too much would be lost
  CHECK_EQ(gpuPacked, 1);
  tex_encerrar();
  gpuPacks = onDiskSmooth = 0;
}
// A chip that lists the format and refuses the pictures: they still arrive, whole, and at once.
static void a_chip_that_refuses_them_gets_whole_ones(void) {
  char u[2][NV_TEX_URL_MAX];
  gpuPacks = 2; onDiskSmooth = 1;
  start();
  CHECK(packOn);
  for (int i = 0; i < 2; i++) {
    name(u[i], sizeof u[i], "refused", i, 0); onDisk(u[i], 300, 450);
    CHECK(waitFor(u[i], 300, 1500) != 0);
    CHECK_EQ(item(u[i])->bytes, bytesTexturaMip(300, 450, 1));
  }
  CHECK(!packOn);
  tex_encerrar();
  gpuPacks = onDiskSmooth = 0;
}
// A big one is not sent in strips, and a promotion replaces the small one's bytes with its own.
static void a_big_compressed_picture_goes_whole(void) {
  char u[NV_TEX_URL_MAX];
  onDiskSmooth = 1;
  name(u, sizeof u, "grows", 1, 0); onDisk(u, 1920, 1080);
  gpuPacks = 1; gpuPacked = gpuWhole = 0;
  start();
  CHECK(waitFor(u, 300, 4000) != 0);
  for (Uint32 t0 = SDL_GetTicks(); item(u)->w < 1280 && SDL_GetTicks() - t0 < 4000; frame()) tex_obter_larg(u, 1920);
  CHECK(item(u)->w >= 1280);
  CHECK_EQ(gpuPacked, 2);
  CHECK_EQ(gpuWhole, 0);
  CHECK_EQ(bytesUsados, item(u)->bytes);
  CHECK(bytesUsados < 1L << 21);
  tex_encerrar();
  gpuPacks = onDiskSmooth = 0;
}
// Read for the whole screen, where the smaller copies are of no use; if it became a wide card before it was sent, it has them.
static void a_spotlight_picture_that_became_a_card_has_its_copies(void) {
  char u[2][NV_TEX_URL_MAX];
  gpuPacks = onDiskSmooth = 1;
  start();
  for (int i = 0; i < 2; i++) {
    name(u[i], sizeof u[i], "spot", i, 0); onDisk(u[i], 1920, 1080);
    for (Uint32 t0 = SDL_GetTicks(); SDL_GetTicks() - t0 < 4000; SDL_Delay(2)) {   // decoded, not sent yet
      tex_obter_hero(u[i]);
      if (item(u[i]) && item(u[i])->estado == DECODIFICADO) break;
    }
    CHECK(item(u[i])->sup && isPacked(item(u[i])->sup));
    if (i) tex_obter_larg(u[i], 300);
    frame();
    CHECK(item(u[i])->tex != 0);
    CHECK_EQ(item(u[i])->mip, i);
  }
  CHECK(item(u[1])->bytes > item(u[0])->bytes);
  tex_encerrar();
  gpuPacks = onDiskSmooth = 0;
}
// Room is short on the GPU, the picture is a card of 1280 on screen: the state from which one is made smaller.
static void cardFrames(const char *url, float w, int ms) {
  for (Uint32 t0 = SDL_GetTicks(); SDL_GetTicks() - t0 < (Uint32)ms; frame()) tex_obter_larg(url, w);
}
static void bigNow(const char *url) {
  for (Uint32 t0 = SDL_GetTicks(); (!item(url) || item(url)->w < 1000 || item(url)->estado != PRONTO) && SDL_GetTicks() - t0 < 4000; frame())
    tex_obter_hero(url);
}
// A neighbour in the carousel is read big, then dropped for lack of room: when its title comes, it is read big again.
static void a_dropped_big_copy_is_read_again_when_needed(void) {
  char u[NV_TEX_URL_MAX];
  name(u, sizeof u, "dropped", 1, 0); onDisk(u, 1280, 720);
  start();
  CHECK(waitFor(u, 400, 4000) != 0);
  const int small = item(u)->w;
  tex_obter_hero(u);
  for (Uint32 t0 = SDL_GetTicks(); item(u)->estado != DECODIFICADO && SDL_GetTicks() - t0 < 4000; ) SDL_Delay(2);
  CHECK_EQ(item(u)->estado, DECODIFICADO);
  SDL_LockMutex(mtx); quadroAtual += 5; item(u)->filaUploadEm = 1; pressaoPlay = 50; soltarCpu(0); pressaoPlay = 100; SDL_UnlockMutex(mtx);
  CHECK_EQ(item(u)->estado, PRONTO);
  CHECK_EQ(item(u)->w, small);
  bigNow(u);
  CHECK(item(u)->w >= 1280);
  tex_encerrar();
}
// Left before it was even read: the page was open for a moment only. The next time, it is read big.
static void a_big_copy_given_up_in_the_queue_is_read_again_when_needed(void) {
  char u[NV_TEX_URL_MAX];
  name(u, sizeof u, "brief", 1, 0); onDisk(u, 1280, 720);
  start();
  CHECK(waitFor(u, 400, 4000) != 0);
  const int small = item(u)->w;
  SDL_LockMutex(mtx);
  tex_obter_hero(u);
  CHECK_EQ(item(u)->estado, PENDENTE);
  quadroAtual += 20; SDL_Delay(NV_TEX_STALE_MS + 20);
  SDL_UnlockMutex(mtx);
  for (Uint32 t0 = SDL_GetTicks(); item(u)->estado != PRONTO && SDL_GetTicks() - t0 < 4000; ) SDL_Delay(2);
  CHECK_EQ(item(u)->estado, PRONTO);
  CHECK_EQ(item(u)->w, small);
  bigNow(u);
  CHECK(item(u)->w >= 1280);
  tex_encerrar();
}
// The smaller file cannot be had (no network, nothing on disk): asked for once, not on every frame, and the next big one
// gets its turn.
static void a_failed_smaller_copy_is_not_asked_for_every_frame(void) {
  char u[2][NV_TEX_URL_MAX], dst[600];
  start();
  for (int i = 0; i < 2; i++) { name(u[i], sizeof u[i], "gone", i, 0); onDisk(u[i], 1280, 900 - i * 100); bigNow(u[i]); }
  for (int i = 0; i < 2; i++) { nomeDeCache(u[i], dst, sizeof dst); remove(dst); }
  bytesUsados += 26L << 20;   // nearly full
  const int before = tex_shrunk;
  for (Uint32 t0 = SDL_GetTicks(); SDL_GetTicks() - t0 < 1500; frame()) for (int i = 0; i < 2; i++) tex_obter_larg(u[i], 300);
  CHECK_EQ(tex_shrunk - before, 2);
  CHECK(item(u[0])->tex && item(u[1])->tex);
  tex_encerrar();
}
// Compressed big, but its small copy cannot be compressed and would take more: the big one stays, for good.
static void a_smaller_copy_that_takes_more_is_not_used(void) {
  char u[NV_TEX_URL_MAX];
  gpuPacks = onDiskSmooth = 1;
  name(u, sizeof u, "heavier", 1, 0); onDisk(u, 1280, 720);
  start();
  bigNow(u);
  const long bytes = item(u)->bytes; const int w = item(u)->w;
  CHECK(bytes < 600 * 1024);
  packOn = 0;
  bytesUsados += 26L << 20;
  const int before = tex_shrunk;
  cardFrames(u, 450, 1500);   // read 576 wide, 1 MB whole
  CHECK_EQ(tex_shrunk - before, 1);
  CHECK_EQ(item(u)->w, w);
  CHECK_EQ(item(u)->bytes, bytes);
  tex_encerrar();
  gpuPacks = onDiskSmooth = 0;
}
// A poster coming in at the side of a moving row is an ordinary poster; only the frames of an animation stay whole.
static void a_poster_entering_the_row_is_compressed_too(void) {
  char u[2][NV_TEX_URL_MAX];
  gpuPacks = onDiskSmooth = 1;
  start();
  for (int i = 0; i < 2; i++) { name(u[i], sizeof u[i], "enters", i, 0); onDisk(u[i], 300, 450); }
  tex_pedido_fora(3);
  CHECK(waitFor(u[0], 300, 4000) != 0);
  tex_pedido_fora(0);
  CHECK(item(u[0])->bytes < 300 * 450 * 4 * 4 / 3 / 7);
  for (Uint32 t0 = SDL_GetTicks(); !tex_obter_passageira(u[1], 300) && SDL_GetTicks() - t0 < 4000; ) frame();
  CHECK_EQ(item(u[1])->bytes, bytesTexturaMip(300, 450, 1));
  tex_encerrar();
  gpuPacks = onDiskSmooth = 0;
}
// Every place taken by small pictures left behind, with memory to spare: the next ones are still loaded ahead.
static void a_cache_full_of_small_pictures_still_loads_ahead(void) {
  char u[NV_TEX_URL_MAX];
  start();
  for (int i = 0; i < nMax; i++) { name(u, sizeof u, "small", i, 0); onDisk(u, 64, 96); CHECK(waitFor(u, 128, 4000) != 0); }
  int empty = 0;
  for (int i = 0; i < nMax; i++) empty += itens[i].estado == VAZIO;
  CHECK_EQ(empty, 0);
  for (int i = 0; i < 12; i++) frame();
  name(u, sizeof u, "ahead", 1, 0); onDisk(u, 64, 96);
  CHECK(tex_lookahead_pedir(u, 128));
  CHECK(item(u) != NULL);
  tex_encerrar();
}
// The file is 1000 wide, the screen asks for 1280: a small copy on the way does not take its place when the title opens.
static void a_title_wider_than_its_file_keeps_its_picture(void) {
  char u[NV_TEX_URL_MAX];
  int least = 100000;
  name(u, sizeof u, "narrow", 1, 0); onDisk(u, 1000, 1500);
  start();
  bigNow(u);
  CHECK_EQ(item(u)->w, 1000);
  bytesUsados += 26L << 20;
  for (Uint32 t0 = SDL_GetTicks(); item(u)->estado != DECODIFICADO && SDL_GetTicks() - t0 < 3000; SDL_Delay(1)) {
    tex_obter_larg(u, 300);
    if (item(u)->estado == PRONTO) frame();
  }
  CHECK(item(u)->sup && item(u)->sup->w < 500);
  for (int i = 0; i < 60; i++) { tex_obter_hero(u); frame(); if (item(u)->w < least) least = item(u)->w; }
  CHECK_EQ(least, 1000);
  tex_encerrar();
}
// How good a picture is does not change because it was made smaller for a card.
static void the_width_of_the_source_outlives_a_smaller_copy(void) {
  char u[NV_TEX_URL_MAX];
  name(u, sizeof u, "still", 1, 0); onDisk(u, 1280, 720);
  start();
  bigNow(u);
  item(u)->fonteW = 0;   // from a size of the picture service: the original's width is not known
  CHECK_EQ(tex_largura_fonte(u), 1280);
  bytesUsados += 26L << 20;
  for (Uint32 t0 = SDL_GetTicks(); item(u)->w == 1280 && SDL_GetTicks() - t0 < 4000; frame()) tex_obter_larg(u, 300);
  CHECK(item(u)->w < 500);
  item(u)->fonteW = 0;
  CHECK_EQ(tex_largura_fonte(u), 1280);
  tex_encerrar();
}

int main(void) {
  mkdir("build", 0777); mkdir("build/test", 0777);
  tex_cache_dir(DIR_);
  RUN(a_picture_with_a_long_address_arrives);
  RUN(a_card_held_at_full_screen_size_makes_room);
  RUN(a_title_opened_meanwhile_keeps_its_big_picture);
  RUN(pictures_for_later_do_not_stop_the_one_on_screen);
  RUN(an_opaque_picture_takes_an_eighth);
  RUN(a_chip_that_refuses_them_gets_whole_ones);
  RUN(a_big_compressed_picture_goes_whole);
  RUN(a_spotlight_picture_that_became_a_card_has_its_copies);
  RUN(a_dropped_big_copy_is_read_again_when_needed);
  RUN(a_big_copy_given_up_in_the_queue_is_read_again_when_needed);
  RUN(a_failed_smaller_copy_is_not_asked_for_every_frame);
  RUN(a_smaller_copy_that_takes_more_is_not_used);
  RUN(a_poster_entering_the_row_is_compressed_too);
  RUN(a_cache_full_of_small_pictures_still_loads_ahead);
  RUN(a_title_wider_than_its_file_keeps_its_picture);
  RUN(the_width_of_the_source_outlives_a_smaller_copy);
  return T_END("pictures");
}
