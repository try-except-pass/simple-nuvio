// The removal guide's pieces (pieces.h): a choice survives a restart, a newer
// build's lines are kept, and a piece with a setting flips that setting.
#define SDL_MAIN_HANDLED   // a plain main, also on Windows
#include "pieces.h"
#include "ajustes.h"
#include "removeguide.h"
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
// Every piece is offered by a step of the removal guide, except these: their screens
// cannot be put in the size guide's sample (they need a live stream, live data or a
// moment of the player), so a switch there could not be seen working.
static const int NOT_OFFERED[] = {
  PIECE_TITLE_NOTES, PIECE_HOME_CUTNOTE, PIECE_TITLE_CHART, PIECE_TITLE_AUDIENCE, PIECE_TITLE_COMMENTS, PIECE_EP_REMAINING,
  PIECE_SRC_SEEDS, PIECE_TRK_HINTS, PIECE_PLR_SEEKR, PIECE_OPEN_EPISODE, PIECE_OPEN_ADDON, PIECE_OPEN_WAIT,
};
static int listed(int id) {
  for (unsigned i = 0; i < sizeof NOT_OFFERED / sizeof *NOT_OFFERED; i++) if (NOT_OFFERED[i] == id) return 1;
  return 0;
}

static void every_piece_has_a_step_or_is_listed_as_not_offered(void) {
  for (int p = 0; p < PIECE_COUNT; p++) {
    int steps = 0;
    for (int i = 0; i < removeguide_steps(); i++) steps += removeguide_step_piece(i) == p;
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

int main(void) {
  RUN(a_hidden_piece_survives_a_restart_and_unknown_lines_are_kept);
  RUN(a_piece_with_a_setting_flips_that_setting);
  RUN(every_piece_has_a_step_or_is_listed_as_not_offered);
  RUN(keys_are_unique_and_every_piece_has_a_name);
  RUN(the_new_pieces_that_have_a_setting_flip_it);
  return T_END("pieces");
}
