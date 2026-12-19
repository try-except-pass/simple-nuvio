// What a language tag means (R21). Only the language module knows.
#include <string.h>
#include "linguas.h"
#include "idiomacod.h"
#include "idiomaauto.h"
#include "fontenota.h"
#include "ajustes.h"
#include "dados.h"
#include <stdlib.h>
#include "t.h"

static void R21_european_portuguese(void) {
  CHECK_EQ(ling_nivel("pt-PT", "pt-PT"), 2);
  CHECK_EQ(ling_nivel("por", "pt-PT"), 1);
  CHECK_EQ(ling_nivel("pt", "pt-PT"), 1);
  CHECK_EQ(ling_nivel("pt-BR", "pt-PT"), 0);
  CHECK_EQ(ling_nivel("pob", "pt-PT"), 0);
}
static void R21_brazilian_portuguese(void) {
  CHECK_EQ(ling_nivel("pob", "pt-BR"), 2);
  CHECK_EQ(ling_nivel("por", "pt-BR"), 1);
  CHECK_EQ(ling_nivel("pt-PT", "pt-BR"), 0);
}
static void R21_other_languages(void) {
  CHECK_EQ(ling_nivel("eng", "en"), 2);
  CHECK_EQ(ling_nivel("fre", "fr"), 2);
  CHECK_EQ(ling_nivel("fre", "en"), 0);
  CHECK_EQ(ling_nivel("", "en"), 0);
  CHECK_EQ(ling_nivel("en", ""), 0);
  CHECK_EQ(ling_nivel("en", "none"), 0);
}
static void R21_language_names(void) {
  CHECK_EQ(ling_nivel("English", "en"), 2);
  CHECK_EQ(ling_nivel("Portuguese (Brazil)", "pt-BR"), 2);
  CHECK_EQ(ling_nivel("Portuguese (BR)", "pt-BR"), 2);
  CHECK_EQ(ling_nivel("Portuguese (BR)", "pt"), 0);
  CHECK_EQ(ling_nivel("English (British)", "en"), 2);
  CHECK_EQ(ling_nivel("Portuguese", "pt-PT"), 1);
  CHECK(ling_mesma("Latino", "es") == 1);
  CHECK(ling_vaga("Multi") == 1);
}
static void R6_same_spoken_language_ignores_region(void) {
  CHECK(ling_mesma("por", "pt-BR") == 1);
  CHECK(ling_mesma("pt-PT", "pt-BR") == 1);
  CHECK(ling_mesma("jpn", "ja") == 1);
  CHECK(ling_mesma("en", "it") == 0);
  CHECK(ling_mesma("", "en") == 0);
}
static void R8_tags_that_name_no_language(void) {
  CHECK(ling_vaga("") == 1); CHECK(ling_vaga("und") == 1); CHECK(ling_vaga("mul") == 1);
  CHECK(ling_vaga("zxx") == 1); CHECK(ling_vaga("xx") == 1); CHECK(ling_vaga("cn") == 1);
  CHECK(ling_vaga("en") == 0);
}

static void pt_means_portugal_everywhere(void) {
  CHECK_EQ(idiomaauto_mapear("pt"), IDIOMA_PTPT);
  CHECK_EQ(idiomaauto_mapear("por"), IDIOMA_PTPT);
  CHECK_EQ(idiomaauto_mapear("pt_PT"), IDIOMA_PTPT);
  CHECK_EQ(idiomaauto_mapear("pt-BR"), -1);
  CHECK_EQ(idiomaauto_mapear("pob"), -1);
  CHECK_EQ(idiomaauto_mapear("pb"), -1);
  CHECK_EQ(fontenota_idioma("Movie 1080p Brazilian", "pt"), FN_IDIOMA_NADA);
  CHECK_EQ(fontenota_idioma("Movie 1080p PT-BR", "pt"), FN_IDIOMA_NADA);
  CHECK_EQ(fontenota_idioma("Movie 1080p Portuguese", "pt"), FN_IDIOMA_EXPLICITO);
  CHECK_EQ(fontenota_idioma("Movie 1080p PT-BR", "pt-BR"), FN_IDIOMA_EXPLICITO);
}

static void metadata_language_follows_the_interface(void) {
  char *out = NULL;
  ajustes_aplicar_blob("{\"tmdb_language\":\"pt\"}");      // the account still picks an automatic interface
  CHECK(!strcmp(ajustes_tmdb_idioma(), "pt-PT"));
  ajustes_aplicar_blob("{\"tmdb_language\":\"pt-br\"}");   // no Brazilian interface: English
  CHECK(!strcmp(ajustes_tmdb_idioma(), "en-US"));
  ajustes_mesclar_blob("{\"tmdb_language\":\"fr\"}", &out);  // the account's own value is left alone
  CHECK(!out || strstr(out, "\"fr\""));
  free(out);
}

static void an_untranslated_tmdb_title_is_not_used(void) {
  CHECK(tmdb_titulo_sem_traducao("\u5343\u5c0b", "\u5343\u5c0b", "ja", "pt-PT"));
  CHECK(!tmdb_titulo_sem_traducao("A Viagem de Chihiro", "\u5343\u5c0b", "ja", "pt-PT"));
  CHECK(!tmdb_titulo_sem_traducao("Interstellar", "Interstellar", "en", "pt-PT"));
  CHECK(!tmdb_titulo_sem_traducao("Os Maias", "Os Maias", "pt", "pt-PT"));
}

int main(int argc, char **argv) {
  (void)argc; (void)argv;
  setenv("NUVIO_DADOS", "build/test/language-data", 1);
  system("rm -rf build/test/language-data; mkdir -p build/test/language-data");
  dados_iniciar("build/test/language-data");
  ajustes_dir(dados_dir());
  RUN(R21_european_portuguese);
  RUN(R21_brazilian_portuguese);
  RUN(pt_means_portugal_everywhere);
  RUN(metadata_language_follows_the_interface);
  RUN(an_untranslated_tmdb_title_is_not_used);
  RUN(R21_other_languages);
  RUN(R21_language_names);
  RUN(R6_same_spoken_language_ignores_region);
  RUN(R8_tags_that_name_no_language);
  return T_END("language");
}
