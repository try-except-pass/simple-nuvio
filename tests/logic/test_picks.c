// Settings "Clear saved picks": what each pick store forgets, on this profile only.
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "audiomemoria.h"
#include "fontepref.h"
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

static void subtitles_forget_only_app_picks(void) {
  remove("build/test/picks-data/legmemoria-p1.txt");
  profile(1);
  save("tt1", "fr", 0);
  save("tt2", "pob", 1);
  save("tt3", "en", 1);
  CHECK_EQ(legmem_esquecer_do_app(), 2);
  profile(1);   // from the file, not the table in memory
  CHECK(legmem_do_titulo("tt1") != NULL);
  CHECK(legmem_do_titulo("tt2") == NULL);
  CHECK(legmem_do_titulo("tt3") == NULL);
  CHECK(!strcmp(legmem_ultima(), "en"));
  CHECK_EQ(legmem_esquecer_do_app(), 0);
}

static void audio_and_sources_forget_this_profile_only(void) {
  static Stream s;
  AudioLembrada a;
  int p;
  memset(&a, 0, sizeof a);
  snprintf(a.idioma, sizeof a.idioma, "ja");
  snprintf(s.provedor, sizeof s.provedor, "AddOn");
  snprintf(s.bingeGroup, sizeof s.bingeGroup, "group");
  for (p = 2; p >= 1; p--) {   // ends on profile 1, the one cleared
    profile(p);
    audiomem_gravar("tt1", &a);
    fontepref_guardar("tt1", &s);
    fontepref_auto_guardar("tt2", &s);
  }
  CHECK(fileHas("fontepref-auto-p1.txt", "tt2"));
  audiomem_esquecer_perfil();
  fontepref_esquecer_perfil();
  profile(1);
  CHECK(audiomem_ler("tt1") == NULL);
  CHECK(fontepref_do_titulo("tt1") == NULL);
  CHECK(!fileHas("fontepref-auto-p1.txt", "tt2"));
  profile(2);
  CHECK(audiomem_ler("tt1") != NULL);
  CHECK(fontepref_do_titulo("tt1") != NULL);
  CHECK(fileHas("fontepref-auto-p2.txt", "tt2"));
}

int main(int argc, char **argv) {
  (void)argc; (void)argv;
  dados_iniciar("build/test/picks-data");
  RUN(subtitles_forget_only_app_picks);
  RUN(audio_and_sources_forget_this_profile_only);
  return T_END("picks");
}
