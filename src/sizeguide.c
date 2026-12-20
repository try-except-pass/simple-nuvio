// The size guide (redesign-plan.md). One thing per step: left/right = width,
// up/down = height (or the size itself), OK = next, Back = previous, long OK =
// finish. Sizes apply live and are saved on the way out.
#include "descoberta.h"
#include "sizeguide.h"
#include "sizes.h"
#include "pieces.h"
#include "removeguide.h"
#include "ajustes.h"
#include "avisos.h"
#include "bibclean.h"
#include "celbotao.h"
#include "salvospainel.h"
#include "vertudo.h"
#include "busca.h"
#include "catalogo.h"
#include "ctxmenu.h"
#include "detail.h"
#include "episodios.h"
#include "faixas.h"
#include "escala.h"
#include "home.h"
#include "gfx.h"
#include "idioma.h"
#include "ilha.h"
#include "layout.h"
#include "menu.h"
#include "pausao.h"
#include "player.h"
#include "plrilha.h"
#include "plrui.h"
#include "guiaok.h"
#include "guiacartao.h"
#include "posplay.h"
#include "sinopse.h"
#include "streams.h"
#include "extras.h"
#include "imdbnota.h"
#include "text.h"
#include <stdio.h>
#include <stdlib.h>

enum { SHOW_PILL, SHOW_SOURCES, SHOW_SEARCH, SHOW_HOME, SHOW_GALLERY, SHOW_TITLE, SHOW_EPTITLE,
       SHOW_TRACKS, SHOW_EPISODES, SHOW_WINDOW, SHOW_PAUSEPILL, SHOW_PLAYER, SHOW_NEXT, SHOW_PAUSED, SHOW_MENUS, SHOW_SIDE, SHOW_SETTINGS,
       SHOW_ACTOR, SHOW_NESTE, SHOW_LIBCLEAN, SHOW_COLLECTION, SHOW_SAVED, SHOW_NOTICES, SHOW_PHONE, SHOW_PREVIEW };   // appended: actor page, "in this episode" bubble, "Limpar biblioteca"
enum { G_ALL, G_HERO, G_HOME, G_GALLERY, G_COLLECTION, G_SEARCH, G_TITLE, G_PREVIEW, G_ACTOR, G_SOURCES, G_CONTEXT, G_PLAYER, G_MENU, G_PILL, G_LOOK, G_LIBRARY, G_CATALOGS, G_SETTINGS, G_COUNT };
_Static_assert(G_SETTINGS == SIZEGUIDE_PAGES + 1, "pages only the size guide has go after the shared ones");
// on: the step is offered only while the element is switched on (NULL = always).
typedef struct { SizeId id; int screen, box, group; const char *name; int (*on)(void); } Item;   // box: 0 size only, 1 width+row, 2 width+height+row, 3 left margin, 4 right margin, 5 top line, 6 width and height in percent
static int heroOn(void)    { return ajustes_hero_ligado(); }
// A piece hidden by the removal guide has no size to set.
static int heroLogoOn(void)  { return heroOn() && piece_on(PIECE_HERO_LOGO); }
static int titleLogoOn(void) { return piece_on(PIECE_TITLE_LOGO); }
static int titleSynOn(void)  { return piece_on(PIECE_TITLE_SYNOPSIS); }
static int titleCastOn(void) { return piece_on(PIECE_TITLE_CAST); }
static int previewOn(void)     { return ajustes_previa_titulo(); }
static int previewLogoOn(void) { return previewOn() && piece_on(PIECE_PREVIEW_LOGO); }
static int previewSynOn(void)  { return previewOn() && piece_on(PIECE_PREVIEW_SYNOPSIS); }
static int detailsOn(void) { return heroOn() && (ajustes_hero_genero() || ajustes_hero_ano() || ajustes_hero_duracao() || ajustes_hero_notas()); }
static int synopsisOn(void) { return heroOn() && ajustes_hero_sinopse(); }
static int galleryTitlesOn(void) { return ajustes_menu_galeria() && ajustes_fil_titulos(); }
static int cartoesDeEpisodio(void) {
  int l = ajustes_home_layout();
  return l == HOME_LAYOUT_MODERNA || l == HOME_LAYOUT_DINAMICA;
}
static int cartoesPadrao(void) { return !cartoesDeEpisodio(); }

// The collection side panel's parts: offered only while they are shown (the layout guide can hide each).
static int colPanel(PieceId a, PieceId b) { return ajustes_colecao_painel() && (piece_on(a) || piece_on(b)); }
static int colLogoOn(void) { return colPanel(PIECE_COL_LOGO, PIECE_COL_LOGO); }
static int colDetailsOn(void) { return colPanel(PIECE_COL_YEAR, PIECE_COL_GENRE) || colPanel(PIECE_COL_RATING, PIECE_COL_RATING); }
static int colSynopsisOn(void) { return colPanel(PIECE_COL_SYNOPSIS, PIECE_COL_SYNOPSIS); }
static int colCreditsOn(void) { return colPanel(PIECE_COL_DIRECTOR, PIECE_COL_CAST); }

static int cardTextOn(void) { return ajustes_cw_ligado() || ajustes_rotulos_poster(); }

// Screens with rows of titles offer the same six, in the same order: row titles,
// card text, posters, then the three spaces.
static int menuNaLateral(void) { return !ajustes_menu_topo(); }   // the top bar has no left distance
static const Item ITEMS[] = {
  { SIZE_HOME_BUTTON,     SHOW_HOME,       0, G_HERO,    "Início: botão Ver título", heroOn },
  { SIZE_HOME_SYNOPSIS,   SHOW_HOME,       0, G_HERO,    "Início: sinopse do destaque", synopsisOn },
  { SIZE_HOME_LOGO,       SHOW_HOME,       0, G_HERO,    "Início: logo do destaque", heroLogoOn },
  { SIZE_HOME_DETAILS,    SHOW_HOME,       0, G_HERO,    "Início: detalhes do destaque", detailsOn },
  { SIZE_HOME_HEADINGS,   SHOW_HOME,       0, G_HOME,    "Início: títulos das fileiras", ajustes_fil_titulos },
  { SIZE_HOME_CARD_TEXT,  SHOW_HOME,       0, G_HOME,    "Início: texto dos cartões", cardTextOn },
  { SIZE_HOME_POSTERS,    SHOW_HOME,       0, G_HOME,    "Início: cartazes", 0 },
  { SIZE_HOME_HEADING_GAP,SHOW_HOME,       0, G_HOME,    "Início: espaço abaixo dos títulos", ajustes_fil_titulos },
  { SIZE_HOME_ROWS,       SHOW_HOME,       0, G_HOME,    "Início: espaço entre fileiras", 0 },
  { SIZE_HOME_TITLES,     SHOW_HOME,       0, G_HOME,    "Início: espaço entre cartazes", 0 },
  { SIZE_HOME_CONTINUE,   SHOW_HOME,       0, G_HOME,    "Início: continuar assistindo", ajustes_cw_ligado },
  { SIZE_HOME_LEFT,       SHOW_HOME,       3, G_HOME, "Início: margem à esquerda", 0 },
  { SIZE_HOME_RIGHT,      SHOW_HOME,       4, G_HOME, "Início: margem à direita", 0 },
  { SIZE_GALLERY_HEADINGS,SHOW_GALLERY,    0, G_GALLERY, "Galeria: títulos das fileiras", galleryTitlesOn },
  { SIZE_GALLERY_CARD_TEXT,SHOW_GALLERY,   0, G_GALLERY, "Galeria: texto dos cartões", ajustes_menu_galeria },
  { SIZE_GALLERY_POSTERS, SHOW_GALLERY,    0, G_GALLERY, "Galeria: cartazes", ajustes_menu_galeria },
  { SIZE_GALLERY_HEADING_GAP,SHOW_GALLERY, 0, G_GALLERY, "Galeria: espaço abaixo dos títulos", galleryTitlesOn },
  { SIZE_GALLERY_ROWS,    SHOW_GALLERY,    0, G_GALLERY, "Galeria: espaço entre fileiras", ajustes_menu_galeria },
  { SIZE_GALLERY_TITLES,  SHOW_GALLERY,    0, G_GALLERY, "Galeria: espaço entre cartazes", ajustes_menu_galeria },
  { SIZE_GALLERY_MARGIN,  SHOW_GALLERY,    3, G_GALLERY, "Galeria: margem à esquerda", ajustes_menu_galeria },
  { SIZE_GALLERY_RIGHT,   SHOW_GALLERY,    4, G_GALLERY, "Galeria: margem à direita", ajustes_menu_galeria },
  { SIZE_GALLERY_TOP,     SHOW_GALLERY,    5, G_GALLERY, "Galeria: onde o conteúdo começa", ajustes_menu_galeria },
  { SIZE_COLLECTION,      SHOW_COLLECTION, 0, G_COLLECTION, "Coleções: cartazes", 0 },
  { SIZE_COLLECTION_PANEL,SHOW_COLLECTION, 0, G_COLLECTION, "Coleções: largura do painel", ajustes_colecao_painel },
  { SIZE_COLLECTION_TITLE,SHOW_COLLECTION, 0, G_COLLECTION, "Coleções: título", 0 },
  { SIZE_COLLECTION_LOGO, SHOW_COLLECTION, 0, G_COLLECTION, "Coleções: logo ou título", colLogoOn },
  { SIZE_COLLECTION_DETAILS,SHOW_COLLECTION,0, G_COLLECTION, "Coleções: ano, gêneros e nota", colDetailsOn },
  { SIZE_COLLECTION_SYNOPSIS,SHOW_COLLECTION,0,G_COLLECTION, "Coleções: sinopse", colSynopsisOn },
  { SIZE_COLLECTION_CREDITS,SHOW_COLLECTION,0, G_COLLECTION, "Coleções: direção e elenco", colCreditsOn },
  { SIZE_COLLECTION_LEFT, SHOW_COLLECTION, 3, G_COLLECTION, "Coleções: margem à esquerda", 0 },
  { SIZE_COLLECTION_RIGHT,SHOW_COLLECTION, 4, G_COLLECTION, "Coleções: margem à direita", 0 },
  { SIZE_COLLECTION_TOP,  SHOW_COLLECTION, 5, G_COLLECTION, "Coleções: onde o conteúdo começa", 0 },
  { SIZE_SEARCH,          SHOW_SEARCH,     0, G_SEARCH,  "Busca: títulos das fileiras", 0 },
  { SIZE_SEARCH_CARD_TEXT,SHOW_SEARCH,     0, G_SEARCH,  "Busca: nome do título em foco", 0 },
  { SIZE_SEARCH_POSTERS,  SHOW_SEARCH,     0, G_SEARCH,  "Busca: cartazes", 0 },
  { SIZE_SEARCH_HEADING_GAP,SHOW_SEARCH,   0, G_SEARCH,  "Busca: espaço abaixo dos títulos", 0 },
  { SIZE_SEARCH_ROWS,     SHOW_SEARCH,     0, G_SEARCH,  "Busca: espaço entre fileiras", 0 },
  { SIZE_SEARCH_GAP,      SHOW_SEARCH,     0, G_SEARCH,  "Busca: espaço entre cartazes", 0 },
  { SIZE_SEARCH_KEYS,     SHOW_SEARCH,     0, G_SEARCH,  "Busca: campo de busca", 0 },
  { SIZE_SEARCH_KB,       SHOW_SEARCH,     6, G_SEARCH,  "Busca: teclado", 0 },
  { SIZE_SEARCH_LEFT,     SHOW_SEARCH,     3, G_SEARCH, "Busca: margem à esquerda", 0 },
  { SIZE_SEARCH_RIGHT,    SHOW_SEARCH,     4, G_SEARCH, "Busca: margem à direita", 0 },
  { SIZE_TITLE_LOGO,      SHOW_TITLE,      0, G_TITLE,   "Página do título: logo", titleLogoOn },
  { SIZE_TITLE_BUTTONS,   SHOW_TITLE,      0, G_TITLE,   "Página do título: botões", 0 },
  { SIZE_TITLE_SYNOPSIS,  SHOW_TITLE,      0, G_TITLE,   "Página do título: sinopse", titleSynOn },
  { SIZE_TITLE_INFO,      SHOW_TITLE,      0, G_TITLE,   "Página do título: gênero e ano", 0 },
  { SIZE_TITLE_CAST,      SHOW_TITLE,      0, G_TITLE,   "Página do título: elenco", titleCastOn },
  { SIZE_TITLE_CAST_NAMES,SHOW_TITLE,      0, G_TITLE,   "Página do título: nomes do elenco", titleCastOn },
  { SIZE_TITLE_SECTIONS,  SHOW_TITLE,      0, G_TITLE,   "Página do título: outras informações", 0 },
  { SIZE_TITLE_SEASONS,   SHOW_EPTITLE,    0, G_TITLE,   "Página do título: botões de temporada", 0 },
  { SIZE_TITLE_EPISODES,  SHOW_EPTITLE,    0, G_TITLE,   "Página do título: episódios", cartoesDeEpisodio },
  { SIZE_TITLE_EPISODES_STD,SHOW_EPTITLE,  0, G_TITLE,   "Página do título: episódios", cartoesPadrao },
  { SIZE_TITLE_EPISODE_TEXT,SHOW_EPTITLE,  0, G_TITLE,   "Página do título: texto dos episódios", 0 },
  { SIZE_SIDE_PANELS,     SHOW_SIDE,       0, G_TITLE,   "Sinopse completa", 0 },
  { SIZE_TEXT_SIDE_PANELS,SHOW_SIDE,       0, G_TITLE,   "Sinopse completa: texto", 0 },
  { SIZE_TITLE_LEFT,      SHOW_TITLE,      3, G_TITLE, "Página do título: margem à esquerda", 0 },
  { SIZE_TITLE_RIGHT,     SHOW_TITLE,      4, G_TITLE, "Página do título: margem à direita", 0 },
  { SIZE_PREVIEW_LOGO,     SHOW_PREVIEW,   0, G_PREVIEW, "Prévia do título: logo", previewLogoOn },
  { SIZE_PREVIEW_BUTTONS,  SHOW_PREVIEW,   0, G_PREVIEW, "Prévia do título: botões", previewOn },
  { SIZE_PREVIEW_SYNOPSIS, SHOW_PREVIEW,   0, G_PREVIEW, "Prévia do título: sinopse", previewSynOn },
  { SIZE_PREVIEW_INFO,     SHOW_PREVIEW,   0, G_PREVIEW, "Prévia do título: gênero e ano", previewOn },
  { SIZE_PREVIEW_LEFT,     SHOW_PREVIEW,   3, G_PREVIEW, "Prévia do título: margem do texto", previewOn },
  { SIZE_PREVIEW_CARD,     SHOW_PREVIEW,   3, G_PREVIEW, "Prévia do título: margem do cartão", previewOn },
  { SIZE_ACTOR,           SHOW_ACTOR,      0, G_ACTOR,   "Página do ator: cartazes", 0 },
  { SIZE_TEXT_ACTOR,      SHOW_ACTOR,      0, G_ACTOR,   "Página do ator: texto", 0 },
  { SIZE_ACTOR_ROWS,      SHOW_ACTOR,      0, G_ACTOR,   "Página do ator: espaço entre as fileiras", 0 },
  { SIZE_ACTOR_LEFT,      SHOW_ACTOR,      3, G_ACTOR, "Página do ator: margem à esquerda", 0 },
  { SIZE_ACTOR_RIGHT,     SHOW_ACTOR,      4, G_ACTOR, "Página do ator: margem à direita", 0 },
  { SIZE_SOURCES,         SHOW_SOURCES,    2, G_SOURCES, "Painel de fontes", 0 },
  { SIZE_POPUPS,          SHOW_MENUS,      0, G_CONTEXT, "Menu de contexto", 0 },
  { SIZE_TEXT_POPUPS,     SHOW_MENUS,      0, G_CONTEXT, "Menu de contexto: texto", 0 },
  { SIZE_PLAYER,          SHOW_PLAYER,     0, G_PLAYER,  "Controles do player", 0 },
  { SIZE_TRACKS,          SHOW_TRACKS,     2, G_PLAYER,  "Painel de áudio e legendas", 0 },
  { SIZE_EPISODES,        SHOW_EPISODES,   2, G_PLAYER,  "Painel de episódios", 0 },
  { SIZE_NEXT_EPISODE,    SHOW_NEXT,       2, G_PLAYER,  "Próximo episódio", 0 },
  { SIZE_EPISODE_CAST,    SHOW_NESTE,      0, G_PLAYER,  "Neste episódio: painel", 0 },
  { SIZE_TEXT_EPISODE_CAST,SHOW_NESTE,     0, G_PLAYER,  "Neste episódio: texto", 0 },
  { SIZE_PAUSE_PILL,      SHOW_PAUSEPILL,  0, G_PLAYER,  "Pílula de pausa", ajustes_pausa_overlay },
  { SIZE_PAUSE_SCREEN,    SHOW_PAUSED,     0, G_PLAYER,  "Tela de pausa", ajustes_pausa_overlay },
  { SIZE_PLAYER_LEFT,     SHOW_PLAYER,     3, G_PLAYER, "Player: margem à esquerda", 0 },
  { SIZE_PLAYER_RIGHT,    SHOW_PLAYER,     4, G_PLAYER, "Player: margem à direita", 0 },
  { SIZE_MENU,            SHOW_HOME,       0, G_MENU,    "Menu lateral", 0 },
  { SIZE_MENU_ICONS,      SHOW_HOME,       0, G_MENU,    "Menu lateral: ícones", 0 },
  { SIZE_MENU_LEFT,       SHOW_HOME,       3, G_MENU,    "Menu lateral: distância da borda", menuNaLateral },
  { SIZE_TEXT_MENU,       SHOW_HOME,       0, G_MENU,    "Menu lateral: texto", 0 },
  { SIZE_CLOCK,           SHOW_PILL,       0, G_PILL,    "Pílula do relógio", ajustes_relogio_ligado },
  { SIZE_WINDOW,          SHOW_WINDOW,     0, G_PILL,    "Janelas que abrem da pílula", 0 },
  { SIZE_TEXT_WINDOW,     SHOW_WINDOW,     0, G_PILL,    "Janelas que abrem da pílula: texto", 0 },
  { SIZE_LIBCLEAN,        SHOW_LIBCLEAN,   0, G_LIBRARY, "Limpar biblioteca: cartazes", 0 },
  { SIZE_LIBCLEAN_LEFT,   SHOW_LIBCLEAN,   3, G_LIBRARY, "Limpar biblioteca: margem à esquerda", 0 },
  { SIZE_LIBCLEAN_RIGHT,  SHOW_LIBCLEAN,   4, G_LIBRARY, "Limpar biblioteca: margem à direita", 0 },
  { SIZE_SAVED,           SHOW_SAVED,      0, G_PILL,    "Painel Salvos", 0 },
  { SIZE_TEXT_SAVED,      SHOW_SAVED,      0, G_PILL,    "Painel Salvos: texto", 0 },
  { SIZE_NOTICES,         SHOW_NOTICES,    0, G_PILL,    "Janela de avisos", 0 },
  { SIZE_TEXT_NOTICES,    SHOW_NOTICES,    0, G_PILL,    "Janela de avisos: texto", 0 },
  { SIZE_PHONE,           SHOW_PHONE,      0, G_PILL,    "Painel de digitação pelo celular", celb_disponivel },
  { SIZE_TEXT_PHONE,      SHOW_PHONE,      0, G_PILL,    "Painel de digitação pelo celular: texto", celb_disponivel },
  { SIZE_SETTINGS,        SHOW_SETTINGS,   0, G_SETTINGS,"Ajustes: elementos e texto", 0 },
  { SIZE_TEXT_SETTINGS,   SHOW_SETTINGS,   0, G_SETTINGS,"Ajustes: texto", 0 },
};
#define N (int)(sizeof ITEMS / sizeof *ITEMS)

// The first screen of the guide: what to size. The layout guide shows the same pages, with these names; "Ajustes" is only here.
static const char *const GROUPS[G_COUNT] = {
  "Tudo", "Início: destaque", "Início: fileiras", "Galeria", "Coleções", "Busca", "Página do título", "Prévia do título", "Página do ator",
  "Fontes", "Menu de contexto", "Player e legendas", "Menu lateral", "Relógio e janelas", "Aparência", "Limpar biblioteca", "Catálogos", "Ajustes",
};
const char *sizeguide_page_name(int page) { return GROUPS[page]; }

static int offered(int i, int g) { return (g == G_ALL || ITEMS[i].group == g) && (!ITEMS[i].on || ITEMS[i].on()); }
// The next offered step of group g after `from` in direction d, or -1.
static int step(int from, int d, int g) {
  for (int i = from + d; i >= 0 && i < N; i += d) if (offered(i, g)) return i;
  return -1;
}
int sizeguide_page_has_steps(int page) { return step(-1, 1, page) >= 0; }
// The groups with something to size; returns how many.
static int menu(int g[G_COUNT]) {
  int n = 0;
  for (int i = 0; i < G_COUNT; i++) if (step(-1, 1, i) >= 0) g[n++] = i;
  return n;
}

static int pecaAmostra = -1;
static int embutido;   // drawn and driven by the layout guide: no card, no keys, no layer of its own
static int deGuia;     // opened inside one group by another guide: leaving the group leaves this guide
static int fim, fimLinha, restaurado;   // a page's closing card (only while there is a saved copy)
static int aberto, escolha, item, passo;   // item -1 = the first screen
static int escopo;
static Uint32 okDesde;
static int okSegurado;
static int amostra = -1;   // the sample screen now set up

static int vistaAntes;
static int daHome(int tela) { return tela == SHOW_HOME || tela == SHOW_GALLERY; }

// Previews show the user's own content. These made-up films and rows stand in only
// when the catalogue is empty.
enum { AM_N = 60, AM_FILS = 5 };
static CatItem *amostraItens;
static void amostra_catalogo(void) {
  static const char *const NOMES[] = { "Sample film", "A sample title that is rather long", "Another sample series",
                                       "The one with the very long name that gets cut", "Short" };
  static const char *const LINHAS[AM_FILS] = { "Continue watching", "Sample row", "Popular samples", "A row with a long sample name", "More samples" };
  static CatFileira fl[AM_FILS];
  if (cat_n()) return;
  if (!amostraItens) amostraItens = calloc(AM_N, sizeof *amostraItens);
  if (!amostraItens) return;
  for (int i = 0; i < AM_N; i++) {
    CatItem *c = &amostraItens[i];
    snprintf(c->imdb, sizeof c->imdb, "nvsample%d", i);
    snprintf(c->titulo, sizeof c->titulo, "%s %d", NOMES[i % 5], i + 1);
    snprintf(c->tipo, sizeof c->tipo, "%s", i < 8 ? "series" : "movie");
    snprintf(c->genero, sizeof c->genero, "Drama \xc2\xb7 Adventure");
    snprintf(c->meta, sizeof c->meta, "2026 \xc2\xb7 2 h 14 min");
    snprintf(c->sinopse, sizeof c->sinopse, "A sample synopsis, long enough to fill every line it is given. Two people cross a country "
             "looking for something neither of them can name, and find the other one instead. It goes on a little further.");
    snprintf(c->classificacao, sizeof c->classificacao, "14");
    c->nota = 78; c->naLista = removeguide_open_now() ? 0 : 1; c->listaFontes = ~0u;   // the layout guide's sample title is not saved
    c->nElenco = 8;
    if (i < 8) { c->nTemporadas = 2; c->temporadas[0] = 1; c->temporadas[1] = 2; }
    for (int e = 0; e < 8 && e < CAT_ELENCO_MAX; e++) {
      snprintf(c->elenco[e].nome, sizeof c->elenco[e].nome, "%s", e % 2 ? "A Name That Is Quite Long" : "Sample Actor");
      snprintf(c->elenco[e].papel, sizeof c->elenco[e].papel, "Character %d", e + 1);
    }
    snprintf(c->direcao, sizeof c->direcao, "Sample Director");
    snprintf(c->pais, sizeof c->pais, "Sample Country");
    c->progresso = i < 8 ? 40 : 0; c->restanteMin = i < 8 ? 32 : 0;
    c->temporada = i < 8 ? (removeguide_open_now() ? 1 : 2) : 0; c->episodio = i < 8 ? (removeguide_open_now() ? 2 : 5) : 0;   // the guide: episode 2 of season 1 has progress
    snprintf(c->nomeEpisodio, sizeof c->nomeEpisodio, "%s", i < 8 ? (removeguide_open_now() ? "Pilot" : "The longest episode name") : "");
  }
  for (int r = 0; r < AM_FILS; r++) {
    snprintf(fl[r].chave, sizeof fl[r].chave, "%s", r ? "" : "continue_watching");
    if (r) snprintf(fl[r].chave, sizeof fl[r].chave, "sample.%d", r);
    snprintf(fl[r].titulo, sizeof fl[r].titulo, r == 1 && removeguide_open_now() ? "%s - %s" : "%s", LINHAS[r], i18n("Filme"));   // a type suffix to hide
    snprintf(fl[r].tipo, sizeof fl[r].tipo, "movie");
    fl[r].ini = r ? 8 + (r - 1) * 13 : 0; fl[r].n = r ? 13 : 8;
    fl[r].base[0] = fl[r].catId[0] = 0;
    if (removeguide_open_now()) {   // what the removal guide's pieces need to be drawn
      if (r == 1) snprintf(fl[r].catId, sizeof fl[r].catId, "ai_sample");   // the "AI" tag
      if (r == 2) snprintf(fl[r].titulo, sizeof fl[r].titulo, "Top 10 samples");   // rank numbers
      if (r == 3) {   // a short row with a "See all" card at its end
        fl[r].n = 3;
        snprintf(fl[r].base, sizeof fl[r].base, "https://x.invalid/c");
        snprintf(fl[r].catId, sizeof fl[r].catId, "sample.3");
      }
    }
  }
  cat_amostra(amostraItens, AM_N, fl, AM_FILS);
  { static CatEp ep[24];
    for (int i = 0; i < 24; i++) {
      ep[i].temporada = 1 + i / 12; ep[i].episodio = 1 + i % 12;
      snprintf(ep[i].nome, sizeof ep[i].nome, "%s", i % 2 ? "An episode with a rather long name, to show where it is cut" : "Sample episode");
      snprintf(ep[i].duracao, sizeof ep[i].duracao, "48 min");
      snprintf(ep[i].data, sizeof ep[i].data, "12 March 2026");
      snprintf(ep[i].sinopse, sizeof ep[i].sinopse, "A sample episode synopsis, long enough to fill every line it is given on a card.");
    }
    cat_amostra_episodios(ep, 24); }
}

// The title a preview shows: the first of that kind with art (the first of that kind if none has it).
int sizeguide_titulo(int serie) {
  int so = -1;
  for (int i = 0; i < cat_n(); i++) {
    const CatItem *c = cat_item(i);
    if (strcmp(c->tipo, serie ? "series" : "movie")) continue;
    if (c->poster[0] && c->backdrop[0]) return i;
    if (so < 0) so = i;
  }
  return so < 0 ? 0 : so;
}

static int sobreTitulo(int tela) { return tela == SHOW_SOURCES || tela == SHOW_MENUS || tela == SHOW_SIDE || tela == SHOW_ACTOR; }   // opened from the title page
static int noTitulo(int tela) { return tela == SHOW_TITLE || tela == SHOW_EPTITLE || tela == SHOW_PREVIEW || sobreTitulo(tela); }
// Panels of the player and of the pill, drawn over a still of a sample title.
static int sobreArte(int tela) { return tela >= SHOW_TRACKS && tela != SHOW_SETTINGS && tela != SHOW_PREVIEW && !sobreTitulo(tela); }

static void desmontar(void) {
  int amostrado = cat_em_amostra();   // real sources are left alone
  if (daHome(amostra)) home_definir_vista(vistaAntes);
  if (noTitulo(amostra)) detail_fechar_seco();
  if (amostra == SHOW_TRACKS) faixas_amostra(0);
  if (amostra == SHOW_EPISODES) episodios_amostra(-1);
  if (amostra == SHOW_WINDOW) ilha_amostra(NULL);
  if (amostra == SHOW_NEXT) posplay_amostra(-1);
  if (amostra == SHOW_NESTE) player_amostra_neste(0);
  if (amostra == SHOW_PAUSED || amostra == SHOW_PAUSEPILL) pausao_amostra(-1);
  if (amostra == SHOW_MENUS) ctx_amostra_fechar();
  if (amostra == SHOW_SIDE) sinopse_fechar();
  if (amostra == SHOW_LIBCLEAN) bibclean_amostra(0);
  if (amostra == SHOW_COLLECTION) vertudo_fechar_seco();
  if (amostra == SHOW_SAVED) spainel_fechar();
  if (amostra == SHOW_NOTICES) { SDL_Event e = {0}; e.type = SDL_KEYDOWN; e.key.keysym.sym = SDLK_ESCAPE; avisos_evento(&e); }
  if (amostra == SHOW_PHONE) celb_fechar();
  cat_amostra_episodios(NULL, 0);
  cat_amostra(NULL, 0, NULL, 0);
  menu_fechar();
  if (amostra == SHOW_SOURCES) {
    SDL_Event e = {0};
    stream_amostra_sem_filtro(0);
    e.type = SDL_KEYDOWN; e.key.keysym.sym = SDLK_ESCAPE;
    stream_folha_evento(&e);
    if (amostrado) stream_invalidar("size guide sample");
  }
  amostra = -1;
}

static int nFontesAmostra;
// The sample sources, set again whenever a live add-on answer replaces them (the guide shows made-up data, never the add-ons').
static void amostraFontes(void) {
    static const char *JSON = "{\"streams\":["
      "{\"url\":\"https://x.invalid/1.mkv\",\"name\":\"[RD+] Sample 4K DV HDR10+ Atmos REMUX with a very long add-on name\",\"description\":\"Sample.Show.S02E05.The.Longest.Episode.Name.2160p.WEB-DL.DDP5.1.Atmos.DV.H.265.MULTI.SUBS.mkv\\n12.3 GB English French German Spanish\"},"
      "{\"url\":\"https://x.invalid/2.mkv\",\"name\":\"Sample\\n1080p\",\"title\":\"Sample.Show.S02E05.1080p.WEB-DL.mkv\"},"
      "{\"url\":\"https://x.invalid/3.mkv\",\"name\":\"Sample 720p\",\"description\":\"720p WEB\"}]}";
    Stream *v = NULL;
    int n = stream_extrair(JSON, "Sample add-on with a long name", &v);
    if (removeguide_open_now() && n >= 2) {   // languages, and a torrent with seeders
      snprintf(v[0].audioIdiomas, sizeof v[0].audioIdiomas, "English, French");
      snprintf(v[0].legendaIdiomas, sizeof v[0].legendaIdiomas, "English, Portuguese");
      v[1].url[0] = 0;
      snprintf(v[1].infoHash, sizeof v[1].infoHash, "0123456789abcdef0123456789abcdef01234567");
      v[1].semeadores = 42; v[1].temSemeadores = 1;
    }
    stream_definir_alvo("");
    stream_definir_lista(v, n);
    stream_folha_nome("Sample show");
    stream_folha_contexto("S2:E5");
    free(v);
  nFontesAmostra = stream_n();
}

// Made-up content with long names. Nothing here is saved or sent anywhere.
static void montar(int tela) {
  if (tela == amostra) return;
  desmontar();
  amostra = tela;
  if (tela != SHOW_PILL) amostra_catalogo();
  if (daHome(tela)) { vistaAntes = home_vista(); home_definir_vista(tela == SHOW_GALLERY); }
  if (tela == SHOW_SEARCH) { busca_iniciar(); busca_amostra_modo(0); }
  // The player's previews need the series' episode list, which only the title page asks for.
  if (!cat_em_amostra() && sobreArte(tela)) desc_episodios(sizeguide_titulo(1), 0);
  if (noTitulo(tela) && cat_n()) {
    int i = sizeguide_titulo(tela == SHOW_EPTITLE);   // a series for the episodes, a film for the rest
    const CatItem *c = cat_item(i);
    HomeItem hi = { .indice = i, .rect = { 0, 0, NV_TELA_BASE_W, NV_TELA_BASE_H },
                    .titulo = c->titulo, .genero = c->genero, .meta = c->meta };
    detail_abrir(&hi);
    detail_amostra_previa(tela == SHOW_PREVIEW);   // the title page steps show the full page, whatever Home has in focus
  }
  if (tela == SHOW_NESTE) player_amostra_neste(1);
  if (tela == SHOW_LIBCLEAN) bibclean_amostra(1);
  if (tela == SHOW_COLLECTION) vertudo_amostra_colecao();
  if (tela == SHOW_TRACKS) faixas_amostra(1);
  if (tela == SHOW_EPISODES) episodios_amostra(sizeguide_titulo(1));
  if (tela == SHOW_NEXT) posplay_amostra(sizeguide_titulo(1));
  if (tela == SHOW_PAUSED || tela == SHOW_PAUSEPILL) pausao_amostra(sizeguide_titulo(removeguide_open_now()));   // the removal guide: an episode, so its line shows
  if (tela == SHOW_WINDOW && cat_n()) {
    const CatItem *c = cat_item(sizeguide_titulo(0));
    static IlhaCartao k;
    memset(&k, 0, sizeof k);
    snprintf(k.chave, sizeof k.chave, "sizeguide");
    snprintf(k.titulo, sizeof k.titulo, "%s", c->titulo);
    snprintf(k.sinopse, sizeof k.sinopse, "%s", c->sinopse);
    snprintf(k.poster, sizeof k.poster, "%s", c->poster);
    snprintf(k.logo, sizeof k.logo, "%s", c->logo);
    snprintf(k.arte, sizeof k.arte, "%s", c->backdrop);
    k.progresso = .4f; k.restanteMin = 72;
    if (removeguide_open_now()) { k.serie = 1; k.t = 1; k.e = 4; snprintf(k.epNome, sizeof k.epNome, "An episode with a long name"); }   // the episode line
    ilha_amostra(&k);
  }
  if (tela == SHOW_MENUS && cat_n()) {
    int f = sizeguide_titulo(0);
    ctx_abrir_cartaz(f, (GfxRect){ 672, 288, 312, 468 }, cat_item(f)->poster);   // screen px
  }
  if (tela == SHOW_SIDE && cat_n()) { const CatItem *c = cat_item(sizeguide_titulo(0)); sinopse_abrir(c->titulo, c->sinopse); }
  if (tela == SHOW_SAVED) spainel_abrir();
  if (tela == SHOW_NOTICES) avisos_abrir();
  if (tela == SHOW_PHONE) celb_abrir(1, "Buscar");
  if (tela == SHOW_SOURCES) {   // real titles: the app asks the add-ons for the open title, as usual
    if (cat_em_amostra()) { stream_amostra_sem_filtro(1); amostraFontes(); }
    stream_folha_abrir();
  }
}

int sizeguide_open_now(void) { return aberto; }

void sizeguide_amostra_catalogo(void) { amostra_catalogo(); }

// The previews use the player's state, so a video held for instant resume is let go first (its progress is saved).
void sizeguide_open(void) { player_descartar_retido(); aberto = 1; fim = 0; item = -1; escolha = 0; okSegurado = 0; deGuia = 0; }

void sizeguide_open_group(int group) {
  sizeguide_open();
  if (step(-1, 1, group) >= 0) { escopo = group; item = step(-1, 1, group); passo = 0; deGuia = 1; }
}

static void fechar(void) {
  desmontar();
  aberto = 0;
  if (!sizes_save()) printf("[sizes] not saved: sizes.txt could not be read or written\n");
}

// Arrows: dx widens, dy raises. Each limit is the entry's own (size_set clamps on read).
void sizeguide_show(SizeId id) {
  item = -1; fim = 0;
  for (int i = 0; i < N && id != SIZE_NONE; i++) if (ITEMS[i].id == id) { item = i; break; }
}
void sizeguide_close(void) { desmontar(); aberto = 0; }

// The layout guide shows a sample screen as the preview of a group of pieces: it sets the screen (the size-guide
// element `id`) and the piece in focus every frame, calls sizeguide_update/draw, and lets go with the last call.
void sizeguide_embutir(SizeId id, int piece) {
  embutido = 1;
  removeguide_embed(1);
  sizeguide_show(id);
  sizeguide_peca(piece);
}
void sizeguide_embutir_fim(void) {
  desmontar();
  item = -1; embutido = 0; pecaAmostra = -1;
  removeguide_embed(0);
}

static void ajustar(int dx, int dy) {
  const Item *it = &ITEMS[item];
  float w, h, row;
  if (it->box == 2) size_freeze(it->id);
  size_get(it->id, &w, &h, &row);
  if (it->box == 6) { w += dx * 5.0f; h += dy * 5.0f; }   // wider with right, taller with up
  else if (it->box == 5) row -= dy * 16.0f;   // the line the content starts at
  else if (it->box >= 3) row += (it->box == 3 ? dx : -dx) * 16.0f;   // the content moves the way the arrow points
  else if (it->box && passo == 0) {   // the panel
    // The arrow points where the free edge goes: the pill's panels hang from the top right, the next episode sits bottom left.
    int s = it->id == SIZE_NEXT_EPISODE ? 1 : -1;
    if (dx) w += s * dx * 16.0f;
    if (dy && it->box == 2) h += s * dy * 24.0f;
  } else row += dy * fmaxf(1.0f, floorf(row * 0.04f + 0.5f));   // one size: up and down only; whole steps, never less than 1, so small values move on one press and up/down undo each other
  size_set(it->id, w, h, row);
  size_get(it->id, &w, &h, &row);   // keep only what the limits allow
  if (it->id == SIZE_MENU_LEFT) row = fmaxf(row, 96.0f - ajustes_menu_base());   // no dead presses past the edge
  if (it->id == SIZE_SEARCH_KEYS) row *= busca_teclado_cabe();   // and what the screen fits
  if (it->box && it->box < 3 && passo) row = fminf(row, size_row_max(it->id));   // no dead presses past what the width holds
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
  } else if (fim && fimLinha == 1) {
    for (int i = 0; i < N; i++) if (ITEMS[i].group == ITEMS[item].group) sizes_restore(ITEMS[i].id);
    restaurado = 1; fimLinha = 0;
  } else if (ITEMS[item].box && ITEMS[item].box < 3 && passo == 0) passo = 1;
  else {
    int prox = step(item, 1, escopo);
    if (!fim && sizes_kept() && (prox < 0 || ITEMS[prox].group != ITEMS[item].group)) { fim = 1; fimLinha = restaurado = 0; return; }
    fim = 0; item = prox; passo = 0; if (item < 0 && deGuia) fechar();   // the end of the group: back to the guide that opened it
  }
}

static void voltar(void) {
  if (item < 0) { fechar(); return; }
  if (fim) { fim = 0; return; }
  if (passo) { passo = 0; return; }
  item = step(item, -1, escopo);
  if (item < 0 && deGuia) { fechar(); return; }
  if (item >= 0) passo = ITEMS[item].box && ITEMS[item].box < 3 ? 1 : 0;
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
  else if (fim) { if (k == SDLK_UP) fimLinha = 0; else if (k == SDLK_DOWN) fimLinha = 1; }
  else if (k == SDLK_LEFT) ajustar(-1, 0);
  else if (k == SDLK_RIGHT) ajustar(1, 0);
  else if (k == SDLK_UP) ajustar(0, 1);
  else if (k == SDLK_DOWN) ajustar(0, -1);
}

// The removal guide asks for the sample to be in the state its piece needs (an empty search
// field, OK held, a film on the pause screen). Idempotent: it runs every frame.
void sizeguide_peca(int piece) { pecaAmostra = piece; }
static void aplicarPeca(void) {
  static int modoBusca = -1, pausaNota = 0;
  int vazio;
  if (!removeguide_open_now() || pecaAmostra < 0) return;
  vazio = pecaAmostra == PIECE_SEARCH_PLACEHOLDER || pecaAmostra == PIECE_SEARCH_EMPTY;
  if (amostra == SHOW_SEARCH && vazio != modoBusca) busca_amostra_modo(modoBusca = vazio);
  if (amostra != SHOW_SEARCH) modoBusca = -1;
  if (noTitulo(amostra) && cat_em_amostra()) extras_amostra();
  if (amostra == SHOW_PAUSED && !pausaNota) { imdbnota_publicar("nvsample0", 78); pausaNota = 1; }
  if (amostra != SHOW_PAUSED) pausaNota = 0;
}

void sizeguide_update(float dt, Uint32 now) {
  if (item >= 0) montar(ITEMS[item].screen);
  else desmontar();
  if (amostra == SHOW_SEARCH) {
    busca_amostra_foco(ITEMS[item].id == SIZE_SEARCH_CARD_TEXT, ITEMS[item].id == SIZE_SEARCH_KEYS || ITEMS[item].id == SIZE_SEARCH_KB);
    busca_atualizar(dt, now);
  }
  if (daHome(amostra)) {
    if (ITEMS[item].id == SIZE_MENU || ITEMS[item].id == SIZE_MENU_ICONS || ITEMS[item].id == SIZE_TEXT_MENU || ITEMS[item].id == SIZE_MENU_LEFT) menu_abrir(); else menu_fechar();
    { SizeId id = ITEMS[item].id;
      home_amostra_foco(id == SIZE_HOME_BUTTON || id == SIZE_HOME_SYNOPSIS || id == SIZE_HOME_LOGO || id == SIZE_HOME_DETAILS,
                        id == SIZE_HOME_CONTINUE || (id == SIZE_HOME_CARD_TEXT && ajustes_cw_ligado())); }
    { int fr = removeguide_open_now() ? ( pecaAmostra == PIECE_HOME_AI || pecaAmostra == PIECE_WATCHED_BADGE || pecaAmostra == PIECE_CARD_NAMES ? 1 :
                                          pecaAmostra == PIECE_HOME_TOP10 ? 2 : pecaAmostra == PIECE_HOME_SEEALL ? 3 : -1) : -1;
      if (fr >= 0) home_amostra_fileira(fr); }
    home_atualizar(dt, now); menu_atualizar(dt, now);
  }
  if (noTitulo(amostra) && detail_aberto()) {
    { int parte = ITEMS[item].id == SIZE_TITLE_CAST || ITEMS[item].id == SIZE_TITLE_CAST_NAMES ? 1 : ITEMS[item].id == SIZE_TITLE_SECTIONS ? 2 :
                  ITEMS[item].id == SIZE_TITLE_EPISODES || ITEMS[item].id == SIZE_TITLE_EPISODE_TEXT ||
                  ITEMS[item].id == SIZE_TITLE_SEASONS || ITEMS[item].id == SIZE_TITLE_EPISODES_STD ? 3 : 0;
      if (removeguide_open_now() && parte == 2)   // the section the piece belongs to
        parte = pecaAmostra == PIECE_TITLE_RELATED ? 4 : pecaAmostra == PIECE_TITLE_TRAILERS ? 5 :
                pecaAmostra == PIECE_TITLE_STUDIOS ? 6 : pecaAmostra == PIECE_TITLE_COLLECTION ? 7 : 2;
      if (removeguide_open_now() && pecaAmostra == PIECE_TITLE_CHART) parte = 9;   // under the episode cards
      detail_amostra_foco(parte); }
    if (amostra == SHOW_ACTOR) detail_amostra_pessoa(1);
    detail_atualizar(dt, now);
  }
  aplicarPeca();
  if (amostra == SHOW_EPISODES) episodios_atualizar(dt);
  if (amostra == SHOW_SAVED) spainel_atualizar(dt, now);
  if (amostra == SHOW_NOTICES) avisos_atualizar(dt, now);
  if (amostra == SHOW_PHONE) celb_atualizar(dt);
  if (amostra == SHOW_SETTINGS) ajustes_atualizar(dt, now);
  if (amostra == SHOW_LIBCLEAN) bibclean_update(dt, now);
  if (amostra == SHOW_COLLECTION && vertudo_aberta()) vertudo_atualizar(dt, now);
  if (amostra == SHOW_WINDOW) ilha_modal_abrir();   // opens once the pill has taken the card
  if (amostra == SHOW_MENUS) ctx_atualizar(dt, now);
  // Also over the panels: a closed sources panel still has to finish fading, or it hides the player's controls.
  if (amostra == SHOW_SOURCES && cat_em_amostra() && stream_n() != nFontesAmostra) amostraFontes();
  if (amostra == SHOW_SOURCES || sobreArte(amostra)) stream_folha_atualizar(dt, now);
}

static void linha(TxtEstilo estilo, const char *s, int cinza, float x, float y, float larg) {
  txt_desenhar_alpha(txt_linha_corta(estilo, s, cinza, cinza, cinza, 255, larg), x, y, 1.0f);
}

// What lies under a panel: a still of the sample film, and the panel's own drawing over it.
static void painel(Uint32 now) {
  int tocando = amostra == SHOW_PLAYER || amostra == SHOW_NEXT || amostra == SHOW_NESTE || amostra == SHOW_PAUSED || amostra == SHOW_PAUSEPILL;
  // the pause screen draws the same title as the still under it (the layout guide's sample is an episode)
  int pausa = amostra == SHOW_PAUSED || amostra == SHOW_PAUSEPILL;
  player_amostra_desenhar(now, sizeguide_titulo(amostra == SHOW_NEXT || (pausa && removeguide_open_now())), amostra == SHOW_PLAYER);
  if (!tocando) gfx_cor((GfxRect){ 0, 0, NV_TELA_BASE_W, NV_TELA_BASE_H }, 0, 0, 0, 0, .35f);
  if (amostra == SHOW_TRACKS) faixas_desenhar(now);
  if (amostra == SHOW_EPISODES) episodios_desenhar();
  plrilha_velocidade(removeguide_open_now() ? 150 : 0);   // the guide shows the speed label
  if (amostra != SHOW_WINDOW) plrilha_desenhar(now);
}

static void cartao(void) {
  int g[G_COUNT], n = menu(g);
  const float linhaLista = fminf(52.0f, floorf((NV_TELA_BASE_H - 64.0f - 148.0f) / (n + 1)));   // the group list fits the screen
  float w = 680.0f, h = fim ? 220.0f : item < 0 ? 148.0f + (n + 1) * linhaLista : ITEMS[item].id == SIZE_HOME_CONTINUE || (ITEMS[item].box && (passo == 0 || ITEMS[item].box >= 3)) ? 188.0f : 160.0f;   // the first screen also holds the bubble line
  int alto = item >= 0 && (daHome(ITEMS[item].screen) || ITEMS[item].screen == SHOW_TITLE || ITEMS[item].screen == SHOW_EPTITLE ||   // these sit at the bottom
                           ITEMS[item].screen == SHOW_PLAYER || ITEMS[item].screen == SHOW_NEXT || ITEMS[item].screen == SHOW_PAUSED ||
                           ITEMS[item].screen == SHOW_MENUS || ITEMS[item].id == SIZE_SEARCH_KEYS || ITEMS[item].id == SIZE_SEARCH_KB ||   // the search keyboard is at the bottom
                           ITEMS[item].screen == SHOW_ACTOR || ITEMS[item].screen == SHOW_NESTE || ITEMS[item].screen == SHOW_LIBCLEAN ||
                           ITEMS[item].screen == SHOW_PREVIEW);
  char b[200], titulo[200] = "";
  if (item >= 0 && !fim) {   // the card grows to the whole title
    int pos = 0, total = 0;
    for (int i = 0; i < N; i++) if (offered(i, escopo)) { total++; pos += i <= item; }
    guia_cartao_titulo(titulo, sizeof titulo, &w, pos, total, ITEMS[item].name);
  }
  // A panel opens on the right: the card goes to the left edge, off what it edits.
  int painelDir = item >= 0 && (ITEMS[item].screen == SHOW_SOURCES || ITEMS[item].screen == SHOW_TRACKS || ITEMS[item].screen == SHOW_EPISODES ||
                                ITEMS[item].screen == SHOW_NESTE || ITEMS[item].screen == SHOW_WINDOW || ITEMS[item].screen == SHOW_SAVED ||
                                ITEMS[item].screen == SHOW_NOTICES || ITEMS[item].screen == SHOW_PHONE || ITEMS[item].screen == SHOW_PILL ||
                                ITEMS[item].screen == SHOW_COLLECTION);
  float x = painelDir ? 32.0f : alto ? NV_TELA_BASE_W - w - 32.0f : fminf(430.0f, NV_TELA_BASE_W - w - 32.0f);
  float y = alto && !painelDir ? 32.0f : NV_TELA_BASE_H - h - 32.0f, ty = y + 24.0f;
  ajustes_ui_ilha((GfxRect){ x, y, w, h }, 28.0f, 1);
  if (fim) {
    linha(TXT_PAINEL_TITULO, i18n(GROUPS[ITEMS[item].group]), 245, x + 32, ty, w - 64);
    for (int i = 0; i < 2; i++) {
      float ry = y + 92.0f + i * 52.0f;
      if (i == fimLinha) plrui_linha_foco((GfxRect){ x + 16, ry, w - 32, 48 }, 16.0f, 1.0f);
      linha(TXT_PAINEL_ITEM, i18n(i == 0 ? "Continuar" : restaurado ? "Página restaurada." : "Restaurar esta página"), 235, x + 32, ry + 10, w - 64);
    }
    return;
  }
  if (item < 0) {
    linha(TXT_PAINEL_TITULO, i18n("Guia de tamanhos"), 245, x + 32, ty, w - 64);
    for (int i = 0; i <= n; i++) {
      float ry = y + 92.0f + i * linhaLista;
      if (i == escolha) plrui_linha_foco((GfxRect){ x + 16, ry, w - 32, linhaLista - 4 }, 16.0f, 1.0f);
      linha(TXT_PAINEL_ITEM, i18n(i < n ? GROUPS[g[i]] : "Voltar ao padrão"), 235, x + 32, ry + 10, w - 64);
    }
    return;
  }
  { const Item *it = &ITEMS[item];
    float bw, bh, row;
    const char *que = it->box == 6 ? "Tamanho" : it->box == 5 ? "Início do conteúdo" : it->box >= 3 ? "Margem" : it->box && passo == 0 ? "Tamanho do painel" : it->box ? "Tamanho das linhas e do texto" : "Tamanho";
    size_get(it->id, &bw, &bh, &row);
    float dy = 0;   // the note under the title pushes the lines below it down
    linha(TXT_PAINEL_TITULO, titulo, 245, x + 32, ty, w - 64);
    if (it->id == SIZE_HOME_CONTINUE) { linha(TXT_PG_FIM, i18n("Só vale para o estilo Cartão"), 150, x + 32, ty + 34, w - 64); dy = 28; }
    else if (it->box >= 3 && it->box < 6) { linha(TXT_PG_FIM, i18n(it->box == 5 ? "Cima e baixo movem o conteúdo" : it->id == SIZE_MENU_LEFT ? "Esquerda e direita movem o menu" : "Esquerda e direita movem o conteúdo"), 150, x + 32, ty + 40, w - 64); dy = 32; }
    else if ((it->box == 2 && passo == 0) || it->box == 6) { linha(TXT_PG_FIM, i18n("Esquerda e direita: largura · cima e baixo: altura"), 150, x + 32, ty + 40, w - 64); dy = 32; }
    ty += dy;
    if (it->box == 6) snprintf(b, sizeof b, "%s: %.0f%% x %.0f%%", i18n(que), bw, bh);
    else if (it->box == 2 && passo == 0) snprintf(b, sizeof b, "%s: %.0f x %.0f", i18n(que), bw, bh);
    else snprintf(b, sizeof b, "%s: %.0f", i18n(que), it->id == SIZE_MENU_LEFT ? ajustes_menu_distancia() : it->box && it->box < 3 && passo == 0 ? bw : row);
    linha(TXT_PAINEL_ITEM, b, 235, x + 32, ty + 56, w - 64);
    linha(TXT_PG_FIM, i18n("OK longo termina"), 150, x + 32, ty + 96, w - 64);
    guiaok_barra(x + 32, ty + 128, w - 64, okSegurado, okDesde);
  }
}

void sizeguide_draw(Uint32 now) {
  if (item < 0 && embutido) return;
  if (item < 0) {
    ajustes_desenhar(now);
    gfx_cor((GfxRect){ 0, 0, NV_TELA_BASE_W, NV_TELA_BASE_H }, 0, 0, 0, 0, .35f);
  } else {
    gfx_cor((GfxRect){ 0, 0, NV_TELA_BASE_W, NV_TELA_BASE_H }, 0, .05f, .05f, .06f, 1);
    const Item *it = &ITEMS[item];
    if (amostra == SHOW_LIBCLEAN) bibclean_amostra_desenhar(now);
    else if (amostra == SHOW_COLLECTION) { if (vertudo_aberta()) vertudo_desenhar(now); }
    else if (sobreArte(amostra)) painel(now);
    else if (amostra == SHOW_SEARCH) busca_desenhar(now);
    else if (amostra == SHOW_SETTINGS) ajustes_desenhar(now);
    else if (daHome(amostra)) { home_desenhar(now); menu_desenhar(now); }
    else if (noTitulo(amostra) && detail_aberto()) detail_desenhar(now);
    if (sobreTitulo(amostra) && amostra != SHOW_ACTOR) gfx_cor((GfxRect){ 0, 0, NV_TELA_BASE_W, NV_TELA_BASE_H }, 0, 0, 0, 0, .35f);
    if (amostra == SHOW_MENUS) ctx_desenhar(now);
    if (amostra == SHOW_SIDE) sinopse_desenhar();
    if (amostra == SHOW_SOURCES) stream_folha_desenhar(now);
    if (amostra == SHOW_SAVED) spainel_desenhar(now);
    if (amostra == SHOW_NOTICES) avisos_desenhar(now);
    if (amostra == SHOW_PHONE) celb_desenhar();
    if (amostra == SHOW_SOURCES || amostra == SHOW_WINDOW || it->screen == SHOW_PILL) {
      ilha_relogio_visivel(!removeguide_open_now() || ajustes_relogio_ligado());
      ilha_posicionar(1);
      ilha_desenhar(now);
    }
  }
  if (!embutido) cartao();
}
