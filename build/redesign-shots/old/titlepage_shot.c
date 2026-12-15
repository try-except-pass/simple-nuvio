// The title page and the actor page: layout numbers (does a section start where the one above ends?)
// and pictures while the keys walk down the page. Includes detail.c to read its statics.
// Build: EXCLUDE='src_detail\.c\.o' ONLY=titlepage bash build/redesign-shots/run-win.sh
// TP=movie|series|actor  TP_N=<credits for actor>  TP_KEYS=<how many DOWN presses>
#include "nvtmp.h"
#include "ajustes.h"
#include "catalogo.h"
#include "gfx.h"
#include "text.h"
#include "tex_cache.h"
#include "sizes.h"
#include "sizeguide.h"
#include "home.h"
#include "extras.h"
#include "pessoa.h"
#include "layout.h"
#include "detail.c"
#include <SDL2/SDL_image.h>
#include <assert.h>

static const char *pre;
static void quadros(int n) {
  for (int i = 0; i < n; i++) {
    Uint32 rel = SDL_GetTicks();
    SDL_PumpEvents(); txt_novo_quadro(); tex_novo_quadro(); tex_bombear(8);
    extras_amostra();   // the size guide re-feeds it every frame
    detail_atualizar(1.f / 60, rel);
    glClearColor(.025f, .025f, .03f, 1); glClear(GL_COLOR_BUFFER_BIT);
    gfx_novo_quadro();
    detail_desenhar(rel);
    SDL_Delay(8);
  }
}
static void foto(const char *nome) {
  static unsigned char q[1920 * 1080 * 3];
  SDL_Surface *s = SDL_CreateRGBSurface(0, 1920, 1080, 24, 0xff, 0xff00, 0xff0000, 0);
  char cam[700];
  quadros(40);
  glPixelStorei(GL_PACK_ALIGNMENT, 1);
  glReadPixels(0, 0, 1920, 1080, GL_RGB, GL_UNSIGNED_BYTE, q);
  for (int y = 0; y < 1080; y++) memcpy((char *)s->pixels + y * s->pitch, q + (size_t)(1079 - y) * 1920 * 3, 1920 * 3);
  snprintf(cam, sizeof cam, "%s-%s.bmp", pre, nome);
  SDL_SaveBMP(s, cam);
  SDL_FreeSurface(s);
}
static void tecla(SDL_Keycode k) {
  SDL_Event e = {0};
  e.type = SDL_KEYDOWN; e.key.keysym.sym = k; detail_evento(&e);
  e.type = SDL_KEYUP; detail_evento(&e);
  quadros(2);
}

static const char *NOME[] = { "TEMPORADAS", "EPISODIOS", "ABAS_INFO", "ELENCO", "RELACIONADOS", "AUD_ARCO", "AUD_RADAR",
  "AUD_DIGITAL", "NOTAS", "NOTAS_EP", "TRAILERS", "COLECAO", "COMENTARIOS", "ESTUDIOS", "FRASES", "DETALHES", "PROGTEMP" };
// One line per visible section and a verdict on each seam.
static int camadas(const char *rotulo) {
  const int *ord = ordemSecoes();
  int ruim = 0, prev = -1;
  float fim = 0;
  printf("-- %s  scrollY %.0f docFim %.0f (screen %.0f)\n", rotulo, scrollY, docFim, (float)NV_TELA_H);
  for (int o = 0; o < N_ORDEM; o++) {
    int r = ord[o];
    if (secaoN(r) <= 0) continue;
    float c = conteudoSec[r], h = alturaSecao(r);
    printf("  %-13s n=%2d top %6.0f content %6.0f h %5.0f end %6.0f%s\n", NOME[r], secaoN(r), topoSec[r], c, h, c + h,
           prev >= 0 && topoSec[r] < fim - 0.5f ? "   <-- OVERLAP" : "");
    if (prev >= 0 && topoSec[r] < fim - 0.5f) ruim++;
    prev = r; fim = c + h;
  }
  printf("  last section ends %.0f, docFim %.0f, max scroll %.0f, spare %.0f\n", fim, docFim, docFim - NV_TELA_H, docFim - fim);
  return ruim;
}

int main(int argc, char **argv) {
  const char *dir = getenv("NUVIO_DADOS"), *tp = getenv("TP") && *getenv("TP") ? getenv("TP") : "movie";
  int ruim = 0;
  pre = argc > 1 ? argv[1] : "tp";
  assert(SDL_Init(SDL_INIT_VIDEO | SDL_INIT_TIMER) == 0);
  SDL_SetHint(SDL_HINT_OPENGL_ES_DRIVER, "1");
  IMG_Init(IMG_INIT_PNG | IMG_INIT_JPG);
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_ES); SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 2); SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 0);
  SDL_Window *win = SDL_CreateWindow("tp", 0, 0, 1920, 1080, SDL_WINDOW_OPENGL); assert(win);
  SDL_GLContext gl = SDL_GL_CreateContext(win); assert(gl);
  glViewport(0, 0, 1920, 1080); gfx_tamanho_alvo(1920, 1080); assert(gfx_iniciar());
  assert(txt_iniciar("deploy/app", 1)); tex_iniciar(64);
  gfx_icones_dir("deploy/app/art");
  ajustes_dir(dir); ajustes_iniciar();
  sizeguide_amostra_catalogo();
  assert(cat_em_amostra());
  extras_amostra();
  { int i = !strcmp(tp, "series") ? 0 : 8;
    const CatItem *c = cat_item(i);
    HomeItem hi = { .indice = i, .rect = { 0, 0, NV_TELA_BASE_W, NV_TELA_BASE_H }, .titulo = c->titulo, .genero = c->genero, .meta = c->meta };
    detail_abrir(&hi); }
  quadros(150);
  if (!strcmp(tp, "actor")) {
    int n = getenv("TP_N") ? atoi(getenv("TP_N")) : 18, keys = getenv("TP_KEYS") ? atoi(getenv("TP_KEYS")) : 8;
    char nome[40];
    detail_amostra_pessoa(1);
    pessoa_amostra(n);
    quadros(30);
    printf("actor: %d credits, %d columns\n", n, pessoaColunas());
    snprintf(nome, sizeof nome, "a00"); foto(nome);
    for (int k = 1; k <= keys; k++) {
      tecla(SDLK_DOWN);
      printf("  DOWN %2d: focus %3d (row %d col %d) first visible row %d\n", k, pessoaFoco, pessoaFoco / pessoaColunas(), pessoaFoco % pessoaColunas(), pessoaLinha);
      snprintf(nome, sizeof nome, "a%02d", k); if (k <= 3 || k == keys) foto(nome);
    }
    for (int k = 1; k <= 3; k++) { tecla(SDLK_RIGHT); printf("  RIGHT %d: focus %d first visible row %d\n", k, pessoaFoco, pessoaLinha); }
    for (int k = 1; k <= keys + 2; k++) tecla(SDLK_UP);
    printf("  UP x%d: focus %d first visible row %d\n", keys + 2, pessoaFoco, pessoaLinha);
    snprintf(nome, sizeof nome, "a-up"); foto(nome);
    puts("DONE: actor");
    return 0;
  }
  // The title page: walk the sections downwards, picture each stop.
  { int keys = getenv("TP_KEYS") ? atoi(getenv("TP_KEYS")) : 14;
    char nome[40];
    ruim += camadas("opened");
    foto("t00");
    for (int k = 1; k <= keys; k++) {
      tecla(SDLK_DOWN);
      quadros(60);
      snprintf(nome, sizeof nome, "DOWN %d (focus row %s, level %d)", k, foco.fileira >= 0 && foco.fileira < N_SECOES ? NOME[foco.fileira] : "-", nivel);
      ruim += camadas(nome);
      snprintf(nome, sizeof nome, "t%02d", k); foto(nome);
      if (foco.fileira == SEC_FRASES && !frasesAberta) { tecla(SDLK_RETURN); quadros(200); ruim += camadas("quotes opened"); snprintf(nome, sizeof nome, "t%02dq", k); foto(nome); }
    }
    printf("DONE: title %s, seams overlapping: %d\n", tp, ruim);
  }
  return ruim != 0;
}
