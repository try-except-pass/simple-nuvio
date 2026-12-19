// The size list (sizes.h): a box never leaves the screen, contents never leave the box,
// and larger text widens a narrow box instead of stopping.
#include "sizes.h"
#include "gfx.h"
#include "layout.h"
#include "t.h"
#include <stdio.h>
#include <string.h>

static void a_box_is_never_larger_than_the_screen(void) {
  for (int i = SIZE_NONE + 1; i < SIZE_COUNT; i++) {
    float w, h;
    size_set((SizeId)i, 100000.0f, 100000.0f, 100000.0f);
    size_get((SizeId)i, &w, &h, 0);
    CHECK_EQ(w <= NV_TELA_BASE_W - 2.0f * NV_ILHA_MARGEM_D, 1);
    CHECK_EQ(h <= NV_TELA_BASE_H - 2.0f * NV_ILHA_Y, 1);
    size_set((SizeId)i, 0.0f, 0.0f, 0.0f);
  }
}

static void text_size_never_resizes_a_box(void) {
  float w;
  size_set(SIZE_SOURCES, 1.0f, 0.0f, 140.0f);   // narrowest box, tallest row
  size_get(SIZE_SOURCES, &w, 0, 0);
  CHECK_EQ(w == 360.0f, 1);                              // the box stays as chosen
  CHECK_EQ(size_factor(SIZE_SOURCES) * 620.0f <= 360.5f, 1);   // the text stops at what it holds
  CHECK_EQ((int)size_row_max(SIZE_SOURCES), 65);
  size_set(SIZE_SOURCES, 0.0f, 0.0f, 0.0f);
}

static void a_panel_keeps_the_height_it_showed(void) {
  CHECK_EQ(size_fixed_height(SIZE_TRACKS) == 0.0f, 1);   // follows its contents
  size_freeze(SIZE_TRACKS);                              // nothing drawn yet: nothing to keep
  CHECK_EQ(size_fixed_height(SIZE_TRACKS) == 0.0f, 1);
  size_drawn(SIZE_TRACKS, 600.0f);
  size_freeze(SIZE_TRACKS);
  CHECK_EQ((int)(size_fixed_height(SIZE_TRACKS) + .5f), 600);
  size_set(SIZE_TRACKS, 0.0f, 0.0f, 0.0f);
}

static void a_preview_shrink_keeps_the_chosen_size(void) {
  float f = size_factor(SIZE_EPISODES), w = size_width(SIZE_EPISODES), saved;
  size_previa(SIZE_EPISODES, 0.5f);
  CHECK_EQ(size_factor(SIZE_EPISODES) == f * 0.5f, 1);   // half as big on screen
  CHECK_EQ(size_width(SIZE_EPISODES) == w, 1);           // same layout inside
  size_get(SIZE_EPISODES, &saved, 0, 0);
  CHECK_EQ(saved == 616.0f, 1);                          // nothing to save
  size_previa(SIZE_NONE, 1.0f);
  CHECK_EQ(size_factor(SIZE_EPISODES) == f, 1);
}

static void a_global_scale_does_not_change_a_size(void) {
  float at1, at15;
  gfx_escala_ui_definir(1.0f); at1 = size_factor(SIZE_CLOCK);
  gfx_escala_ui_definir(1.5f); at15 = size_factor(SIZE_CLOCK);
  CHECK_EQ(at1 == at15, 1);
  gfx_escala_ui_definir(1.0f);
}

static void put(const char *text) {
  FILE *f = fopen("build/test/sizes.txt", "w");
  fputs(text, f);
  fclose(f);
}

static const char *got(void) {
  static char b[256];
  FILE *f = fopen("build/test/sizes.txt", "r");
  size_t n = f ? fread(b, 1, sizeof b - 1, f) : 0;
  if (f) fclose(f);
  b[n] = 0;
  return b;
}

static void a_saved_size_survives_a_restart_and_unknown_lines_are_kept(void) {
  float w;
  remove("build/test/sizes.txt");
  sizes_load("build/test");
  size_set(SIZE_SOURCES, 700.0f, 0.0f, 0.0f);
  CHECK_EQ(sizes_save(), 1);
  put("sources 700 0 0\nfrom-a-newer-build 1 2 3\n");
  sizes_load("build/test");
  size_get(SIZE_SOURCES, &w, 0, 0);
  CHECK_EQ(w == 700.0f, 1);
  CHECK_EQ(sizes_save(), 1);
  CHECK_EQ(strstr(got(), "from-a-newer-build 1 2 3") != NULL, 1);
}

static void a_damaged_file_is_never_overwritten(void) {
  put("sources seven hundred\n");
  sizes_load("build/test");
  CHECK_EQ(sizes_save(), 0);
  CHECK_EQ(strcmp(got(), "sources seven hundred\n"), 0);
  remove("build/test/sizes.txt");
  sizes_load("build/test");
}

static void a_saved_copy_brings_one_element_back(void) {
  float w;
  remove("build/test/sizes-saved.txt");
  remove("build/test/sizes.txt");
  sizes_load("build/test");
  CHECK_EQ(sizes_kept(), 0);
  size_set(SIZE_SOURCES, 700.0f, 0.0f, 0.0f);
  CHECK_EQ(sizes_keep(), 1);
  CHECK_EQ(sizes_kept(), 1);
  size_set(SIZE_SOURCES, 900.0f, 0.0f, 0.0f);
  size_set(SIZE_TRACKS, 800.0f, 0.0f, 0.0f);
  sizes_restore(SIZE_SOURCES);
  size_get(SIZE_SOURCES, &w, 0, 0);
  CHECK_EQ(w == 700.0f, 1);
  size_get(SIZE_TRACKS, &w, 0, 0);
  CHECK_EQ(w == 800.0f, 1);           // only the element asked for
  sizes_restore(SIZE_TRACKS);         // not in the copy: back to the default
  size_get(SIZE_TRACKS, &w, 0, 0);
  CHECK_EQ(w == 540.0f, 1);
  remove("build/test/sizes-saved.txt");
}

// The one-size-per-screen text of Home and the title page is retired: an old saved choice must not stick.
static void a_retired_size_is_dropped_when_loaded(void) {
  put("home 0 0 22\ntitle 0 0 22\n");
  sizes_load("build/test");
  CHECK_EQ(size_factor(SIZE_HOME) == 1.2f, 1);
  CHECK_EQ(size_factor(SIZE_TITLE) == 1.2f, 1);
  remove("build/test/sizes.txt");
  sizes_load("build/test");
}

static void an_element_scale_is_seen_by_its_screen_only(void) {
  gfx_escala_txt_definir(1.2f);
  GfxElemento a = gfx_elemento_entrar(0.7f);   // below what the settings allow
  CHECK_EQ(gfx_escala() == 0.7f && gfx_escala_txt() == 0.7f && gfx_escala_ui() == 0.7f, 1);
  CHECK_EQ(gfx_escala_tela_txt() == 0.7f, 1);
  float e = gfx_escala_entrar();               // a popup over it
  CHECK_EQ(gfx_escala() == 1.2f && gfx_escala_ui() == 1.2f, 1);
  gfx_escala_sair(e);
  gfx_elemento_sair(a);
  CHECK_EQ(gfx_escala() == 1.0f && gfx_escala_txt() == 1.2f, 1);
  gfx_escala_txt_definir(1.0f);
}

int main(void) {
  RUN(a_box_is_never_larger_than_the_screen);
  RUN(text_size_never_resizes_a_box);
  RUN(a_panel_keeps_the_height_it_showed);
  RUN(a_preview_shrink_keeps_the_chosen_size);
  RUN(a_global_scale_does_not_change_a_size);
  RUN(a_saved_size_survives_a_restart_and_unknown_lines_are_kept);
  RUN(a_damaged_file_is_never_overwritten);
  RUN(a_saved_copy_brings_one_element_back);
  RUN(a_retired_size_is_dropped_when_loaded);
  RUN(an_element_scale_is_seen_by_its_screen_only);
  return T_END("sizes");
}
