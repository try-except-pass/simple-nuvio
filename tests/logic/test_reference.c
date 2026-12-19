// Which built-in track a subtitle is timed against (R11). legref.c is included
// to reach its static ordering and cross-check.
#include "legref.c"
#include "t.h"

static const char *IDIOMAS[] = { "rus", "ukr", "eng", "por" };
static const char *NOMES_F[] = { "", "", "", "" };
static const int OK[] = { 1, 1, 1, 1 };

static void R11_reference_is_wanted_language_then_original_then_file_order(void) {
  int ordem[4];
  CHECK_EQ(ordenar(IDIOMAS, NOMES_F, OK, 4, "por", "en", ordem), 4);
  CHECK_EQ(ordem[0], 3);
  CHECK_EQ(ordem[1], 2);
  CHECK_EQ(ordem[2], 0);
  CHECK_EQ(ordenar(IDIOMAS, NOMES_F, OK, 3, "pob", "en", ordem), 3);   // no Portuguese track
  CHECK_EQ(ordem[0], 2);
  CHECK(mesmoIdioma("por", "pob"));   // a Brazilian file still prefers a Portuguese track
}

int main(void) {
  RUN(R11_reference_is_wanted_language_then_original_then_file_order);
  return T_END("reference");
}
