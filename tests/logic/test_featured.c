// The featured picks inside the catalogue: replaced as a set, emptied when no source is left,
// and never allowed into the 200 slots kept free for on-demand titles.
#define SDL_MAIN_HANDLED
#include "catalogo.h"
#include "t.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static CatItem *make(int n, int base, unsigned pool) {
  CatItem *v = calloc((size_t)n, sizeof *v);
  for (int i = 0; i < n; i++) {
    snprintf(v[i].imdb, sizeof v[i].imdb, "tt%07d", base + i);
    snprintf(v[i].tipo, sizeof v[i].tipo, "tv");   // not movie/series: no language lookup in a test
    snprintf(v[i].titulo, sizeof v[i].titulo, "t%d", base + i);
    v[i].heroPool = pool;
  }
  return v;
}
static int picks(void) {
  int k = 0;
  for (int i = 0; i < cat_n(); i++) k += cat_item(i)->heroPool != 0;
  return k;
}
static void rows(int n) {
  CatItem *r = make(n, 1, 0);
  CatFileira f; memset(&f, 0, sizeof f);
  snprintf(f.chave, sizeof f.chave, "r"); f.ini = 0; f.n = n;
  cat_definir_tudo(r, n, &f, 1);
  free(r);
}

static void picks_replace_each_other_and_an_empty_list_drops_them(void) {
  rows(10);
  CatItem *a = make(5, 5000, 7);
  CHECK_EQ(cat_definir_reserva(a, 5), 5);
  CHECK_EQ(cat_n(), 15);
  free(a);
  CatItem *b = make(3, 6000, 7);
  CHECK_EQ(cat_definir_reserva(b, 3), 3);
  CHECK_EQ(cat_n(), 13);                      // the first five are gone
  free(b);
  CHECK_EQ(cat_definir_reserva(NULL, 0), 0);  // every add-on removed
  CHECK_EQ(cat_n(), 10);
  CHECK_EQ(picks(), 0);
  CHECK_EQ(cat_definir_reserva(NULL, 0), 0);  // nothing to drop: no change
  CHECK_EQ(cat_n(), 10);
}

static void picks_never_take_the_slots_kept_free(void) {
  rows(CAT_MAX - 250);                        // leaves 250 free; 200 of them are reserved
  CatItem *a = make(300, 90000, 7);
  CHECK_EQ(cat_definir_reserva(a, 300), 50);
  CHECK_EQ(cat_n(), CAT_MAX - 200);
  free(a);
  rows(CAT_MAX - 230);                        // rebuilt rows: the kept picks shrink to what fits
  CHECK_EQ(picks(), 30);
  CHECK(cat_n() <= CAT_MAX - 200);
}

int main(void) {
  RUN(picks_replace_each_other_and_an_empty_list_drops_them);
  RUN(picks_never_take_the_slots_kept_free);
  return T_END("featured");
}
