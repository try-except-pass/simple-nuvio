// The size guide (redesign-plan.md). One thing per step: left/right = width,
// up/down = height (or the size itself), OK = next, Back = previous, long OK =
// finish. Sizes apply live and are saved on the way out.
#include "sizeguide.h"
#include "sizes.h"
#include "ajustes.h"
#include "biblioteca.h"
#include "busca.h"
#include "catalogo.h"
#include "detail.h"
#include "escala.h"
#include "home.h"
#include "gfx.h"
#include "idioma.h"
#include "ilha.h"
#include "layout.h"
#include "menu.h"
#include "plrui.h"
#include "streams.h"
#include "text.h"
#include <stdio.h>
#include <stdlib.h>

enum { SHOW_PILL, SHOW_SOURCES, SHOW_BOX, SHOW_SEARCH, SHOW_HOME, SHOW_GALLERY, SHOW_TITLE, SHOW_LIBRARY };
typedef struct { SizeId id; int screen, box; const char *name; } Item;   // box: 0 size only, 1 width+row, 2 width+height+row
static const Item ITEMS[] = {
  { SIZE_SOURCES,        SHOW_SOURCES, 2, "Painel de fontes" },
  { SIZE_TRACKS,         SHOW_BOX,     2, "Painel de áudio e legendas" },
  { SIZE_EPISODES,       SHOW_BOX,     2, "Painel de episódios" },
  { SIZE_WINDOW,         SHOW_BOX,     1, "Janelas que abrem da pílula" },
  { SIZE_CLOCK,          SHOW_PILL,    0, "Pílula do relógio" },
  { SIZE_PAUSE_PILL,     SHOW_BOX,     0, "Pílula de pausa" },
  { SIZE_SEARCH,         SHOW_SEARCH,  0, "Busca: texto" },
  { SIZE_SEARCH_KEYS,    SHOW_SEARCH,  0, "Busca: teclado" },
  { SIZE_SEARCH_POSTERS, SHOW_SEARCH,  0, "Busca: cartazes" },
  { SIZE_SEARCH_GAP,     SHOW_SEARCH,  0, "Busca: espaçamento" },
  { SIZE_HOME,             SHOW_HOME,    0, "Início: texto" },
  { SIZE_HOME_POSTERS,     SHOW_HOME,    0, "Início: cartazes" },
  { SIZE_HOME_ROWS,        SHOW_HOME,    0, "Início: espaço entre fileiras" },
  { SIZE_HOME_TITLES,      SHOW_HOME,    0, "Início: espaço entre cartazes" },
  { SIZE_HOME_CONTINUE,    SHOW_HOME,    0, "Início: continuar assistindo" },
  { SIZE_HOME_LOGO,        SHOW_HOME,    0, "Início: logo do destaque" },
  { SIZE_HOME_DETAILS,     SHOW_HOME,    0, "Início: detalhes do destaque" },
  { SIZE_GALLERY,          SHOW_GALLERY, 0, "Galeria: texto" },
  { SIZE_GALLERY_POSTERS,  SHOW_GALLERY, 0, "Galeria: cartazes" },
  { SIZE_GALLERY_ROWS,     SHOW_GALLERY, 0, "Galeria: espaço entre fileiras" },
  { SIZE_GALLERY_TITLES,   SHOW_GALLERY, 0, "Galeria: espaço entre cartazes" },
  { SIZE_TITLE,            SHOW_TITLE,   0, "Página do título: texto" },
  { SIZE_TITLE_EPISODES,   SHOW_TITLE,   0, "Página do título: episódios" },
  { SIZE_LIBRARY,          SHOW_LIBRARY, 0, "Biblioteca: texto" },
  { SIZE_LIBRARY_POSTERS,  SHOW_LIBRARY, 0, "Biblioteca: cartazes" },
  { SIZE_PLAYER,           SHOW_BOX,     0, "Controles do player" },
  { SIZE_NEXT_EPISODE,     SHOW_BOX,     0, "Próximo episódio" },
  { SIZE_PAUSE_SCREEN,     SHOW_BOX,     0, "Tela de pausa" },
  { SIZE_POPUPS,           SHOW_BOX,     0, "Menus de opções" },
  { SIZE_SIDE_PANELS,      SHOW_BOX,     0, "Painéis laterais" },
  { SIZE_MENU,             SHOW_HOME,    0, "Menu lateral" },
  { SIZE_MENU_ICONS,       SHOW_HOME,    0, "Menu lateral: ícones" },
};
#define N (int)(sizeof ITEMS / sizeof *ITEMS)

// The first screen of the guide: what to size.
static const struct { const char *name; int from, to; } SCOPES[] = {
  { "Tudo", 0, N }, { "Painéis de reprodução", 0, 4 }, { "Elementos flutuantes", 4, 6 }, { "Busca", 6, 10 }, { "Início", 10, 17 }, { "Galeria", 17, 21 }, { "Página do título", 21, 23 }, { "Biblioteca", 23, 25 }, { "Player", 25, 30 }, { "Menu lateral", 30, N },
};
#define NS (int)(sizeof SCOPES / sizeof *SCOPES)

static int aberto, escolha, item, passo;   // item -1 = the first screen
static int escopo;
static Uint32 okDesde;
static int okSegurado;
static int amostra = -1;   // the sample screen now set up

static int vistaAntes;
static int daHome(int tela) { return tela == SHOW_HOME || tela == SHOW_GALLERY; }

static void desmontar(void) {
  if (daHome(amostra)) home_definir_vista(vistaAntes);
  if (amostra == SHOW_TITLE) detail_fechar_seco();
  menu_fechar();
  if (amostra == SHOW_SOURCES) {
    SDL_Event e = {0};
    e.type = SDL_KEYDOWN; e.key.keysym.sym = SDLK_ESCAPE;
    stream_folha_evento(&e);
    stream_invalidar("size guide sample");
  }
  amostra = -1;
}

// Made-up content with long names. Nothing here is saved or sent anywhere.
static void montar(int tela) {
  if (tela == amostra) return;
  desmontar();
  amostra = tela;
  if (daHome(tela)) { vistaAntes = home_vista(); home_definir_vista(tela == SHOW_GALLERY); }
  if (tela == SHOW_SEARCH) busca_iniciar();
  if (tela == SHOW_LIBRARY) biblioteca_iniciar();
  if (tela == SHOW_TITLE && cat_n() > 0) {   // the first title of the real catalogue, only looked at
    const CatItem *c = cat_item(0);
    HomeItem hi = { .indice = 0, .rect = { 0, 0, NV_TELA_BASE_W, NV_TELA_BASE_H },
                    .titulo = c->titulo, .genero = c->genero, .meta = c->meta };
    detail_abrir(&hi);
  }
  if (tela == SHOW_SOURCES) {
    static const char *JSON = "{\"streams\":["
      "{\"url\":\"https://x.invalid/1.mkv\",\"name\":\"[RD+] Sample 4K DV HDR10+ Atmos REMUX with a very long add-on name\",\"description\":\"Sample.Show.S02E05.The.Longest.Episode.Name.2160p.WEB-DL.DDP5.1.Atmos.DV.H.265.MULTI.SUBS.mkv\\n12.3 GB English French German Spanish\"},"
      "{\"url\":\"https://x.invalid/2.mkv\",\"name\":\"Sample\\n1080p\",\"title\":\"Sample.Show.S02E05.1080p.WEB-DL.mkv\"},"
      "{\"url\":\"https://x.invalid/3.mkv\",\"name\":\"Sample 720p\",\"description\":\"720p WEB\"}]}";
    Stream *v = NULL;
    int n = stream_extrair(JSON, "Sample add-on with a long name", &v);
    stream_definir_alvo("");
    stream_definir_lista(v, n);
    stream_folha_nome("Sample show");
    stream_folha_contexto("S2:E5");
    free(v);
    stream_folha_abrir();
  }
}

int sizeguide_open_now(void) { return aberto; }

void sizeguide_open(void) { aberto = 1; item = -1; escolha = 0; okSegurado = 0; }

static void fechar(void) {
  desmontar();
  aberto = 0;
  if (!sizes_save()) printf("[sizes] not saved: sizes.txt could not be read or written\n");
}

// Arrows: dx widens, dy raises. Each limit is the entry's own (size_set clamps on read).
static void ajustar(int dx, int dy) {
  const Item *it = &ITEMS[item];
  float w, h, row;
  size_get(it->id, &w, &h, &row);
  if (it->box && passo == 0) {   // the panel
    if (dx) w += dx * 16.0f;
    if (dy && it->box == 2) h += dy * 24.0f;
  } else row *= 1.0f + 0.04f * (dx ? dx : dy);
  size_set(it->id, w, h, row);
  size_get(it->id, &w, &h, &row);   // keep only what the limits allow
  size_set(it->id, w, h, row);
}

static void avancar(void) {
  if (item < 0) {
    if (escolha == NS) {   // the last line of the first screen
      for (int i = 0; i < N; i++) size_set(ITEMS[i].id, 0, 0, 0);
      return;
    }
    escopo = escolha; item = SCOPES[escopo].from; passo = 0;
  } else if (ITEMS[item].box && passo == 0) passo = 1;
  else if (item + 1 < SCOPES[escopo].to) { item++; passo = 0; }
  else item = -1;
}

static void voltar(void) {
  if (item < 0) { fechar(); return; }
  if (passo) passo = 0;
  else if (item > SCOPES[escopo].from) { item--; passo = ITEMS[item].box ? 1 : 0; }
  else item = -1;
}

void sizeguide_event(const SDL_Event *e) {
  SDL_Keycode k;
  if (!e || (e->type != SDL_KEYDOWN && e->type != SDL_KEYUP)) return;
  k = e->key.keysym.sym;
  if (k == SDLK_RETURN || k == SDLK_KP_ENTER) {
    if (e->type == SDL_KEYDOWN) { if (!okSegurado) { okSegurado = 1; okDesde = SDL_GetTicks(); } return; }
    if (!okSegurado) return;   // the release of the press that opened the guide
    { int longo = SDL_GetTicks() - okDesde >= NV_HOLD_MS;
      okSegurado = 0;
      if (longo) fechar(); else avancar(); }
    return;
  }
  if (e->type != SDL_KEYDOWN) return;
  if (k == SDLK_ESCAPE || k == SDLK_AC_BACK || k == SDLK_BACKSPACE || k == SDLK_DELETE) voltar();
  else if (item < 0) {
    if (k == SDLK_UP && escolha > 0) escolha--;
    if (k == SDLK_DOWN && escolha < NS) escolha++;
  }
  else if (k == SDLK_LEFT) ajustar(-1, 0);
  else if (k == SDLK_RIGHT) ajustar(1, 0);
  else if (k == SDLK_UP) ajustar(0, 1);
  else if (k == SDLK_DOWN) ajustar(0, -1);
}

void sizeguide_update(float dt, Uint32 now) {
  if (item >= 0) montar(ITEMS[item].screen);
  else desmontar();
  if (amostra == SHOW_SEARCH) busca_atualizar(dt, now);
  if (daHome(amostra)) {
    if (ITEMS[item].id == SIZE_MENU || ITEMS[item].id == SIZE_MENU_ICONS) menu_abrir(); else menu_fechar();
    home_atualizar(dt, now); menu_atualizar(dt, now);
  }
  if (amostra == SHOW_TITLE && detail_aberto()) detail_atualizar(dt, now);
  if (amostra == SHOW_LIBRARY) biblioteca_atualizar(dt, now);
  if (amostra == SHOW_SOURCES) stream_folha_atualizar(dt, now);
}

static void linha(TxtEstilo estilo, const char *s, int cinza, float x, float y, float larg) {
  txt_desenhar_alpha(txt_linha_corta(estilo, s, cinza, cinza, cinza, 255, larg), x, y, 1.0f);
}

// A panel that cannot be opened without real playback: its box and rows at size.
static void caixa(const Item *it) {
  float w, h, row, f = size_factor(it->id);
  size_get(it->id, &w, &h, &row);
  { GfxElemento ant = gfx_elemento_entrar(f);
    int pill = it->id == SIZE_PAUSE_PILL, card = !it->box && !pill;   // no real preview: a sample card
    float cw = pill ? 420.0f : card ? 620.0f : w / f, ch = pill ? 56.0f : card ? 420.0f : it->box == 2 ? h / f : 360.0f;
    float x = NV_TELA_BASE_W / f - NV_ILHA_MARGEM_D - cw, y = NV_ILHA_Y;
    float passoL = pill ? ch : card ? 64.0f : row / f;
    ajustes_ui_ilha((GfxRect){ x, y, cw, ch }, pill ? ch * .5f : 28.0f, 0);
    if (pill) linha(TXT_PAINEL_ITEM, i18n("Pausado"), 240, x + 32, y + 14, cw - 64);
    else {
      linha(TXT_PAINEL_TITULO, i18n(it->name), 245, x + 24, y + 20, cw - 48);
      for (int i = 0; 84.0f + (i + 1) * passoL <= ch - 12.0f; i++) {
        float ry = y + 84.0f + i * passoL;
        gfx_cor((GfxRect){ x + 16, ry + 4, cw - 32, passoL - 8 }, 14.0f / passoL, 1, 1, 1, .06f);
        linha(TXT_PAINEL_ITEM, "Sample name that is long on purpose, to show where it is cut", 210,
              x + 32, ry + passoL * .5f - 14, cw - 64);
      }
    }
    gfx_elemento_sair(ant); }
}

static void cartao(void) {
  float w = 680.0f, h = item < 0 ? 140.0f + (NS + 1) * 52.0f : 190.0f;
  float x = 430.0f, y = NV_TELA_BASE_H - h - 32.0f, ty = y + 24.0f;
  char b[200];
  ajustes_ui_ilha((GfxRect){ x, y, w, h }, 28.0f, 1);
  if (item < 0) {
    linha(TXT_PAINEL_TITULO, i18n("Ajustar tamanhos"), 245, x + 32, ty, w - 64);
    for (int i = 0; i <= NS; i++) {
      float ry = y + 92.0f + i * 52.0f;
      if (i == escolha) plrui_linha_foco((GfxRect){ x + 16, ry, w - 32, 48 }, 16.0f, 1.0f);
      linha(TXT_PAINEL_ITEM, i18n(i < NS ? SCOPES[i].name : "Voltar ao padrão"), 235, x + 32, ry + 10, w - 64);
    }
    linha(TXT_PG_FIM, i18n("↑ ↓ escolhe · OK começa · Voltar sai"), 140, x + 32, y + h - 34, w - 64);
    return;
  }
  { const Item *it = &ITEMS[item];
    float bw, bh, row;
    const char *que = it->box && passo == 0 ? "Tamanho do painel" : it->box ? "Tamanho das linhas e do texto" : "Tamanho";
    size_get(it->id, &bw, &bh, &row);
    snprintf(b, sizeof b, "%d / %d · %s", item - SCOPES[escopo].from + 1, SCOPES[escopo].to - SCOPES[escopo].from, i18n(it->name));
    linha(TXT_PAINEL_TITULO, b, 245, x + 32, ty, w - 64);
    if (it->box == 2 && passo == 0) snprintf(b, sizeof b, "%s: %.0f x %.0f", i18n(que), bw, bh);
    else snprintf(b, sizeof b, "%s: %.0f", i18n(que), it->box && passo == 0 ? bw : row);
    linha(TXT_PAINEL_ITEM, b, 235, x + 32, ty + 56, w - 64);
    linha(TXT_PG_FIM, i18n(it->box == 2 && passo == 0 ? "← → largura · ↑ ↓ altura" : "← → ↑ ↓ muda o tamanho"),
          150, x + 32, ty + 96, w - 64);
    linha(TXT_PG_FIM, i18n("OK continua · Voltar volta · OK longo termina"), 150, x + 32, ty + 128, w - 64);
  }
}

void sizeguide_draw(Uint32 now) {
  gfx_cor((GfxRect){ 0, 0, NV_TELA_BASE_W, NV_TELA_BASE_H }, 0, .05f, .05f, .06f, 1);
  if (item >= 0) {
    const Item *it = &ITEMS[item];
    if (amostra == SHOW_SEARCH) busca_desenhar(now);
    else if (daHome(amostra)) { home_desenhar(now); menu_desenhar(now); }
    else if (amostra == SHOW_TITLE && detail_aberto()) detail_desenhar(now);
    else if (amostra == SHOW_LIBRARY) biblioteca_desenhar(now);
    else if (amostra == SHOW_SOURCES) stream_folha_desenhar(now);
    else if (it->screen == SHOW_BOX || it->screen == SHOW_TITLE) caixa(it);   // no title in the catalogue yet
    if (amostra == SHOW_SOURCES || it->screen == SHOW_PILL) {
      ilha_relogio_visivel(1);
      ilha_posicionar(1);
      ilha_desenhar(now);
    }
  }
  cartao();
}
