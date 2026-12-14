// The layout guide: changes are live, "restore this page" puts them back, and the
// options it takes off the Settings screen stay on the phone page.
#include "ajustes.h"
#include "dados.h"
#include "layoutguide.h"
#include "t.h"
#include <stdlib.h>

static void key(SDL_Keycode k) {
  SDL_Event e = {0};
  e.type = SDL_KEYDOWN; e.key.keysym.sym = k; layoutguide_event(&e);
  e.type = SDL_KEYUP; layoutguide_event(&e);
}

static void a_change_is_live_and_restore_page_undoes_it(void) {
  int hero = ajustes_hero_ligado();
  layoutguide_open(0);   // Home banner page, first group, on "show banner"
  key(SDLK_RIGHT);
  CHECK_EQ(ajustes_hero_ligado() != hero, 1);
  for (int i = 0; i < 5; i++) key(SDLK_DOWN);   // past the five options: restore
  key(SDLK_RETURN);
  CHECK_EQ(ajustes_hero_ligado(), hero);
  key(SDLK_ESCAPE); key(SDLK_ESCAPE);
  CHECK_EQ(layoutguide_open_now(), 0);
}

static void one_ok_on_the_page_list_starts_the_first_page(void) {
  int hero = ajustes_hero_ligado();
  layoutguide_open(-1);
  key(SDLK_RETURN);   // "all pages": the banner page, on "show banner"
  key(SDLK_RIGHT);
  CHECK_EQ(ajustes_hero_ligado() != hero, 1);
  key(SDLK_LEFT);
  CHECK_EQ(ajustes_hero_ligado(), hero);
  key(SDLK_ESCAPE); key(SDLK_ESCAPE);
  CHECK_EQ(layoutguide_open_now(), 0);
}

// The performance page is its own guide (Settings > Guia de desempenho): it opens straight on the page
// and is not among the pages of the layout guide.
static void the_performance_guide_opens_on_its_page_and_closes(void) {
  layoutguide_open(7);   // LGP_PERF
  CHECK_EQ(layoutguide_open_now(), 1);
  key(SDLK_ESCAPE); key(SDLK_ESCAPE);
  CHECK_EQ(layoutguide_open_now(), 0);
}

static void moved_options_stay_on_the_phone_page(void) {
  char *s = ajustes_web_esquema();
  CHECK_EQ(s && strstr(s, "\"homeLayoutLocal\"") != NULL, 1);
  CHECK_EQ(s && strstr(s, "\"heroSombraPctLocal\"") != NULL, 1);
  free(s);
}

int main(int argc, char **argv) {
  (void)argc; (void)argv;
  setenv("NUVIO_DADOS", "build/test/layout-data", 1);
  system("rm -rf build/test/layout-data; mkdir -p build/test/layout-data");
  dados_iniciar("build/test/layout-data");
  ajustes_dir(dados_dir());
  RUN(a_change_is_live_and_restore_page_undoes_it);
  RUN(one_ok_on_the_page_list_starts_the_first_page);
  RUN(the_performance_guide_opens_on_its_page_and_closes);
  RUN(moved_options_stay_on_the_phone_page);
  return T_END("layout");
}
