// The "Limpar biblioteca" page: several titles are chosen, removing takes exactly those out of the library.
#define SDL_MAIN_HANDLED   // a plain main, also on Windows
#include "bibclean.h"
#include "ajustes.h"
#include "catalogo.h"
#include "salvos.h"
#include "t.h"
#include <stdio.h>
#include <string.h>

static void guardar(const char *id, const char *titulo) {
  CatItem c; memset(&c, 0, sizeof c);
  snprintf(c.imdb, sizeof c.imdb, "%s", id);
  snprintf(c.tipo, sizeof c.tipo, "movie");
  snprintf(c.titulo, sizeof c.titulo, "%s", titulo);
  salvos_definir(&c, 1);
}

static void chosen_titles_leave_the_library_and_the_rest_stay(void) {
  guardar("tt1000001", "Um"); guardar("tt1000002", "Dois"); guardar("tt1000003", "Tres");
  bibclean_abrir();
  CHECK_EQ(bibclean_n(), 3);
  bibclean_alternar(0); bibclean_alternar(2);
  bibclean_alternar(1); bibclean_alternar(1);   // chosen and un-chosen again
  bibclean_alternar(9); bibclean_alternar(-1);  // out of range: ignored
  CHECK_EQ(bibclean_marcados(), 2);
  CHECK_EQ(bibclean_confirmar(), 2);
  CHECK(!bibclean_open_now());
  CHECK(!salvos_tem("tt1000001")); CHECK(salvos_tem("tt1000002")); CHECK(!salvos_tem("tt1000003"));
}

static void nothing_chosen_removes_nothing(void) {
  bibclean_abrir();
  CHECK_EQ(bibclean_n(), 1);
  CHECK_EQ(bibclean_confirmar(), 0);
  CHECK(salvos_tem("tt1000002"));
}

// A series saved from its Continue-watching entry reaches the catalogue under an episode id ("tt..:3:5").
// The page shows it under the title id; removing must clear that row too, or the title comes back
// (the "Reacher" card that would not leave).
static void a_series_saved_under_an_episode_id_leaves_too(void) {
  CatItem c; int i, before;
  memset(&c, 0, sizeof c);
  snprintf(c.imdb, sizeof c.imdb, "tt9288030:3:5");
  snprintf(c.tipo, sizeof c.tipo, "series");
  snprintf(c.titulo, sizeof c.titulo, "Reacher");
  c.naLista = 1; c.listaFontes = 1u << ajustes_fonte_biblioteca();
  cat_mesclar_listas(&c, 1);
  for (i = 0; i < cat_n() && strcmp(cat_item(i)->imdb, c.imdb); i++) {}
  CHECK(i < cat_n());
  CHECK(salvos_na_biblioteca(i));
  bibclean_abrir();
  before = bibclean_n();
  CHECK_EQ(before, 2);   // the one saved title left by the test above, and Reacher
  for (int k = 0; k < before; k++) bibclean_alternar(k);
  CHECK_EQ(bibclean_confirmar(), 2);
  CHECK(!salvos_na_biblioteca(i));
  bibclean_abrir();
  CHECK_EQ(bibclean_n(), 0);
  bibclean_confirmar();
}

int main(void) {
  RUN(chosen_titles_leave_the_library_and_the_rest_stay);
  RUN(nothing_chosen_removes_nothing);
  RUN(a_series_saved_under_an_episode_id_leaves_too);
  return T_END("bibclean");
}
