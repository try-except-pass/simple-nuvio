// The "Limpar biblioteca" page: several titles are chosen, removing takes exactly those out of the library.
#define SDL_MAIN_HANDLED   // a plain main, also on Windows
#include "bibclean.h"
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

int main(void) {
  RUN(chosen_titles_leave_the_library_and_the_rest_stay);
  RUN(nothing_chosen_removes_nothing);
  return T_END("bibclean");
}
