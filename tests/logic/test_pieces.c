// The removal guide's pieces (pieces.h): a choice survives a restart, a newer
// build's lines are kept, and a piece with a setting flips that setting.
#define SDL_MAIN_HANDLED   // a plain main, also on Windows
#include "pieces.h"
#include "ajustes.h"
#include "removeguide.h"
#include "sizeguide.h"
#include "guiafatos.h"
#include "fileiras.h"
#include "t.h"
#include <stdio.h>
#include <string.h>

static void put(const char *text) {
  FILE *f = fopen("build/test/hidden.txt", "w");
  fputs(text, f);
  fclose(f);
}

static void a_hidden_piece_survives_a_restart_and_unknown_lines_are_kept(void) {
  char b[256] = {0};
  put("from_a_newer_build 0\n");
  pieces_load("build/test");
  CHECK_EQ(piece_on(PIECE_TITLE_CAST), 1);
  piece_set(PIECE_TITLE_CAST, 0);
  pieces_load("build/test");
  CHECK_EQ(piece_on(PIECE_TITLE_CAST), 0);
  { FILE *f = fopen("build/test/hidden.txt", "r");
    if (f) { fread(b, 1, sizeof b - 1, f); fclose(f); } }
  CHECK(strstr(b, "from_a_newer_build") != NULL);
  piece_set(PIECE_TITLE_CAST, 1);
  pieces_load("build/test");
  CHECK_EQ(piece_on(PIECE_TITLE_CAST), 1);
}

static void a_piece_with_a_setting_flips_that_setting(void) {
  remove("build/test/ajustes.txt");
  ajustes_dir("build/test");
  piece_set(PIECE_HERO_GENRE, 1);   // a fresh install may start it hidden
  CHECK_EQ(ajustes_hero_genero(), 1);
  piece_set(PIECE_HERO_GENRE, 0);
  CHECK_EQ(ajustes_hero_genero(), 0);
  piece_set(PIECE_HERO_GENRE, 1);
  CHECK_EQ(ajustes_hero_genero(), 1);
  piece_set(PIECE_PLAYER_FORMAT, 0);
  piece_set(PIECE_PLAYER_FORMAT, 1);
  CHECK_EQ(ajustes_plr_formato() != 4, 1);
  CHECK_EQ(ajustes_piece_define("plrFormatoLocal", 0), 1);   // the "text" style
  piece_set(PIECE_PLAYER_FORMAT, 0);
  pieces_load("build/test");
  piece_set(PIECE_PLAYER_FORMAT, 1);
  CHECK_EQ(ajustes_plr_formato(), 0);
}

// PIECE_TITLE_NOTES: dead, the Notes section left the title page on 2026-10-26 (detail.c secaoN).
// PIECE_TITLE_FACTS: dead, the Wikidata production facts were removed on 2026-12-22 (pieces.c piece_on).
// PIECE_PAUSE_KICKER: dead, "You're watching" left the pause screen on 2026-12-22 (pausao.c).
// Every piece is offered by a step of the removal guide, except these: their screens
// cannot be put in the size guide's sample (they need a live stream, live data or a
// moment of the player), so a switch there could not be seen working.
static const int NOT_OFFERED[] = {
  PIECE_TITLE_NOTES, PIECE_TITLE_FACTS, PIECE_PAUSE_KICKER, PIECE_HOME_CUTNOTE, PIECE_MENU_META, PIECE_CTX_GENRE, PIECE_CTX_RATING, PIECE_CTX_SYNOPSIS,   // the context menu is options only
  PIECE_TITLE_AUDIENCE, PIECE_TITLE_COMMENTS, PIECE_EP_REMAINING,
  PIECE_SRC_SEEDS, PIECE_TRK_HINTS, PIECE_PLR_SEEKR, PIECE_OPEN_EPISODE, PIECE_OPEN_ADDON, PIECE_OPEN_WAIT, PIECE_SIDE_HEADER, PIECE_NESTE_ROLE,
};
static int listed(int id) {
  for (unsigned i = 0; i < sizeof NOT_OFFERED / sizeof *NOT_OFFERED; i++) if (NOT_OFFERED[i] == id) return 1;
  return 0;
}

static void every_piece_has_a_step_or_is_listed_as_not_offered(void) {
  for (int p = 0; p < PIECE_COUNT; p++) {
    int steps = 0;
    for (int i = 0; i < removeguide_steps(); i++) steps += removeguide_step_piece(i) == p || removeguide_step_twin(i) == p;
    if (!steps && !listed(p)) printf("  piece %d (%s) has no step\n", p, piece_key((PieceId)p));
    if (steps && listed(p)) printf("  piece %d (%s) has a step but is listed as not offered\n", p, piece_key((PieceId)p));
    CHECK_EQ(steps > 0, !listed(p));
  }
}

static void keys_are_unique_and_every_piece_has_a_name(void) {
  for (int a = 0; a < PIECE_COUNT; a++) {
    CHECK(piece_name((PieceId)a)[0] != 0);
    CHECK(piece_key((PieceId)a)[0] != 0);
    for (int b = a + 1; b < PIECE_COUNT; b++) CHECK(strcmp(piece_key((PieceId)a), piece_key((PieceId)b)) != 0);
  }
}

static void the_new_pieces_that_have_a_setting_flip_it(void) {
  remove("build/test/ajustes.txt");
  ajustes_dir("build/test");
  piece_set(PIECE_WATCHED_BADGE, 1);
  CHECK_EQ(ajustes_selo_visto(), 1);
  piece_set(PIECE_WATCHED_BADGE, 0);
  CHECK_EQ(ajustes_selo_visto(), 0);
  piece_set(PIECE_WATCHED_BADGE, 1);
  CHECK_EQ(ajustes_selo_visto(), 1);
  piece_set(PIECE_SEARCH_ORIGIN, 1); CHECK_EQ(ajustes_busca_origem(), 1);
  piece_set(PIECE_SEARCH_ORIGIN, 0); CHECK_EQ(ajustes_busca_origem(), 0);
  piece_set(PIECE_PAUSE_RATING, 1);  CHECK_EQ(ajustes_pausa_notas(), 1);
  piece_set(PIECE_PAUSE_RATING, 0);  CHECK_EQ(ajustes_pausa_notas(), 0);
  piece_set(PIECE_SEARCH_MIC, 0);    CHECK_EQ(ajustes_mic_busca(), 2);
  piece_set(PIECE_SEARCH_MIC, 1);    CHECK(ajustes_mic_busca() != 2);
}

// ---- What the guide offers follows what the user's layout and rows hold (guiafatos.h).
static int step_of(int piece) {
  for (int i = 0; i < removeguide_steps(); i++) if (removeguide_step_piece(i) == piece) return i;
  return -1;
}
static int offered_in(int piece, int group) { return removeguide_step_offered_in(step_of(piece), group); }
enum { GRP_ALL = 0, GRP_HOME = 1, GRP_GALLERY = 2 };
static GuideFacts base_facts(void) {
  GuideFacts f = {0};
  f.layout = 0; f.hero = 1; f.cw = 1; f.sidebar = 1; f.pause = 1;
  f.rows[0] = 3;
  return f;
}

static void a_top10_ai_and_see_all_are_offered_only_when_such_a_row_exists(void) {
  GuideFacts f = base_facts();
  removeguide_fatos(&f);
  CHECK_EQ(offered_in(PIECE_HOME_HEADINGS, GRP_ALL), 1);
  CHECK_EQ(offered_in(PIECE_HOME_TOP10, GRP_ALL), 0);
  CHECK_EQ(offered_in(PIECE_HOME_AI, GRP_ALL), 0);
  CHECK_EQ(offered_in(PIECE_HOME_SEEALL, GRP_ALL), 0);
  f.top10[0] = 1; f.ai[0] = 1; f.verTudo[0] = 1;
  removeguide_fatos(&f);
  CHECK_EQ(offered_in(PIECE_HOME_TOP10, GRP_ALL), 1);
  CHECK_EQ(offered_in(PIECE_HOME_AI, GRP_ALL), 1);
  CHECK_EQ(offered_in(PIECE_HOME_SEEALL, GRP_ALL), 1);
  removeguide_fatos(NULL);
}

static void in_all_a_piece_only_the_gallery_has_shows_on_the_gallery_sample(void) {
  GuideFacts f = base_facts();
  int i = step_of(PIECE_HOME_HEADINGS);
  f.gallery = 1;
  removeguide_fatos(&f);   // rows on the Home too: the Home sample
  CHECK_EQ(removeguide_step_look_in(i, GRP_ALL), SIZE_HOME_HEADINGS);
  f.rows[0] = 0; f.rows[1] = 3;   // rows only in the Gallery
  removeguide_fatos(&f);
  CHECK_EQ(offered_in(PIECE_HOME_HEADINGS, GRP_ALL), 1);
  CHECK_EQ(removeguide_step_look_in(i, GRP_ALL), SIZE_GALLERY_HEADINGS);
  removeguide_fatos(NULL);
}

static void a_hidden_piece_stays_offered_but_a_missing_host_does_not(void) {
  GuideFacts f = base_facts();
  removeguide_fatos(&f);
  piece_set(PIECE_HERO_YEAR, 0);   // hidden: it can be shown again
  CHECK_EQ(offered_in(PIECE_HERO_YEAR, GRP_ALL), 1);
  piece_set(PIECE_HERO_YEAR, 1);
  f.hero = 0;                       // no banner at all: nothing of it to decide
  removeguide_fatos(&f);
  CHECK_EQ(offered_in(PIECE_HERO_LOGO, GRP_ALL), 0);
  CHECK_EQ(offered_in(PIECE_CW_BAR, GRP_ALL), 0);   // no Continue row in the layout
  f.continuar[0] = 1;
  removeguide_fatos(&f);
  CHECK_EQ(offered_in(PIECE_CW_BAR, GRP_ALL), 1);
  f.cw = 0;                         // Continue turned off
  removeguide_fatos(&f);
  CHECK_EQ(offered_in(PIECE_CW_BAR, GRP_ALL), 0);
  removeguide_fatos(NULL);
}

static void layout_and_switch_classes_follow_the_settings(void) {
  GuideFacts f = base_facts();
  f.layout = 1;   // Padrao: no episode cards
  f.sidebar = 0; f.pause = 0;
  removeguide_fatos(&f);
  CHECK_EQ(offered_in(PIECE_EP_LABEL, GRP_ALL), 0);
  CHECK_EQ(offered_in(PIECE_MENU_NAME, GRP_ALL), 0);
  CHECK_EQ(offered_in(PIECE_PAUSE_BAR, GRP_ALL), 0);
  f.layout = 0; f.sidebar = 1; f.pause = 1;
  removeguide_fatos(&f);
  CHECK_EQ(offered_in(PIECE_EP_LABEL, GRP_ALL), 1);
  CHECK_EQ(offered_in(PIECE_MENU_NAME, GRP_ALL), 1);
  CHECK_EQ(offered_in(PIECE_PAUSE_BAR, GRP_ALL), 1);
  removeguide_fatos(NULL);
}

static void home_and_gallery_are_one_step_that_exists_in_both_views(void) {
  GuideFacts f = base_facts();
  int s = step_of(PIECE_CW_BAR);
  f.continuar[0] = 1;
  removeguide_fatos(&f);
  CHECK_EQ(removeguide_step_twin(s), PIECE_CW_BAR_GAL);
  CHECK_EQ(step_of(PIECE_CW_BAR_GAL), -1);          // the Gallery copy has no step of its own
  CHECK_EQ(offered_in(PIECE_CW_BAR, GRP_GALLERY), 0);   // no Gallery tab
  f.gallery = 1; f.rows[1] = 2; f.continuar[1] = 1;
  removeguide_fatos(&f);
  CHECK_EQ(offered_in(PIECE_CW_BAR, GRP_GALLERY), 1);
  CHECK_EQ(offered_in(PIECE_CW_BAR, GRP_HOME), 1);
  CHECK_EQ(offered_in(PIECE_CARD_NAMES, GRP_GALLERY), 1);   // one shared setting, one step
  f.continuar[0] = 0;   // the Continue row is only in the Gallery
  removeguide_fatos(&f);
  CHECK_EQ(offered_in(PIECE_CW_BAR, GRP_HOME), 0);
  CHECK_EQ(offered_in(PIECE_CW_BAR, GRP_GALLERY), 1);
  CHECK_EQ(offered_in(PIECE_CW_BAR, GRP_ALL), 1);
  removeguide_fatos(NULL);
}

static void the_sample_world_counts_every_row_element_as_present(void) {
  GuideFacts f = base_facts();
  f.rows[0] = 0; f.tudo = 1;
  removeguide_fatos(&f);
  CHECK_EQ(offered_in(PIECE_HOME_TOP10, GRP_ALL), 1);
  f.hero = 0;   // switches still count in the sample world
  removeguide_fatos(&f);
  CHECK_EQ(offered_in(PIECE_HERO_LOGO, GRP_ALL), 0);
  removeguide_fatos(NULL);
}

static void top10_and_ai_rows_are_recognised(void) {
  CHECK_EQ(guiafatos_top10("Top 10 · Movies", FIL_TIPO_AUTO), 1);
  CHECK_EQ(guiafatos_top10("Top100", FIL_TIPO_AUTO), 1);
  CHECK_EQ(guiafatos_top10("Popular", FIL_TIPO_AUTO), 0);
  CHECK_EQ(guiafatos_top10("Popular", FIL_TIPO_RANKING), 1);
  CHECK_EQ(guiafatos_top10("Top 10", FIL_TIPO_CARTAZ), 0);   // the user chose another shape
  CHECK_EQ(guiafatos_ai("0a1b2c3d/movie/ai_picks"), 1);
  CHECK_EQ(guiafatos_ai("0a1b2c3d/movie/top"), 0);
  CHECK_EQ(guiafatos_ai("continue_watching"), 0);
}

int main(void) {
  RUN(a_hidden_piece_survives_a_restart_and_unknown_lines_are_kept);
  RUN(a_piece_with_a_setting_flips_that_setting);
  RUN(every_piece_has_a_step_or_is_listed_as_not_offered);
  RUN(keys_are_unique_and_every_piece_has_a_name);
  RUN(the_new_pieces_that_have_a_setting_flip_it);
  RUN(a_top10_ai_and_see_all_are_offered_only_when_such_a_row_exists);
  RUN(in_all_a_piece_only_the_gallery_has_shows_on_the_gallery_sample);
  RUN(a_hidden_piece_stays_offered_but_a_missing_host_does_not);
  RUN(layout_and_switch_classes_follow_the_settings);
  RUN(home_and_gallery_are_one_step_that_exists_in_both_views);
  RUN(the_sample_world_counts_every_row_element_as_present);
  RUN(top10_and_ai_rows_are_recognised);
  return T_END("pieces");
}
