// What the layout guide knows about the elements guide's pieces: which pieces exist on which sample screen
// and whether the user's layout holds them (the classes below). The walk itself is the layout guide.
#include "removeguide.h"
#include "sizeguide.h"
#include "pieces.h"
#include "guiafatos.h"
#include "sizes.h"
#include "ajustes.h"
#include "fileiras.h"
#include "idioma.h"
#include "layout.h"

enum { G_ALL = REMOVE_ALL, G_HOME = REMOVE_HOME, G_GALLERY = REMOVE_GALLERY, G_SEARCH = REMOVE_SEARCH, G_TITLE = REMOVE_TITLE,
       G_STREAMS = REMOVE_STREAMS, G_PLAYER = REMOVE_PLAYER, G_PAUSE = REMOVE_PAUSE, G_MENUS = REMOVE_MENUS, G_LIBRARY = REMOVE_LIBRARY, G_COUNT = REMOVE_COUNT };

// ---- Elements are classes. Each class says what must exist for its pieces to be worth offering; a derived class
// asks its base first. Relevance reads GuideFacts (what the user's layout and rows really hold), so the guide
// never offers a Top 10 number to someone with no Top 10 row. A piece that is hidden still counts as present: it
// can be shown again. Settings and layout rules apply in the sample world too; content rules do not (`tudo`).
//   Element .................. always there (title page, player, search, menus)
//     HomeView ............... the Home (view 0) or the Gallery tab (view 1) exists
//       Rows ................. at least one row is in that view
//         Continue ........... + the Continue watching row is on and in that view
//         Top10 / Ai / SeeAll  + such a row exists in that view
//       Hero ................. Home only, banner on
//     TitleEpisodes ......... layouts that draw episode cards
//     SideMenu / PauseScreen  those switches are on
typedef struct ElemClass {
  const struct ElemClass *base;
  int (*here)(const GuideFacts *f, int view);   // this class' own condition
} ElemClass;
static int yes(const GuideFacts *f, int v) { (void)f; (void)v; return 1; }
static int viewOn(const GuideFacts *f, int v) { return v == 0 || f->gallery; }
static int hasRows(const GuideFacts *f, int v) { return f->tudo || f->rows[v] > 0; }
static int hasContinue(const GuideFacts *f, int v) { return f->cw && (f->tudo || f->continuar[v]); }
static int hasTop10(const GuideFacts *f, int v) { return f->tudo || f->top10[v]; }
static int hasAi(const GuideFacts *f, int v) { return f->tudo || f->ai[v]; }
static int hasSeeAll(const GuideFacts *f, int v) { return f->tudo || f->verTudo[v]; }
static int hasHero(const GuideFacts *f, int v) { return v == 0 && f->hero; }
static int hasEpisodes(const GuideFacts *f, int v) { (void)v; return f->layout == HOME_LAYOUT_MODERNA || f->layout == HOME_LAYOUT_DINAMICA; }
static int hasSide(const GuideFacts *f, int v) { (void)v; return f->sidebar; }
static int hasPause(const GuideFacts *f, int v) { (void)v; return f->pause; }
static const ElemClass C_Element = { 0, yes };
static const ElemClass C_HomeView = { &C_Element, viewOn };
static const ElemClass C_Rows = { &C_HomeView, hasRows };
static const ElemClass C_Continue = { &C_Rows, hasContinue };
static const ElemClass C_Top10 = { &C_Rows, hasTop10 };
static const ElemClass C_Ai = { &C_Rows, hasAi };
static const ElemClass C_SeeAll = { &C_Rows, hasSeeAll };
static const ElemClass C_Hero = { &C_HomeView, hasHero };
static const ElemClass C_TitleEpisodes = { &C_Element, hasEpisodes };
static const ElemClass C_SideMenu = { &C_Element, hasSide };
static const ElemClass C_PauseScreen = { &C_Element, hasPause };
static int present(const ElemClass *c, const GuideFacts *f, int view) {
  for (; c; c = c->base) if (!c->here(f, view)) return 0;
  return 1;
}

// look: the size-guide element whose sample screen shows the piece. A step with a Gallery `lookGal` also exists
// in the Gallery scope; `twin` is the Gallery's own copy of the setting: one step flips both (no twin: one shared setting).
typedef struct { PieceId id; SizeId look; int group; const ElemClass *cls; int twin; SizeId lookGal; } Step;
static const Step STEPS[] = {
  { PIECE_HOME_HEADINGS, SIZE_HOME_HEADINGS, G_HOME, &C_Rows, PIECE_GAL_HEADINGS, SIZE_GALLERY_HEADINGS },
  { PIECE_HOME_TYPE, SIZE_HOME_HEADINGS, G_HOME, &C_Rows, -1, 0 },
  { PIECE_POSITION, SIZE_HOME_HEADINGS, G_HOME, &C_Rows, PIECE_POSITION_GAL, SIZE_GALLERY_HEADINGS },
  { PIECE_CARD_NAMES, SIZE_HOME_CARD_TEXT, G_HOME, &C_Rows, -1, SIZE_GALLERY_CARD_TEXT },
  { PIECE_HOME_RATINGS, SIZE_HOME_CONTINUE, G_HOME, &C_Rows, PIECE_GAL_RATINGS, SIZE_GALLERY_POSTERS },
  { PIECE_CW_BADGE, SIZE_HOME_CONTINUE, G_HOME, &C_Continue, PIECE_CW_BADGE_GAL, SIZE_GALLERY_POSTERS },
  { PIECE_CW_EPISODE, SIZE_HOME_CONTINUE, G_HOME, &C_Continue, PIECE_CW_EPISODE_GAL, SIZE_GALLERY_POSTERS },
  { PIECE_CW_NUMBER, SIZE_HOME_CONTINUE, G_HOME, &C_Continue, PIECE_CW_NUMBER_GAL, SIZE_GALLERY_POSTERS },
  { PIECE_CW_BAR, SIZE_HOME_CONTINUE, G_HOME, &C_Continue, PIECE_CW_BAR_GAL, SIZE_GALLERY_POSTERS },
  { PIECE_HERO_LOGO, SIZE_HOME_SYNOPSIS, G_HOME, &C_Hero, -1, 0 },
  { PIECE_HERO_STATUS, SIZE_HOME_SYNOPSIS, G_HOME, &C_Hero, -1, 0 },
  { PIECE_HERO_GENRE, SIZE_HOME_SYNOPSIS, G_HOME, &C_Hero, -1, 0 },
  { PIECE_HERO_YEAR, SIZE_HOME_SYNOPSIS, G_HOME, &C_Hero, -1, 0 },
  { PIECE_HERO_DURATION, SIZE_HOME_SYNOPSIS, G_HOME, &C_Hero, -1, 0 },
  { PIECE_HERO_RATING, SIZE_HOME_SYNOPSIS, G_HOME, &C_Hero, -1, 0 },
  { PIECE_HERO_SYNOPSIS, SIZE_HOME_SYNOPSIS, G_HOME, &C_Hero, -1, 0 },
  { PIECE_HERO_DOTS, SIZE_HOME_SYNOPSIS, G_HOME, &C_Hero, -1, 0 },
  { PIECE_HOME_AI, SIZE_HOME_HEADINGS, G_HOME, &C_Ai, -1, 0 },
  { PIECE_HOME_SEEALL, SIZE_HOME_HEADINGS, G_HOME, &C_SeeAll, -1, 0 },
  { PIECE_HOME_TOP10, SIZE_HOME_CARD_TEXT, G_HOME, &C_Top10, -1, 0 },
  { PIECE_WATCHED_BADGE, SIZE_HOME_CARD_TEXT, G_HOME, &C_Rows, -1, 0 },
  { PIECE_SEARCH_HEADINGS, SIZE_SEARCH, G_SEARCH, &C_Element, -1, 0 },
  { PIECE_SEARCH_ORIGIN, SIZE_SEARCH, G_SEARCH, &C_Element, -1, 0 },
  { PIECE_SEARCH_TITLE, SIZE_SEARCH_CARD_TEXT, G_SEARCH, &C_Element, -1, 0 },
  { PIECE_SEARCH_MIC, SIZE_SEARCH_KEYS, G_SEARCH, &C_Element, -1, 0 },
  { PIECE_SEARCH_PLACEHOLDER, SIZE_SEARCH_KEYS, G_SEARCH, &C_Element, -1, 0 },
  { PIECE_SEARCH_EMPTY, SIZE_SEARCH_KEYS, G_SEARCH, &C_Element, -1, 0 },
  { PIECE_TITLE_LOGO, SIZE_TITLE_LOGO, G_TITLE, &C_Element, -1, 0 },
  { PIECE_TITLE_SYNOPSIS, SIZE_TITLE_SYNOPSIS, G_TITLE, &C_Element, -1, 0 },
  { PIECE_TITLE_GENRE, SIZE_TITLE_INFO, G_TITLE, &C_Element, -1, 0 },
  { PIECE_TITLE_YEAR, SIZE_TITLE_INFO, G_TITLE, &C_Element, -1, 0 },
  { PIECE_TITLE_DURATION, SIZE_TITLE_INFO, G_TITLE, &C_Element, -1, 0 },
  { PIECE_TITLE_RATINGS, SIZE_TITLE_INFO, G_TITLE, &C_Element, -1, 0 },
  { PIECE_TITLE_CAST, SIZE_TITLE_CAST, G_TITLE, &C_Element, -1, 0 },
  { PIECE_PREVIEW_LOGO, SIZE_PREVIEW_LOGO, G_TITLE, &C_Element, -1, 0 },
  { PIECE_PREVIEW_SYNOPSIS, SIZE_PREVIEW_SYNOPSIS, G_TITLE, &C_Element, -1, 0 },
  { PIECE_PREVIEW_GENRE, SIZE_PREVIEW_INFO, G_TITLE, &C_Element, -1, 0 },
  { PIECE_PREVIEW_YEAR, SIZE_PREVIEW_INFO, G_TITLE, &C_Element, -1, 0 },
  { PIECE_PREVIEW_DURATION, SIZE_PREVIEW_INFO, G_TITLE, &C_Element, -1, 0 },
  { PIECE_PREVIEW_RATINGS, SIZE_PREVIEW_INFO, G_TITLE, &C_Element, -1, 0 },
  { PIECE_TITLE_DETAILS, SIZE_TITLE_SECTIONS, G_TITLE, &C_Element, -1, 0 },
  { PIECE_EPCARD_SYNOPSIS, SIZE_TITLE_EPISODES, G_TITLE, &C_TitleEpisodes, -1, 0 },
  { PIECE_TITLE_SEASONSUM, SIZE_TITLE_EPISODES, G_TITLE, &C_TitleEpisodes, -1, 0 },
  { PIECE_TITLE_CHART, SIZE_TITLE_SEASONS, G_TITLE, &C_Element, -1, 0 },
  { PIECE_EP_LABEL, SIZE_TITLE_EPISODES, G_TITLE, &C_TitleEpisodes, -1, 0 },
  { PIECE_EP_DURATION, SIZE_TITLE_EPISODES, G_TITLE, &C_TitleEpisodes, -1, 0 },
  { PIECE_EP_DATE, SIZE_TITLE_EPISODES, G_TITLE, &C_TitleEpisodes, -1, 0 },
  { PIECE_EP_UNAIRED, SIZE_TITLE_EPISODES, G_TITLE, &C_TitleEpisodes, -1, 0 },
  { PIECE_EP_WATCHED, SIZE_TITLE_EPISODES, G_TITLE, &C_TitleEpisodes, -1, 0 },
  { PIECE_EP_PROGRESS, SIZE_TITLE_EPISODES, G_TITLE, &C_TitleEpisodes, -1, 0 },
  { PIECE_TITLE_TRAILERS, SIZE_TITLE_SECTIONS, G_TITLE, &C_Element, -1, 0 },
  { PIECE_TITLE_RELATED, SIZE_TITLE_SECTIONS, G_TITLE, &C_Element, -1, 0 },
  { PIECE_TITLE_STUDIOS, SIZE_TITLE_SECTIONS, G_TITLE, &C_Element, -1, 0 },
  { PIECE_TITLE_COLLECTION, SIZE_TITLE_SECTIONS, G_TITLE, &C_Element, -1, 0 },
  { PIECE_TITLE_QUOTES, SIZE_TITLE_SECTIONS, G_TITLE, &C_Element, -1, 0 },
  { PIECE_TITLE_FACTS, SIZE_TITLE_SECTIONS, G_TITLE, &C_Element, -1, 0 },
  { PIECE_ACTOR_PHOTO, SIZE_ACTOR, G_TITLE, &C_Element, -1, 0 },
  { PIECE_ACTOR_NAME, SIZE_ACTOR, G_TITLE, &C_Element, -1, 0 },
  { PIECE_ACTOR_TITLE, SIZE_ACTOR, G_TITLE, &C_Element, -1, 0 },
  { PIECE_SRC_SIZE, SIZE_SOURCES, G_STREAMS, &C_Element, -1, 0 },
  { PIECE_SRC_LANGS, SIZE_SOURCES, G_STREAMS, &C_Element, -1, 0 },
  { PIECE_SRC_TABS, SIZE_SOURCES, G_STREAMS, &C_Element, -1, 0 },
  { PIECE_SRC_CACHE, SIZE_SOURCES, G_STREAMS, &C_Element, -1, 0 },
  { PIECE_SRC_PACK, SIZE_SOURCES, G_STREAMS, &C_Element, -1, 0 },
  { PIECE_PLAYER_FORMAT, SIZE_PLAYER, G_PLAYER, &C_Element, -1, 0 },
  { PIECE_PLAYER_CODEC, SIZE_PLAYER, G_PLAYER, &C_Element, -1, 0 },
  { PIECE_PLR_TITLE, SIZE_PLAYER, G_PLAYER, &C_Element, -1, 0 },
  { PIECE_PLR_EPLINE, SIZE_PLAYER, G_PLAYER, &C_Element, -1, 0 },
  { PIECE_PLR_TIME, SIZE_PLAYER, G_PLAYER, &C_Element, -1, 0 },
  { PIECE_PLR_BUFFER, SIZE_PLAYER, G_PLAYER, &C_Element, -1, 0 },
  { PIECE_PLR_CAPS, SIZE_PLAYER, G_PLAYER, &C_Element, -1, 0 },
  { PIECE_PLR_BTNLABEL, SIZE_PLAYER, G_PLAYER, &C_Element, -1, 0 },
  { PIECE_PLR_SKIP, SIZE_PLAYER, G_PLAYER, &C_Element, -1, 0 },
  { PIECE_TRK_VOLUME, SIZE_TRACKS, G_PLAYER, &C_Element, -1, 0 },
  { PIECE_TRK_SPEED, SIZE_TRACKS, G_PLAYER, &C_Element, -1, 0 },
  { PIECE_TRK_FACE, SIZE_TRACKS, G_PLAYER, &C_Element, -1, 0 },
  { PIECE_TRK_COUNT, SIZE_TRACKS, G_PLAYER, &C_Element, -1, 0 },
  { PIECE_EPL_PROGRESS, SIZE_EPISODES, G_PLAYER, &C_Element, -1, 0 },
  { PIECE_EPL_WATCHED, SIZE_EPISODES, G_PLAYER, &C_Element, -1, 0 },
  { PIECE_EPL_KICKER, SIZE_EPISODES, G_PLAYER, &C_Element, -1, 0 },
  { PIECE_EPL_PLAYING, SIZE_EPISODES, G_PLAYER, &C_Element, -1, 0 },
  { PIECE_EPL_TITLE, SIZE_EPISODES, G_PLAYER, &C_Element, -1, 0 },
  { PIECE_EPL_SEASONS, SIZE_EPISODES, G_PLAYER, &C_Element, -1, 0 },
  { PIECE_EPL_HINT, SIZE_EPISODES, G_PLAYER, &C_Element, -1, 0 },
  { PIECE_NX_CHIP, SIZE_NEXT_EPISODE, G_PLAYER, &C_Element, -1, 0 },
  { PIECE_NX_COUNTDOWN, SIZE_NEXT_EPISODE, G_PLAYER, &C_Element, -1, 0 },
  { PIECE_NX_HINT, SIZE_NEXT_EPISODE, G_PLAYER, &C_Element, -1, 0 },
  { PIECE_TRACK_DETAIL, SIZE_TRACKS, G_PLAYER, &C_Element, -1, 0 },
  { PIECE_EPISODES_DATE, SIZE_EPISODES, G_PLAYER, &C_Element, -1, 0 },
  { PIECE_EPISODES_SYNOPSIS, SIZE_EPISODES, G_PLAYER, &C_Element, -1, 0 },
  { PIECE_EPISODES_COUNT, SIZE_EPISODES, G_PLAYER, &C_Element, -1, 0 },
  { PIECE_NEXT_DATE, SIZE_NEXT_EPISODE, G_PLAYER, &C_Element, -1, 0 },
  { PIECE_NEXT_SYNOPSIS, SIZE_NEXT_EPISODE, G_PLAYER, &C_Element, -1, 0 },
  { PIECE_PAUSE_OVERLAY, SIZE_PAUSE_SCREEN, G_PAUSE, &C_Element, -1, 0 },
  { PIECE_PAUSE_KICKER, SIZE_PAUSE_SCREEN, G_PAUSE, &C_PauseScreen, -1, 0 },
  { PIECE_PAUSE_EPISODE, SIZE_PAUSE_SCREEN, G_PAUSE, &C_PauseScreen, -1, 0 },
  { PIECE_PAUSE_META, SIZE_PAUSE_SCREEN, G_PAUSE, &C_PauseScreen, -1, 0 },
  { PIECE_PAUSE_BAR, SIZE_PAUSE_SCREEN, G_PAUSE, &C_PauseScreen, -1, 0 },
  { PIECE_PAUSE_RATING, SIZE_PAUSE_SCREEN, G_PAUSE, &C_PauseScreen, -1, 0 },
  { PIECE_PROFILE_ACTION, SIZE_MENU, G_MENUS, &C_SideMenu, -1, 0 },
  { PIECE_CLOCK, SIZE_CLOCK, G_MENUS, &C_Element, -1, 0 },
  { PIECE_MENU_NAME, SIZE_MENU, G_MENUS, &C_SideMenu, -1, 0 },
  { PIECE_PILL_END, SIZE_EPISODES, G_MENUS, &C_Element, -1, 0 },
  { PIECE_PILL_SPEED, SIZE_EPISODES, G_MENUS, &C_Element, -1, 0 },
  { PIECE_WIN_LINE, SIZE_WINDOW, G_MENUS, &C_Element, -1, 0 },
  { PIECE_WIN_REMAIN, SIZE_WINDOW, G_MENUS, &C_Element, -1, 0 },
  { PIECE_WIN_BAR, SIZE_WINDOW, G_MENUS, &C_Element, -1, 0 },
  { PIECE_LIB_NAMES, SIZE_LIBCLEAN, G_LIBRARY, &C_Element, -1, 0 },
  { PIECE_LIB_COUNT, SIZE_LIBCLEAN, G_LIBRARY, &C_Element, -1, 0 },
  { PIECE_LIB_HINT, SIZE_LIBCLEAN, G_LIBRARY, &C_Element, -1, 0 },
  { PIECE_COL_POSTER, SIZE_COLLECTION, G_MENUS, &C_Element, -1, 0 },
  { PIECE_COL_LOGO, SIZE_COLLECTION, G_MENUS, &C_Element, -1, 0 },
  { PIECE_COL_YEAR, SIZE_COLLECTION, G_MENUS, &C_Element, -1, 0 },
  { PIECE_COL_GENRE, SIZE_COLLECTION, G_MENUS, &C_Element, -1, 0 },
  { PIECE_COL_RATING, SIZE_COLLECTION, G_MENUS, &C_Element, -1, 0 },
  { PIECE_COL_SYNOPSIS, SIZE_COLLECTION, G_MENUS, &C_Element, -1, 0 },
  { PIECE_COL_DIRECTOR, SIZE_COLLECTION, G_MENUS, &C_Element, -1, 0 },
  { PIECE_COL_CAST, SIZE_COLLECTION, G_MENUS, &C_Element, -1, 0 },
};
#define N (int)(sizeof STEPS / sizeof *STEPS)

static int embedded;
void removeguide_embed(int on) { embedded = on; }
int removeguide_open_now(void) { return embedded; }   // the sample screens show the made-up content the pieces need

// What the user's layout and rows hold, read on every question (the layout guide changes it while it is open).
static GuideFacts F;
static int factsFixed, factsTudo;
static void readFacts(void) {
  if (factsFixed) return;
  guiafatos_ler(&F);
  F.tudo = factsTudo;
}
void removeguide_fatos(const GuideFacts *f) { factsFixed = f != NULL; if (f) F = *f; }
void removeguide_todos(int on) { factsTudo = on; }

static int inScope(const Step *s, int g) { return g == G_ALL || s->group == g || (s->lookGal && g == G_GALLERY); }
// In a group the step is judged in that group's view; in "Tudo" it counts once, if either view has it.
static int offered(int i, int g) {
  const Step *s = &STEPS[i];
  if (!inScope(s, g)) return 0;
  if (g == G_GALLERY) return present(s->cls, &F, 1);
  return present(s->cls, &F, 0) || (g == G_ALL && s->lookGal && present(s->cls, &F, 1));
}
// In "Tudo" a piece that only the Gallery view has is shown on the Gallery's sample, not on the Home's.
static SizeId lookIn(const Step *s, int g) {
  int gal = g == G_GALLERY || (g == G_ALL && s->lookGal && !present(s->cls, &F, 0) && present(s->cls, &F, 1));
  return gal && s->lookGal ? s->lookGal : s->look;
}

// Tests and the picture walk: how many steps there are and what each one says.
int removeguide_steps(void) { return N; }
int removeguide_step_offered(int i) { readFacts(); return i >= 0 && i < N && offered(i, G_ALL); }
int removeguide_step_offered_in(int i, int g) { readFacts(); return i >= 0 && i < N && offered(i, g); }
int removeguide_step_look_in(int i, int g) { readFacts(); return i >= 0 && i < N ? (int)lookIn(&STEPS[i], g) : -1; }
int removeguide_step_twin(int i) { return i >= 0 && i < N ? STEPS[i].twin : -1; }
int removeguide_step_piece(int i) { return i >= 0 && i < N ? (int)STEPS[i].id : -1; }

// For the layout guide: is the piece (Home-side id) worth listing in that view, which id does that view edit, and
// which size-guide sample screen shows it.
static int stepOf(int id) { for (int i = 0; i < N; i++) if (STEPS[i].id == id) return i; return -1; }
int removeguide_piece_offered(int id, int gallery) {
  int i = stepOf(id);
  readFacts();
  if (i < 0) return 0;
  return gallery ? STEPS[i].lookGal && present(STEPS[i].cls, &F, 1) : present(STEPS[i].cls, &F, 0);
}
int removeguide_piece_for(int id, int gallery) { int i = stepOf(id); return gallery && i >= 0 && STEPS[i].twin >= 0 ? STEPS[i].twin : id; }
int removeguide_piece_look(int id) { int i = stepOf(id); return i >= 0 ? (int)STEPS[i].look : 0; }
