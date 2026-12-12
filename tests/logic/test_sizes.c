// The size list (sizes.h): a box never leaves the screen, contents never leave the box.
#include "sizes.h"
#include "gfx.h"
#include "layout.h"
#include "t.h"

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

static void a_narrow_box_shrinks_its_contents(void) {
  size_set(SIZE_SOURCES, 1.0f, 0.0f, 100000.0f);   // narrowest box, tallest row
  CHECK_EQ(size_width(SIZE_SOURCES) >= 819.0f, 1);   // still the width it was drawn for
  size_set(SIZE_SOURCES, 0.0f, 0.0f, 0.0f);
}

static void a_global_scale_does_not_change_a_size(void) {
  float at1, at15;
  gfx_escala_ui_definir(1.0f); at1 = size_factor(SIZE_CLOCK);
  gfx_escala_ui_definir(1.5f); at15 = size_factor(SIZE_CLOCK);
  CHECK_EQ(at1 == at15, 1);
  gfx_escala_ui_definir(1.0f);
}

int main(void) {
  RUN(a_box_is_never_larger_than_the_screen);
  RUN(a_narrow_box_shrinks_its_contents);
  RUN(a_global_scale_does_not_change_a_size);
  return T_END("sizes");
}
