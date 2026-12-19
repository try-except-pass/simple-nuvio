// The actor page's grid: which rows show and which one comes first as the focus walks a filmography.
#include "pessoascroll.h"
#include "t.h"

// What the page does on DOWN / UP / RIGHT / LEFT with `cols` columns, `n` credits and `vis` visible rows.
static int down(int *foco, int *linha, int cols, int n, int vis) {
  if (*foco + cols < n) *foco += cols;
  else if (*foco / cols < (n - 1) / cols) *foco = n - 1;   // a short last row: its last card
  *linha = pes_primeira_linha(*foco, cols, *linha, n, vis);
  return *foco;
}

static void rows_that_fit_follow_the_poster_size(void) {
  CHECK_EQ(pes_linhas_visiveis(1080.0f, 190.0f, 318.0f, 92.0f), 2);   // default poster: two rows
  CHECK_EQ(pes_linhas_visiveis(1080.0f, 190.0f, 400.0f, 92.0f), 1);   // bigger poster: one row
  CHECK_EQ(pes_linhas_visiveis(1080.0f, 190.0f, 900.0f, 92.0f), 1);   // never less than one
  CHECK_EQ(pes_linhas_visiveis(1080.0f, 190.0f, 200.0f, 92.0f), 3);
}

static void a_short_list_never_scrolls(void) {
  int foco = 0, linha = 0;
  for (int i = 0; i < 10; i++) down(&foco, &linha, 6, 3, 2);
  CHECK_EQ(linha, 0);
  CHECK_EQ(foco, 0);   // one row: DOWN stays
  foco = 0; linha = 0;
  for (int i = 0; i < 10; i++) down(&foco, &linha, 6, 12, 2);   // two rows exactly: they fit
  CHECK_EQ(linha, 0);
}

static void the_focused_row_is_always_visible_in_a_long_list(void) {
  const int n = 300, cols = 6, vis = 2;
  int foco = 0, linha = 0;
  for (int k = 0; k < 80; k++) {
    int row;
    down(&foco, &linha, cols, n, vis);
    row = foco / cols;
    CHECK(row >= linha && row < linha + vis);
  }
  // the very end: the last screenful, no blank rows below it
  for (int k = 0; k < 80; k++) down(&foco, &linha, cols, n, vis);
  CHECK_EQ(foco, n - cols);   // DOWN keeps the column: first card of the last row
  CHECK_EQ(linha, (n + cols - 1) / cols - vis);
}

static void stepping_right_across_a_row_end_scrolls_too(void) {
  // RIGHT from the last card of row 1 lands on the first card of row 2: it must come into view.
  int foco = 11, linha = 0;
  foco++;                                   // 12 = row 2
  linha = pes_primeira_linha(foco, 6, linha, 300, 2);
  CHECK_EQ(linha, 1);
}

static void going_back_up_scrolls_back_and_clamps(void) {
  int linha = pes_primeira_linha(299, 6, 0, 300, 2);   // jump to the end
  CHECK_EQ(linha, 48);
  linha = pes_primeira_linha(0, 6, linha, 300, 2);     // and back to the top
  CHECK_EQ(linha, 0);
  // the size got bigger (one row fits): the same focus keeps showing
  linha = pes_primeira_linha(40, 6, 5, 300, 1);
  CHECK_EQ(linha, 6);
}

static void odd_input_does_not_break_it(void) {
  CHECK_EQ(pes_primeira_linha(0, 6, 3, 0, 2), 0);   // no credits
  CHECK_EQ(pes_primeira_linha(0, 0, 3, 10, 2), 0);  // no columns
}

static void the_timeline_goes_oldest_first_with_a_row_per_year(void) {
  // 9999 = no year. Credits 0..6 in the grid's (popularity) order.
  const int ano[7] = { 2001, 9999, 1999, 2001, 2001, 1999, 2001 };
  int ordem[7]; short lin[7], col[7];
  CHECK_EQ(pes_linha_do_tempo(ano, 7, 3, ordem, lin, col), 4);   // 1999 | 2001 x3 | 2001 | none
  CHECK_EQ(ordem[0], 2); CHECK_EQ(ordem[1], 5);                  // ties keep the grid order
  CHECK_EQ(ordem[2], 0); CHECK_EQ(ordem[5], 6); CHECK_EQ(ordem[6], 1);
  CHECK_EQ(lin[2], 1); CHECK_EQ(col[2], 0); CHECK_EQ(lin[5], 2); CHECK_EQ(col[5], 0);
  CHECK_EQ(pes_vizinho(lin, col, 7, 4, -1), 1);   // third column, two posters above: the last one
  CHECK_EQ(pes_vizinho(lin, col, 7, 4, 1), 5);
  CHECK_EQ(pes_vizinho(lin, col, 7, 0, -1), -1);
  CHECK_EQ(pes_vizinho(lin, col, 7, 6, 1), -1);
}

int main(void) {
  RUN(the_timeline_goes_oldest_first_with_a_row_per_year);
  RUN(rows_that_fit_follow_the_poster_size);
  RUN(a_short_list_never_scrolls);
  RUN(the_focused_row_is_always_visible_in_a_long_list);
  RUN(stepping_right_across_a_row_end_scrolls_too);
  RUN(going_back_up_scrolls_back_and_clamps);
  RUN(odd_input_does_not_break_it);
  return T_END("pessoascroll");
}
