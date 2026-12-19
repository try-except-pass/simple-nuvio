// Seek bar thumbnails have no switch: on when a Seekr key is saved, off without one.
#define SDL_MAIN_HANDLED   // a plain main, also on Windows
#include "ajustes.h"
#include "dados.h"
#include "t.h"
#include <stdio.h>
#include <stdlib.h>

#define DIR "build/test/seekr-data"

static void thumbnails_follow_the_key(void) {
  ajustes_dir(dados_dir());
  CHECK_EQ(ajustes_seekr_ligado(), 0);
  CHECK_EQ(ajustes_seekr_habilitado(), 0);
  CHECK(dados_gravar("seekr.txt", "not-a-real-key"));
  ajustes_dir(dados_dir());
  CHECK_EQ(ajustes_seekr_ligado(), 1);
  CHECK_EQ(ajustes_seekr_habilitado(), 1);
}

int main(void) {
  setenv("NUVIO_DADOS", DIR, 1);
  system("rm -rf " DIR "; mkdir -p " DIR);
  dados_iniciar(DIR);
  RUN(thumbnails_follow_the_key);
  return T_END("seekr");
}
