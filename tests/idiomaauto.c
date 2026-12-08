// UI language resolution (src/idiomaauto.h, src/idiomacod.h): the account or TV
// code, the saved number, and the automatic precedence. Pure, no SDL.
#include "../src/idiomaauto.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

static int resolve(const char *tmdb, const char *sub, const char *sys, int *src) {
  return idiomaauto_resolver(tmdb, sub, sys, src);
}

int main(void) {
  static const char *PT[] = { "pt", "pt-BR", "pt_PT.UTF-8", "PT-br", "pb", "pob", "por", " pt-AO" };
  static const char *EN[] = { "en", "en-GB", "en_US.UTF-8", "eng" };
  static const char *NONE[] = { "", "none", "off", "DEVICE", "fr-FR", "ro", "zh-CN", "ara", "es-419" };
  size_t i;
  int src, n;
  for (i = 0; i < sizeof PT / sizeof *PT; i++) assert(idiomaauto_mapear(PT[i]) == IDIOMA_PTPT);
  for (i = 0; i < sizeof EN / sizeof *EN; i++) assert(idiomaauto_mapear(EN[i]) == IDIOMA_EN);
  for (i = 0; i < sizeof NONE / sizeof *NONE; i++) assert(idiomaauto_mapear(NONE[i]) == -1);
  assert(idiomaauto_mapear(NULL) == -1);

  // Precedence: tmdb_language, subtitle language, TV locale, English.
  assert(resolve("pt-BR", "en", "en", &src) == IDIOMA_PTPT && src == IDA_TMDB);
  assert(resolve("fr", "por", "en", &src) == IDIOMA_PTPT && src == IDA_LEGENDA);
  assert(resolve(NULL, "none", "pt_PT", &src) == IDIOMA_PTPT && src == IDA_SISTEMA);
  assert(resolve("fr", "ro", "de-DE", &src) == IDIOMA_EN && src == IDA_PADRAO);

  // Saved "idioma N": pt-BR (0) and pt-PT (12) are European Portuguese, English
  // and every removed language are English. Writing keeps the old numbers.
  for (n = 0; n < IDIOMA_DISCO_N; n++)
    assert(idioma_de_disco(n) == (n == 0 || n == 12 ? IDIOMA_PTPT : IDIOMA_EN));
  assert(idioma_para_disco(IDIOMA_EN) == 1);
  assert(idioma_para_disco(IDIOMA_PTPT) == 12);

  assert(!strcmp(idiomaauto_codigo(IDIOMA_PTPT), "pt-PT"));
  assert(!strcmp(idiomaauto_codigo(IDIOMA_EN), "en"));
  puts("idiomaauto: ok");
  return 0;
}
