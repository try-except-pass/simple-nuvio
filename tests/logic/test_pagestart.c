// The episode a series page starts on: where the person stopped, never episode 1 while there is one to go on to.
#include <stdio.h>
#include <string.h>
#include "proximo.h"
#include "t.h"

#define NOW 1798300000000LL   // 2026-12-26
static CatEp eps[10];         // S1E1-E8, S2E1 out, S2E2 not out yet
static CatItem item;
static int seen[3][10];

static int watched(const char *imdb, int s, int e) { (void)imdb; return s < 3 && e < 10 && seen[s][e] ? 1 : -1; }
static void setup(int s, int e, int pct) {
  int i;
  memset(eps, 0, sizeof eps); memset(&item, 0, sizeof item); memset(seen, 0, sizeof seen);
  for (i = 0; i < 10; i++) {
    eps[i].temporada = i < 8 ? 1 : 2;
    eps[i].episodio = i < 8 ? i + 1 : i - 7;
    snprintf(eps[i].dataIso, sizeof eps[i].dataIso, i == 9 ? "2027-06-01" : "2025-05-0%d", i + 1);
  }
  snprintf(item.imdb, sizeof item.imdb, "tt1:1:3");
  snprintf(item.tipo, sizeof item.tipo, "series");
  item.temporada = s; item.episodio = e; item.progresso = pct;
}
static int start(void) {
  int i = prox_page_start(&item, eps, 10, NOW, watched);
  return i < 0 ? -1 : eps[i].temporada * 100 + eps[i].episodio;
}

// The report of 2026-12-26: episode 6 finished, the page started on episode 1.
static void finished_episode_goes_to_the_next(void) {
  setup(1, 6, 97); seen[1][3] = seen[1][4] = seen[1][6] = 1;
  CHECK_EQ(start(), 107);
  seen[1][7] = 1;
  CHECK_EQ(start(), 108);
}
static void account_up_next_is_kept(void) {
  setup(1, 5, 0); seen[1][4] = 1;
  CHECK_EQ(start(), 105);
}
static void no_episode_in_the_item_uses_the_watched_ones(void) {
  setup(0, 0, 0); seen[1][2] = seen[1][5] = 1;
  CHECK_EQ(start(), 106);
}
static void season_end_goes_to_the_next_season(void) {
  setup(1, 8, 100); seen[1][8] = 1;
  CHECK_EQ(start(), 201);
}
static void nothing_out_or_nothing_watched(void) {
  setup(2, 1, 100); seen[2][1] = 1;
  CHECK_EQ(start(), -1);   // S2E2 is not out
  setup(2, 2, 0);
  CHECK_EQ(start(), -1);
  setup(0, 0, 0);
  CHECK_EQ(start(), -1);
}

int main(int argc, char **argv) {
  (void)argc; (void)argv;
  RUN(finished_episode_goes_to_the_next);
  RUN(account_up_next_is_kept);
  RUN(no_episode_in_the_item_uses_the_watched_ones);
  RUN(season_end_goes_to_the_next_season);
  RUN(nothing_out_or_nothing_watched);
  return T_END("pagestart");
}
