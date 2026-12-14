// The removal guide's pieces (pieces.h): a choice survives a restart, a newer
// build's lines are kept, and a piece with a setting flips that setting.
#define SDL_MAIN_HANDLED   // a plain main, also on Windows
#include "pieces.h"
#include "ajustes.h"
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

int main(void) {
  RUN(a_hidden_piece_survives_a_restart_and_unknown_lines_are_kept);
  RUN(a_piece_with_a_setting_flips_that_setting);
  return T_END("pieces");
}
