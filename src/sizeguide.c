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
enum { G_ALL, G_PANELS, G_FLOAT, G_SEARCH, G_HOME, G_GALLERY, G_TITLE, G_LIBRARY, G_PLAYER, G_MENU, G_COUNT };
// on: the step is offered only while the element is switched on (NULL = always).
typedef struct { SizeId id; int screen, box, group; const char *name; int (*on)(void); } Item;   // box: 0 size only, 1 width+row, 2 width+height+row
static int heroOn(void)    { return ajustes_hero_ligado(); }
static int detailsOn(void) { return heroOn() && (ajustes_hero_genero() || ajustes_hero_ano() || ajustes_hero_duracao() || ajustes_hero_notas()); }
static int synopsisOn(void) { return heroOn() && ajustes_hero_sinopse(); }
static const Item ITEMS[] = {
  { SIZE_SOURCES,         SHOW_SOURCES, 2, G_PANELS,  "Painel de fontes", 0 },
  { SIZE_TRACKS,          SHOW_BOX,     2, G_PANELS,  "Painel de áudio e legendas", 0 },
  { SIZE_EPISODES,        SHOW_BOX,     2, G_PANELS,  "Painel de episódios", 0 },
  { SIZE_WINDOW,          SHOW_BOX,     1, G_PANELS,  "Janelas que abrem da pílula", 0 },
  { SIZE_CLOCK,           SHOW_PILL,    0, G_FLOAT,   "Pílula do relógio", ajustes_relogio_ligado },
  { SIZE_PAUSE_PILL,      SHOW_BOX,     0, G_FLOAT,   "Pílula de pausa", 0 },
  { SIZE_SEARCH,          SHOW_SEARCH,  0, G_SEARCH,  "Busca: texto", 0 },
  { SIZE_SEARCH_KEYS,     SHOW_SEARCH,  0, G_SEARCH,  "Busca: teclado", 0 },
  { SIZE_SEARCH_POSTERS,  SHOW_SEARCH,  0, G_SEARCH,  "Busca: cartazes", 0 },
  { SIZE_SEARCH_GAP,      SHOW_SEARCH,  0, G_SEARCH,  "Busca: espaçamento", 0 },
  { SIZE_HOME_BUTTON,     SHOW_HOME,    0, G_HOME,    "Início: botão Ver título", heroOn },
  { SIZE_HOME_SYNOPSIS,   SHOW_HOME,    0, G_HOME,    "Início: sinopse do destaque", synopsisOn },
  { SIZE_HOME_HEADINGS,   SHOW_HOME,    0, G_HOME,    "Início: títulos das fileiras", ajustes_fil_titulos },
  { SIZE_HOME_CARD_TEXT,  SHOW_HOME,    0, G_HOME,    "Início: texto dos cartões", 0 },
  { SIZE_HOME_POSTERS,    SHOW_HOME,    0, G_HOME,    "Início: cartazes", 0 },
  { SIZE_HOME_ROWS,       SHOW_HOME,    0, G_HOME,    "Início: espaço entre fileiras", 0 },
  { SIZE_HOME_TITLES,     SHOW_HOME,    0, G_HOME,    "Início: espaço entre cartazes", 0 },
  { SIZE_HOME_CONTINUE,   SHOW_HOME,    0, G_HOME,    "Início: continuar assistindo", ajustes_cw_ligado },
  { SIZE_HOME_LOGO,       SHOW_HOME,    0, G_HOME,    "Início: logo do destaque", heroOn },
  { SIZE_HOME_DETAILS,    SHOW_HOME,    0, G_HOME,    "Início: detalhes do destaque", detailsOn },
  { SIZE_GALLERY,         SHOW_GALLERY, 0, G_GALLERY, "Galeria: texto", ajustes_menu_galeria },
  { SIZE_GALLERY_POSTERS, SHOW_GALLERY, 0, G_GALLERY, "Galeria: cartazes", ajustes_menu_galeria },
  { SIZE_GALLERY_ROWS,    SHOW_GALLERY, 0, G_GALLERY, "Galeria: espaço entre fileiras", ajustes_menu_galeria },
  { SIZE_GALLERY_TITLES,  SHOW_GALLERY, 0, G_GALLERY, "Galeria: espaço entre cartazes", ajustes_menu_galeria },
  { SIZE_TITLE_LOGO,      SHOW_TITLE,   0, G_TITLE,   "Página do título: logo", 0 },
  { SIZE_TITLE_BUTTONS,   SHOW_TITLE,   0, G_TITLE,   "Página do título: botões", 0 },
  { SIZE_TITLE_SYNOPSIS,  SHOW_TITLE,   0, G_TITLE,   "Página do título: sinopse", 0 },
  { SIZE_TITLE_INFO,      SHOW_TITLE,   0, G_TITLE,   "Página do título: gênero e ano", 0 },
  { SIZE_TITLE_CAST,      SHOW_TITLE,   0, G_TITLE,   "Página do título: elenco", 0 },
  { SIZE_TITLE_SECTIONS,  SHOW_TITLE,   0, G_TITLE,   "Página do título: outras informações", 0 },
  { SIZE_TITLE_EPISODES,  SHOW_BOX,     0, G_TITLE,   "Página do título: episódios", 0 },
  { SIZE_LIBRARY,         SHOW_LIBRARY, 0, G_LIBRARY, "Biblioteca: texto", 0 },
  { SIZE_LIBRARY_POSTERS, SHOW_LIBRARY, 0, G_LIBRARY, "Biblioteca: cartazes", 0 },
  { SIZE_PLAYER,          SHOW_BOX,     0, G_PLAYER,  "Controles do player", 0 },
  { SIZE_NEXT_EPISODE,    SHOW_BOX,     0, G_PLAYER,  "Próximo episódio", 0 },
  { SIZE_PAUSE_SCREEN,    SHOW_BOX,     0, G_PLAYER,  "Tela de pausa", ajustes_pausa_overlay },
  { SIZE_POPUPS,          SHOW_BOX,     0, G_PLAYER,  "Menus de opções", 0 },
  { SIZE_SIDE_PANELS,     SHOW_BOX,     0, G_PLAYER,  "Painéis laterais", 0 },
  { SIZE_MENU,            SHOW_HOME,    0, G_MENU,    "Menu lateral", 0 },
  { SIZE_MENU_ICONS,      SHOW_HOME,    0, G_MENU,    "Menu lateral: ícones", 0 },
};
#define N (int)(sizeof ITEMS / sizeof *ITEMS)

// The first screen of the guide: what to size.
static const char *const GROUPS[G_COUNT] = {
  "Tudo", "Painéis de reprodução", "Elementos flutuantes", "Busca", "Início", "Galeria", "Página do título", "Biblioteca", "Player", "Menu lateral",
};

static int offered(int i, int g) { return (g == G_ALL || ITEMS[i].group == g) && (!ITEMS[i].on || ITEMS[i].on()); }
// The next offered step of group g after `from` in direction d, or -1.
static int step(int from, int d, int g) {
  for (int i = from + d; i >= 0 && i < N; i += d) if (offered(i, g)) return i;
  return -1;
}
// The groups with something to size; returns how many.
static int menu(int g[G_COUNT]) {
  int n = 0;
  for (int i = 0; i < G_COUNT; i++) if (step(-1, 1, i) >= 0) g[n++] = i;
  return n;
}

static int aberto, escolha, item, passo;   // item -1 = the first screen
static int escopo;
static Uint32 okDesde;
static int okSegurado;
static int amostra = -1;   // the sample screen now set up

static int vistaAntes;
static int daHome(int tela) { return tela == SHOW_HOME || tela == SHOW_GALLERY; }

// Made-up films and rows, so every screen has something to judge. Art is borrowed
// from the real catalogue (already downloaded); ids are fake.
enum { AM_N = 60, AM_FILS = 5 };
static CatItem *amostraItens;
static void amostra_catalogo(void) {
  static const char *const NOMES[] = { "Sample film", "A sample title that is rather long", "Another sample series",
                                       "The one with the very long name that gets cut", "Short" };
  static const char *const LINHAS[AM_FILS] = { "Continue watching", "Sample row", "Popular samples", "A row with a long sample name", "More samples" };
  static CatFileira fl[AM_FILS];
  const CatItem *reais[30];
  int nr = 0;
  if (cat_em_amostra()) return;
  for (int i = 0; i < cat_n() && nr < 30; i++) if (cat_item(i)->poster[0]) reais[nr++] = cat_item(i);
  if (!amostraItens) amostraItens = calloc(AM_N, sizeof *amostraItens);
  if (!amostraItens) return;
  for (int i = 0; i < AM_N; i++) {
    CatItem *c = &amostraItens[i];
    if (nr) *c = *reais[i % nr];
    snprintf(c->imdb, sizeof c->imdb, "nvsample%d", i);
    snprintf(c->titulo, sizeof c->titulo, "%s %d", NOMES[i % 5], i + 1);
    snprintf(c->tipo, sizeof c->tipo, "%s", i < 8 ? "series" : "movie");
    snprintf(c->genero, sizeof c->genero, "Drama \xc2\xb7 Adventure");
    snprintf(c->meta, sizeof c->meta, "2026 \xc2\xb7 2 h 14 min");
    snprintf(c->sinopse, sizeof c->sinopse, "A sample synopsis, long enough to fill every line it is given. Two people cross a country "
             "looking for something neither of them can name, and find the other one instead. It goes on a little further.");
    snprintf(c->classificacao, sizeof c->classificacao, "14");
    c->nota = 78; c->naLista = 1;
    c->nElenco = 8;
    for (int e = 0; e < 8 && e < CAT_ELENCO_MAX; e++) {
      snprintf(c->elenco[e].nome, sizeof c->elenco[e].nome, "%s", e % 2 ? "A Name That Is Quite Long" : "Sample Actor");
      snprintf(c->elenco[e].papel, sizeof c->elenco[e].papel, "Character %d", e + 1);
    }
    snprintf(c->direcao, sizeof c->direcao, "Sample Director");
    snprintf(c->pais, sizeof c->pais, "Sample Country");
    c->progresso = i < 8 ? 40 : 0; c->restanteMin = i < 8 ? 32 : 0;
    c->temporada = i < 8 ? 2 : 0; c->episodio = i < 8 ? 5 : 0;
    snprintf(c->nomeEpisodio, sizeof c->nomeEpisodio, "%s", i < 8 ? "The longest episode name" : "");
  }
  for (int r = 0; r < AM_FILS; r++) {
    snprintf(fl[r].chave, sizeof fl[r].chave, "%s", r ? "" : "continue_watching");
    if (r) snprintf(fl[r].chave, sizeof fl[r].chave, "sample.%d", r);
    snprintf(fl[r].titulo, sizeof fl[r].titulo, "%s", LINHAS[r]);
    snprintf(fl[r].tipo, sizeof fl[r].tipo, "movie");
    fl[r].ini = r ? 8 + (r - 1) * 13 : 0; fl[r].n = r ? 13 : 8;
  }
  cat_amostra(amostraItens, AM_N, fl, AM_FILS);
}

static void desmontar(void) {
  cat_amostra(NULL, 0, NULL, 0);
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
  if (daHome(tela) || tela == SHOW_LIBRARY || tela == SHOW_SEARCH || tela == SHOW_TITLE) amostra_catalogo();
  if (daHome(tela)) { vistaAntes = home_vista(); home_definir_vista(tela == SHOW_GALLERY); }
  if (tela == SHOW_SEARCH) busca_iniciar();
  if (tela == SHOW_LIBRARY) biblioteca_iniciar();
  if (tela == SHOW_TITLE && cat_n() > 0) {   // the first title of the real catalogue, only looked at
    int i = cat_em_amostra() ? 8 : 0;   // the sample film: it has a cast and details
    const CatItem *c = cat_item(i);
    HomeItem hi = { .indice = i, .rect = { 0, 0, NV_TELA_BASE_W, NV_TELA_BASE_H },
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
  } else row *= 1.0f + 0.04f * dy;   // one size: up and down only
  size_set(it->id, w, h, row);
  size_get(it->id, &w, &h, &row);   // keep only what the limits allow
  size_set(it->id, w, h, row);
}

static void avancar(void) {
  if (item < 0) {
    int g[G_COUNT], n = menu(g);
    if (escolha == n) {   // the last line of the first screen: everything, hidden and retired too
      for (int i = 1; i < SIZE_COUNT; i++) size_set((SizeId)i, 0, 0, 0);
      return;
    }
    escopo = g[escolha]; item = step(-1, 1, escopo); passo = 0;
  } else if (ITEMS[item].box && passo == 0) passo = 1;
  else { item = step(item, 1, escopo); passo = 0; }
}

static void voltar(void) {
  if (item < 0) { fechar(); return; }
  if (passo) { passo = 0; return; }
  item = step(item, -1, escopo);
  if (item >= 0) passo = ITEMS[item].box ? 1 : 0;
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
    int g[G_COUNT];
    if (k == SDLK_DOWN && escolha < menu(g)) escolha++;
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
    { SizeId id = ITEMS[item].id;
      home_amostra_foco(id == SIZE_HOME_BUTTON || id == SIZE_HOME_SYNOPSIS || id == SIZE_HOME_LOGO || id == SIZE_HOME_DETAILS,
                        id == SIZE_HOME_CONTINUE); }
    home_atualizar(dt, now); menu_atualizar(dt, now);
  }
  if (amostra == SHOW_TITLE && detail_aberto()) {
    detail_amostra_foco(ITEMS[item].id == SIZE_TITLE_CAST ? 1 : ITEMS[item].id == SIZE_TITLE_SECTIONS ? 2 : 0);
    detail_atualizar(dt, now);
  }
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
  int g[G_COUNT], n = menu(g);
  float w = 680.0f, h = item < 0 ? 140.0f + (n + 1) * 52.0f : 190.0f;
  int alto = item >= 0 && (daHome(ITEMS[item].screen) || ITEMS[item].screen == SHOW_TITLE);   // Home rows sit at the bottom
  float x = alto ? NV_TELA_BASE_W - w - 32.0f : 430.0f, y = alto ? 32.0f : NV_TELA_BASE_H - h - 32.0f, ty = y + 24.0f;
  char b[200];
  ajustes_ui_ilha((GfxRect){ x, y, w, h }, 28.0f, 1);
  if (item < 0) {
    linha(TXT_PAINEL_TITULO, i18n("Ajustar tamanhos"), 245, x + 32, ty, w - 64);
    for (int i = 0; i <= n; i++) {
      float ry = y + 92.0f + i * 52.0f;
      if (i == escolha) plrui_linha_foco((GfxRect){ x + 16, ry, w - 32, 48 }, 16.0f, 1.0f);
      linha(TXT_PAINEL_ITEM, i18n(i < n ? GROUPS[g[i]] : "Voltar ao padrão"), 235, x + 32, ry + 10, w - 64);
    }
    linha(TXT_PG_FIM, i18n("↑ ↓ escolhe · OK começa · Voltar sai"), 140, x + 32, y + h - 34, w - 64);
    return;
  }
  { const Item *it = &ITEMS[item];
    float bw, bh, row;
    const char *que = it->box && passo == 0 ? "Tamanho do painel" : it->box ? "Tamanho das linhas e do texto" : "Tamanho";
    size_get(it->id, &bw, &bh, &row);
    int pos = 0, total = 0;
    for (int i = 0; i < N; i++) if (offered(i, escopo)) { total++; pos += i <= item; }
    snprintf(b, sizeof b, "%d / %d · %s", pos, total, i18n(it->name));
    linha(TXT_PAINEL_TITULO, b, 245, x + 32, ty, w - 64);
    if (it->box == 2 && passo == 0) snprintf(b, sizeof b, "%s: %.0f x %.0f", i18n(que), bw, bh);
    else snprintf(b, sizeof b, "%s: %.0f", i18n(que), it->box && passo == 0 ? bw : row);
    linha(TXT_PAINEL_ITEM, b, 235, x + 32, ty + 56, w - 64);
    linha(TXT_PG_FIM, i18n(it->box && passo == 0 ? (it->box == 2 ? "← → largura · ↑ ↓ altura" : "← → largura") : "↑ ↓ muda o tamanho"),
          150, x + 32, ty + 96, w - 64);
    linha(TXT_PG_FIM, i18n("OK continua · Voltar volta · OK longo termina"), 150, x + 32, ty + 128, w - 64);
  }
}

void sizeguide_draw(Uint32 now) {
  if (item < 0) {
    ajustes_desenhar(now);
    gfx_cor((GfxRect){ 0, 0, NV_TELA_BASE_W, NV_TELA_BASE_H }, 0, 0, 0, 0, .35f);
  } else {
    gfx_cor((GfxRect){ 0, 0, NV_TELA_BASE_W, NV_TELA_BASE_H }, 0, .05f, .05f, .06f, 1);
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
