// First screen: which screens. Then one piece per step: up/down = show or hide,
// OK = next, Back = previous, long OK = finish.
#include "removeguide.h"
#include "sizeguide.h"
#include "pieces.h"
#include "sizes.h"
#include "ajustes.h"
#include "fileiras.h"
#include "idioma.h"
#include "layout.h"
#include "plrui.h"
#include "guiaok.h"
#include "guiacartao.h"
#include "text.h"
#include <stdio.h>

enum { G_ALL = REMOVE_ALL, G_HOME = REMOVE_HOME, G_GALLERY = REMOVE_GALLERY, G_SEARCH = REMOVE_SEARCH, G_TITLE = REMOVE_TITLE,
       G_STREAMS = REMOVE_STREAMS, G_PLAYER = REMOVE_PLAYER, G_PAUSE = REMOVE_PAUSE, G_MENUS = REMOVE_MENUS, G_LIBRARY = REMOVE_LIBRARY, G_COUNT = REMOVE_COUNT };
static const char *const GROUPS[G_COUNT] = {
  "Tudo", "Início", "Galeria", "Busca", "Página do título", "Fontes", "Player", "Pausa", "Menus e relógio", "Limpar biblioteca",
};

static int hero(void)    { return ajustes_hero_ligado(); }
static int cw(void)      { return ajustes_cw_ligado(); }
static int gallery(void) { return ajustes_menu_galeria(); }
// Only the Gallery's Continue row draws these, and it is there only if the user put it there.
static int galleryCw(void) { return gallery() && cw() && fil_na_vista("continue_watching", 1); }
static int sidebar(void) { return !ajustes_menu_topo(); }
static int pause(void)   { return ajustes_pausa_overlay(); }
static int episodes(void) { int l = ajustes_home_layout(); return l == HOME_LAYOUT_MODERNA || l == HOME_LAYOUT_DINAMICA; }

// look: the size-guide element whose sample screen shows the piece.
typedef struct { PieceId id; SizeId look; int group; int (*on)(void); } Step;
static const Step STEPS[] = {
  { PIECE_HOME_HEADINGS, SIZE_HOME_HEADINGS,  G_HOME, 0 },
  { PIECE_HOME_TYPE,     SIZE_HOME_HEADINGS,  G_HOME, 0 },
  { PIECE_POSITION,      SIZE_HOME_HEADINGS,  G_HOME, 0 },
  { PIECE_CARD_NAMES,    SIZE_HOME_CARD_TEXT, G_HOME, 0 },
  { PIECE_HOME_RATINGS,  SIZE_HOME_CONTINUE,  G_HOME, 0 },
  { PIECE_CW_BADGE,      SIZE_HOME_CONTINUE,  G_HOME, cw },
  { PIECE_CW_EPISODE,    SIZE_HOME_CONTINUE,  G_HOME, cw },
  { PIECE_CW_NUMBER,     SIZE_HOME_CONTINUE,  G_HOME, cw },
  { PIECE_CW_BAR,        SIZE_HOME_CONTINUE,  G_HOME, cw },
  { PIECE_HERO_LOGO,     SIZE_HOME_SYNOPSIS,  G_HOME, hero },
  { PIECE_HERO_STATUS,   SIZE_HOME_SYNOPSIS,  G_HOME, hero },
  { PIECE_HERO_GENRE,    SIZE_HOME_SYNOPSIS,  G_HOME, hero },
  { PIECE_HERO_YEAR,     SIZE_HOME_SYNOPSIS,  G_HOME, hero },
  { PIECE_HERO_DURATION, SIZE_HOME_SYNOPSIS,  G_HOME, hero },
  { PIECE_HERO_AGE,      SIZE_HOME_HEADINGS,  G_HOME, hero },   // a banner that is not a continue item
  { PIECE_HERO_RATING,   SIZE_HOME_SYNOPSIS,  G_HOME, hero },
  { PIECE_HERO_SYNOPSIS, SIZE_HOME_SYNOPSIS,  G_HOME, hero },
  { PIECE_HERO_DOTS,     SIZE_HOME_SYNOPSIS,  G_HOME, hero },
  { PIECE_HOME_AI,       SIZE_HOME_HEADINGS,  G_HOME, 0 },
  { PIECE_HOME_SEEALL,   SIZE_HOME_HEADINGS,  G_HOME, 0 },
  { PIECE_HOME_TOP10,    SIZE_HOME_CARD_TEXT, G_HOME, 0 },
  { PIECE_HOME_HOLDHINT, SIZE_HOME_CARD_TEXT, G_HOME, 0 },
  { PIECE_WATCHED_BADGE, SIZE_HOME_CARD_TEXT, G_HOME, 0 },
  { PIECE_GAL_HEADINGS,     SIZE_GALLERY_HEADINGS,  G_GALLERY, gallery },
  { PIECE_POSITION_GAL,     SIZE_GALLERY_HEADINGS,  G_GALLERY, gallery },
  { PIECE_CARD_NAMES,       SIZE_GALLERY_CARD_TEXT, G_GALLERY, gallery },
  { PIECE_GAL_RATINGS,      SIZE_GALLERY_POSTERS,   G_GALLERY, galleryCw },
  { PIECE_CW_BADGE_GAL,     SIZE_GALLERY_POSTERS,   G_GALLERY, galleryCw },
  { PIECE_CW_EPISODE_GAL,   SIZE_GALLERY_POSTERS,   G_GALLERY, galleryCw },
  { PIECE_CW_NUMBER_GAL,    SIZE_GALLERY_POSTERS,   G_GALLERY, galleryCw },
  { PIECE_CW_BAR_GAL,       SIZE_GALLERY_POSTERS,   G_GALLERY, galleryCw },
  { PIECE_SEARCH_HEADINGS,    SIZE_SEARCH,      G_SEARCH, 0 },
  { PIECE_SEARCH_ORIGIN,      SIZE_SEARCH,      G_SEARCH, 0 },
  { PIECE_SEARCH_TITLE,       SIZE_SEARCH_CARD_TEXT, G_SEARCH, 0 },
  { PIECE_SEARCH_MIC,         SIZE_SEARCH_KEYS, G_SEARCH, 0 },
  { PIECE_SEARCH_PLACEHOLDER, SIZE_SEARCH_KEYS, G_SEARCH, 0 },
  { PIECE_SEARCH_EMPTY,       SIZE_SEARCH_KEYS, G_SEARCH, 0 },
  { PIECE_TITLE_LOGO,      SIZE_TITLE_LOGO,     G_TITLE, 0 },
  { PIECE_TITLE_SYNOPSIS,  SIZE_TITLE_SYNOPSIS, G_TITLE, 0 },
  { PIECE_TITLE_GENRE,     SIZE_TITLE_INFO,     G_TITLE, 0 },
  { PIECE_TITLE_YEAR,      SIZE_TITLE_INFO,     G_TITLE, 0 },
  { PIECE_TITLE_DURATION,  SIZE_TITLE_INFO,     G_TITLE, 0 },
  { PIECE_TITLE_RATINGS,   SIZE_TITLE_INFO,     G_TITLE, 0 },
  { PIECE_TITLE_CAST,      SIZE_TITLE_CAST,     G_TITLE, 0 },
  { PIECE_TITLE_DETAILS,   SIZE_TITLE_SECTIONS, G_TITLE, 0 },
  { PIECE_EPCARD_SYNOPSIS, SIZE_TITLE_EPISODES, G_TITLE, episodes },
  { PIECE_TITLE_SEASONSUM, SIZE_TITLE_EPISODES, G_TITLE, episodes },
  { PIECE_EP_LABEL,        SIZE_TITLE_EPISODES, G_TITLE, episodes },
  { PIECE_EP_DURATION,     SIZE_TITLE_EPISODES, G_TITLE, episodes },
  { PIECE_EP_DATE,         SIZE_TITLE_EPISODES, G_TITLE, episodes },
  { PIECE_EP_UNAIRED,      SIZE_TITLE_EPISODES, G_TITLE, episodes },
  { PIECE_EP_WATCHED,      SIZE_TITLE_EPISODES, G_TITLE, episodes },
  { PIECE_EP_PROGRESS,     SIZE_TITLE_EPISODES, G_TITLE, episodes },
  { PIECE_TITLE_TRAILERS,  SIZE_TITLE_SECTIONS, G_TITLE, 0 },
  { PIECE_TITLE_RELATED,   SIZE_TITLE_SECTIONS, G_TITLE, 0 },
  { PIECE_TITLE_STUDIOS,   SIZE_TITLE_SECTIONS, G_TITLE, 0 },
  { PIECE_TITLE_COLLECTION,SIZE_TITLE_SECTIONS, G_TITLE, 0 },
  { PIECE_TITLE_QUOTES,    SIZE_TITLE_SECTIONS, G_TITLE, 0 },
  { PIECE_ACTOR_PHOTO,     SIZE_ACTOR,          G_TITLE, 0 },
  { PIECE_ACTOR_NAME,      SIZE_ACTOR,          G_TITLE, 0 },
  { PIECE_ACTOR_TITLE,     SIZE_ACTOR,          G_TITLE, 0 },
  { PIECE_SRC_SIZE,  SIZE_SOURCES, G_STREAMS, 0 },
  { PIECE_SRC_LANGS, SIZE_SOURCES, G_STREAMS, 0 },
  { PIECE_SRC_TABS,  SIZE_SOURCES, G_STREAMS, 0 },
  { PIECE_SRC_CACHE, SIZE_SOURCES, G_STREAMS, 0 },
  { PIECE_SRC_BEST,  SIZE_SOURCES, G_STREAMS, 0 },
  { PIECE_SRC_PACK,  SIZE_SOURCES, G_STREAMS, 0 },
  { PIECE_PLAYER_FORMAT, SIZE_PLAYER, G_PLAYER, 0 },
  { PIECE_PLAYER_CODEC,  SIZE_PLAYER, G_PLAYER, 0 },
  { PIECE_PLR_TITLE,    SIZE_PLAYER, G_PLAYER, 0 },
  { PIECE_PLR_EPLINE,   SIZE_PLAYER, G_PLAYER, 0 },
  { PIECE_PLR_TIME,     SIZE_PLAYER, G_PLAYER, 0 },
  { PIECE_PLR_BUFFER,   SIZE_PLAYER, G_PLAYER, 0 },
  { PIECE_PLR_CAPS,     SIZE_PLAYER, G_PLAYER, 0 },
  { PIECE_PLR_BTNLABEL, SIZE_PLAYER, G_PLAYER, 0 },
  { PIECE_PLR_SKIP,     SIZE_PLAYER, G_PLAYER, 0 },
  { PIECE_TRK_VOLUME,   SIZE_TRACKS, G_PLAYER, 0 },
  { PIECE_TRK_SPEED,    SIZE_TRACKS, G_PLAYER, 0 },
  { PIECE_TRK_FACE,     SIZE_TRACKS, G_PLAYER, 0 },
  { PIECE_TRK_COUNT,    SIZE_TRACKS, G_PLAYER, 0 },
  { PIECE_EPL_PROGRESS, SIZE_EPISODES, G_PLAYER, 0 },
  { PIECE_EPL_WATCHED,  SIZE_EPISODES, G_PLAYER, 0 },
  { PIECE_EPL_KICKER,   SIZE_EPISODES, G_PLAYER, 0 },
  { PIECE_EPL_PLAYING,  SIZE_EPISODES, G_PLAYER, 0 },
  { PIECE_EPL_TITLE,    SIZE_EPISODES, G_PLAYER, 0 },
  { PIECE_EPL_SEASONS,  SIZE_EPISODES, G_PLAYER, 0 },
  { PIECE_EPL_HINT,     SIZE_EPISODES, G_PLAYER, 0 },
  { PIECE_NESTE_ROLE,   SIZE_EPISODE_CAST, G_PLAYER, 0 },
  { PIECE_NX_CHIP,      SIZE_NEXT_EPISODE, G_PLAYER, 0 },
  { PIECE_NX_COUNTDOWN, SIZE_NEXT_EPISODE, G_PLAYER, 0 },
  { PIECE_NX_HINT,      SIZE_NEXT_EPISODE, G_PLAYER, 0 },
  { PIECE_TRACK_DETAIL,      SIZE_TRACKS,       G_PLAYER, 0 },
  { PIECE_EPISODES_DATE,     SIZE_EPISODES,     G_PLAYER, 0 },
  { PIECE_EPISODES_SYNOPSIS, SIZE_EPISODES,     G_PLAYER, 0 },
  { PIECE_EPISODES_COUNT,    SIZE_EPISODES,     G_PLAYER, 0 },
  { PIECE_NEXT_DATE,         SIZE_NEXT_EPISODE, G_PLAYER, 0 },
  { PIECE_NEXT_SYNOPSIS,     SIZE_NEXT_EPISODE, G_PLAYER, 0 },
  { PIECE_PAUSE_OVERLAY, SIZE_PAUSE_SCREEN, G_PAUSE, 0 },
  { PIECE_PAUSE_KICKER,  SIZE_PAUSE_SCREEN, G_PAUSE, pause },
  { PIECE_PAUSE_EPISODE, SIZE_PAUSE_SCREEN, G_PAUSE, pause },
  { PIECE_PAUSE_META,    SIZE_PAUSE_SCREEN, G_PAUSE, pause },
  { PIECE_PAUSE_BAR,     SIZE_PAUSE_SCREEN, G_PAUSE, pause },
  { PIECE_PAUSE_RATING,  SIZE_PAUSE_SCREEN, G_PAUSE, pause },
  { PIECE_MENU_META,      SIZE_POPUPS, G_MENUS, 0 },
  { PIECE_PROFILE_ACTION, SIZE_MENU,   G_MENUS, sidebar },
  { PIECE_CLOCK,          SIZE_CLOCK,  G_MENUS, 0 },
  { PIECE_CTX_GENRE,      SIZE_POPUPS, G_MENUS, 0 },
  { PIECE_CTX_RATING,     SIZE_POPUPS, G_MENUS, 0 },
  { PIECE_CTX_SYNOPSIS,   SIZE_POPUPS, G_MENUS, 0 },
  { PIECE_SIDE_HEADER,    SIZE_SIDE_PANELS, G_MENUS, 0 },
  { PIECE_MENU_NAME,      SIZE_MENU,   G_MENUS, sidebar },
  { PIECE_PILL_END,       SIZE_EPISODES, G_MENUS, 0 },
  { PIECE_PILL_SPEED,     SIZE_EPISODES, G_MENUS, 0 },
  { PIECE_WIN_LINE,       SIZE_WINDOW, G_MENUS, 0 },
  { PIECE_WIN_REMAIN,     SIZE_WINDOW, G_MENUS, 0 },
  { PIECE_WIN_BAR,        SIZE_WINDOW, G_MENUS, 0 },
  { PIECE_LIB_NAMES,      SIZE_LIBCLEAN, G_LIBRARY, 0 },
  { PIECE_LIB_COUNT,      SIZE_LIBCLEAN, G_LIBRARY, 0 },
  { PIECE_LIB_HINT,       SIZE_LIBCLEAN, G_LIBRARY, 0 },
};
#define N (int)(sizeof STEPS / sizeof *STEPS)

static int shown, choice, step = -1, scope;   // step -1 = the first screen
static Uint32 okSince;
static int okHeld;

static int offered(int i, int g) { return (g == G_ALL || STEPS[i].group == g) && (!STEPS[i].on || STEPS[i].on()); }
static int next(int from, int d, int g) {
  for (int i = from + d; i >= 0 && i < N; i += d) if (offered(i, g)) return i;
  return -1;
}
static int menu(int g[G_COUNT]) {
  int n = 0;
  for (int i = 0; i < G_COUNT; i++) if (next(-1, 1, i) >= 0) g[n++] = i;
  return n;
}

int removeguide_open_now(void) { return shown; }

// Test hooks (tests/ and the picture walk): how many steps there are, the piece of
// the step on screen (-1 on the first screen), and whether it is the last one.
int removeguide_steps(void) { return N; }
int removeguide_piece_now(void) { return step < 0 ? -1 : (int)STEPS[step].id; }
int removeguide_step_offered(int i) { return i >= 0 && i < N && offered(i, G_ALL); }
int removeguide_step_piece(int i) { return i >= 0 && i < N ? (int)STEPS[i].id : -1; }

static void show(void) {
  sizeguide_show(step < 0 ? SIZE_NONE : STEPS[step].look);
  sizeguide_peca(step < 0 ? -1 : (int)STEPS[step].id);
}

void removeguide_open(void) { sizeguide_open(); shown = 1; step = -1; choice = 0; okHeld = 0; show(); }

int removeguide_has(int group) { return next(-1, 1, group) >= 0; }
void removeguide_open_group(int group) {
  removeguide_open();
  scope = group; step = next(-1, 1, group); show();
}

static void close_guide(void) { shown = 0; sizeguide_close(); }

static void forward(void) {
  if (step < 0) {
    int g[G_COUNT];
    menu(g);
    scope = g[choice]; step = next(-1, 1, scope);
  } else {
    step = next(step, 1, scope);   // past the last one: back to the first screen
  }
  show();
}

static void back(void) {
  if (step < 0) { close_guide(); return; }
  step = next(step, -1, scope);
  show();
}

void removeguide_event(const SDL_Event *e) {
  SDL_Keycode k;
  if (!e || (e->type != SDL_KEYDOWN && e->type != SDL_KEYUP)) return;
  k = e->key.keysym.sym;
  if (k == SDLK_RETURN || k == SDLK_KP_ENTER) {
    if (e->type == SDL_KEYDOWN) { if (!okHeld) { okHeld = 1; okSince = SDL_GetTicks(); } return; }
    if (!okHeld) return;   // the release of the press that opened the guide
    okHeld = 0;
    if (SDL_GetTicks() - okSince >= NV_HOLD_MS) close_guide(); else forward();
    return;
  }
  if (e->type != SDL_KEYDOWN) return;
  if (k == SDLK_ESCAPE || k == SDLK_AC_BACK || k == SDLK_BACKSPACE || k == SDLK_DELETE) back();
  else if (step < 0) {
    int g[G_COUNT], n = menu(g);
    if (k == SDLK_UP && choice > 0) choice--;
    if (k == SDLK_DOWN && choice < n - 1) choice++;
    if (k == SDLK_LEFT) ajustes_bolha_passo(-1);
    if (k == SDLK_RIGHT) ajustes_bolha_passo(1);
  } else if (k == SDLK_UP || k == SDLK_DOWN) piece_set(STEPS[step].id, !piece_on(STEPS[step].id));
}

static void line(TxtEstilo style, const char *s, int grey, float x, float y, float w) {
  txt_desenhar_alpha(txt_linha_corta(style, s, grey, grey, grey, 255, w), x, y, 1.0f);
}

// Home, title page, player and menus have their content at the bottom.
static int cardTop(void) {
  return step >= 0 && (STEPS[step].group == G_HOME || STEPS[step].group == G_TITLE || STEPS[step].group == G_PAUSE ||
                       STEPS[step].look == SIZE_PLAYER || STEPS[step].look == SIZE_NEXT_EPISODE || STEPS[step].look == SIZE_POPUPS || STEPS[step].look == SIZE_LIBCLEAN);
}
int removeguide_card_top(void) { return cardTop(); }

void removeguide_card(void) {
  int g[G_COUNT], n = menu(g);
  float w = 680.0f, h = step < 0 ? 164.0f + n * 52.0f : 190.0f;
  int top = cardTop();
  char b[200], titulo[200] = "";
  if (step >= 0) {   // the card grows to the whole title
    int pos = 0, total = 0;
    for (int i = 0; i < N; i++) if (offered(i, scope)) { total++; pos += i <= step; }
    snprintf(titulo, sizeof titulo, "%d / %d · %s", pos, total, i18n(piece_name(STEPS[step].id)));
    w = guia_cartao_larg(w, TXT_PAINEL_TITULO, titulo);
  }
  float x = top ? NV_TELA_BASE_W - w - 32.0f : fminf(430.0f, NV_TELA_BASE_W - w - 32.0f), y = top ? 32.0f : NV_TELA_BASE_H - h - 32.0f, ty = y + 24.0f;
  ajustes_ui_ilha((GfxRect){ x, y, w, h }, 28.0f, 1);
  if (step < 0) {
    line(TXT_PAINEL_TITULO, i18n("Guia de elementos"), 245, x + 32, ty, w - 64);
    for (int i = 0; i < n; i++) {
      float ry = y + 92.0f + i * 52.0f;
      if (i == choice) plrui_linha_foco((GfxRect){ x + 16, ry, w - 32, 48 }, 16.0f, 1.0f);
      line(TXT_PAINEL_ITEM, i18n(GROUPS[g[i]]), 235, x + 32, ry + 10, w - 64);
    }
    snprintf(b, sizeof b, "‹ ›  %s: %s", i18n("Transparência das bolhas"), ajustes_bolha_texto());
    line(TXT_PG_FIM, b, 190, x + 32, y + h - 44.0f, w - 64);
    return;
  }
  { PieceId id = STEPS[step].id;
    line(TXT_PAINEL_TITULO, titulo, 245, x + 32, ty, w - 64);
    line(TXT_PAINEL_ITEM, i18n(piece_on(id) ? "Mostrando" : "Escondido"), 235, x + 32, ty + 56, w - 64);
    line(TXT_PG_FIM, i18n("OK longo termina"), 150, x + 32, ty + 108, w - 64);
    guiaok_barra(x + 32, ty + 140, w - 64, okHeld, okSince);
  }
}
