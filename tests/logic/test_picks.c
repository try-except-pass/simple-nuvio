// Settings "Clear saved picks": only what the app chose itself is forgotten.
#include <stdio.h>
#include <string.h>
#include "legmemoria.h"
#include "dados.h"
#include "t.h"

static void save(const char *title, const char *lang, int byApp) {
  LegMem m;
  memset(&m, 0, sizeof m);
  snprintf(m.titulo, sizeof m.titulo, "%s", title);
  snprintf(m.idioma, sizeof m.idioma, "%s", lang);
  m.tipo = 'a';
  m.doApp = byApp;
  legmem_guardar(&m);
}
static void reload(void) { legmem_definir_perfil(0); legmem_definir_perfil(1); }

static void clears_only_app_picks(void) {
  remove("build/test/picks-data/legmemoria-p1.txt");
  reload();
  save("tt1", "fr", 0);
  save("tt2", "pob", 1);
  save("tt3", "en", 1);
  CHECK_EQ(legmem_esquecer_do_app(), 2);
  reload();   // from the file, not the table in memory
  CHECK(legmem_do_titulo("tt1") != NULL);
  CHECK(legmem_do_titulo("tt2") == NULL);
  CHECK(legmem_do_titulo("tt3") == NULL);
  CHECK(!strcmp(legmem_ultima(), "en"));
  CHECK_EQ(legmem_esquecer_do_app(), 0);
}

int main(void) {
  dados_iniciar("build/test/picks-data");
  RUN(clears_only_app_picks);
  return T_END("picks");
}
