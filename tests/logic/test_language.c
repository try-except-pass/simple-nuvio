// What a language tag means (R21). Only the language module knows.
#include "linguas.h"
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

int main(void) {
  RUN(R21_european_portuguese);
  RUN(R21_brazilian_portuguese);
  RUN(R21_other_languages);
  RUN(R21_language_names);
  RUN(R6_same_spoken_language_ignores_region);
  RUN(R8_tags_that_name_no_language);
  return T_END("language");
}
