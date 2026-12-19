// Settings "Clear saved picks": every saved pick goes, on this profile only.
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "audiomemoria.h"
#include "fontepref.h"
#include "legmemoria.h"
#include "dados.h"
#include "t.h"

// Switching away and back makes every store read its file again.
static void profile(int p) {
  legmem_definir_perfil(0); legmem_definir_perfil(p);
  audiomem_definir_perfil(0); audiomem_definir_perfil(p);
  fontepref_definir_perfil(0); fontepref_definir_perfil(p);
}
static int fileHas(const char *name, const char *text) {
  char *b = dados_ler(name);
  int has = b && strstr(b, text);
  free(b);
  return has;
}

static void clears_everything_on_this_profile_only(void) {
  static Stream s;
  AudioLembrada a;
  LegMem byHand, byApp;
  int p;
  memset(&a, 0, sizeof a);
  snprintf(a.idioma, sizeof a.idioma, "ja");
  snprintf(s.provedor, sizeof s.provedor, "AddOn");
  snprintf(s.bingeGroup, sizeof s.bingeGroup, "group");
  memset(&byHand, 0, sizeof byHand);
  snprintf(byHand.titulo, sizeof byHand.titulo, "tt1");
  snprintf(byHand.idioma, sizeof byHand.idioma, "fr");
  byHand.tipo = 'a';
  byApp = byHand;
  snprintf(byApp.titulo, sizeof byApp.titulo, "tt2");
  byApp.doApp = 1;
  for (p = 2; p >= 1; p--) {   // ends on profile 1, the one cleared
    profile(p);
    legmem_guardar(&byHand);
    legmem_guardar(&byApp);
    audiomem_gravar("tt1", &a);
    fontepref_guardar("tt1", &s);
    fontepref_auto_guardar("tt2", &s);
  }
  CHECK(fileHas("fontepref-auto-p1.txt", "tt2"));
  legmem_esquecer_perfil();
  audiomem_esquecer_perfil();
  fontepref_esquecer_perfil();
  profile(1);   // from the files, not the tables in memory
  CHECK(legmem_do_titulo("tt1") == NULL);
  CHECK(legmem_do_titulo("tt2") == NULL);
  CHECK(!legmem_ultima()[0]);
  CHECK(audiomem_ler("tt1") == NULL);
  CHECK(fontepref_do_titulo("tt1") == NULL);
  CHECK(!fileHas("fontepref-auto-p1.txt", "tt2"));
  profile(2);
  CHECK(legmem_do_titulo("tt1") != NULL);
  CHECK(!strcmp(legmem_ultima(), "fr"));
  CHECK(audiomem_ler("tt1") != NULL);
  CHECK(fontepref_do_titulo("tt1") != NULL);
  CHECK(fileHas("fontepref-auto-p2.txt", "tt2"));
}

int main(int argc, char **argv) {
  (void)argc; (void)argv;
  dados_iniciar("build/test/picks-data");
  RUN(clears_everything_on_this_profile_only);
  return T_END("picks");
}
