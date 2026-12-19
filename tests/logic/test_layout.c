// The layout guide: changes are live, "restore this page" puts the saved ones back.
#include "ajustes.h"
#include "dados.h"
#include "layoutguide.h"
#include "sizes.h"
#include "t.h"
#include <stdlib.h>

static void key(SDL_Keycode k) {
  SDL_Event e = {0};
  e.type = SDL_KEYDOWN; e.key.keysym.sym = k; layoutguide_event(&e);
  e.type = SDL_KEYUP; layoutguide_event(&e);
}

static void a_change_is_live_and_restore_page_brings_the_saved_one_back(void) {
  int hero = ajustes_hero_ligado();
  CHECK_EQ(ajustes_ui_salvar(), 1);
  layoutguide_open(0);   // Home banner page, first group, on "show banner"
  key(SDLK_RIGHT);
  CHECK_EQ(ajustes_hero_ligado() != hero, 1);
  for (int i = 0; i < 4; i++) key(SDLK_DOWN);   // past the four listed options (the dead "full-screen backdrop" is hidden): restore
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
  layoutguide_open(14);   // LGP_PERF, after the pages shared with the size guide
  CHECK_EQ(layoutguide_open_now(), 1);
  key(SDLK_ESCAPE);      // Esc leaves the guide for good; only finishing it brings the page list back
  CHECK_EQ(layoutguide_open_now(), 0);
}

// The Gallery view is always the Dynamic layout, whatever the Home uses, and the top bar stays allowed there.
static void the_gallery_view_is_the_dynamic_layout(void) {
  int casa = ajustes_home_layout(), topo = ajustes_menu_topo();
  ajustes_galeria_vista(1);
  CHECK_EQ(ajustes_home_layout(), HOME_LAYOUT_DINAMICA);
  CHECK_EQ(ajustes_menu_topo(), topo);
  ajustes_galeria_vista(0);
  CHECK_EQ(ajustes_home_layout(), casa);
}

int main(int argc, char **argv) {
  (void)argc; (void)argv;
  setenv("NUVIO_DADOS", "build/test/layout-data", 1);
  system("rm -rf build/test/layout-data; mkdir -p build/test/layout-data");
  dados_iniciar("build/test/layout-data");
  ajustes_dir(dados_dir());
  sizes_load(dados_dir());
  RUN(a_change_is_live_and_restore_page_brings_the_saved_one_back);
  RUN(one_ok_on_the_page_list_starts_the_first_page);
  RUN(the_performance_guide_opens_on_its_page_and_closes);
  RUN(the_gallery_view_is_the_dynamic_layout);
  return T_END("layout");
}
