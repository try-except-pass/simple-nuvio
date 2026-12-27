#include "t.h"
#include "logobox.h"
#include <string.h>
#define W 200
#define H 80
static unsigned char px[W * H * 4];
static void fill(int x0, int y0, int x1, int y1, int r, int g, int b, int a) {
  for (int y = y0; y < y1; y++) for (int x = x0; x < x1; x++) {
    unsigned char *q = px + (y * W + x) * 4;
    q[0] = (unsigned char)r; q[1] = (unsigned char)g; q[2] = (unsigned char)b; q[3] = (unsigned char)a;
  }
}
static int at(int x, int y, int c) { return px[(y * W + x) * 4 + c]; }

static void gold_letters_on_black_keep_their_colour(void) {
  fill(0, 0, W, H, 0, 0, 0, 255);
  fill(40, 20, 90, 60, 220, 170, 130, 255);
  CHECK_EQ(logobox_clear(px, W, H, W * 4), LOGOBOX_CLEARED);
  CHECK_EQ(at(5, 5, 3), 0);
  CHECK_EQ(at(60, 40, 3), 255);
  CHECK_EQ(at(60, 40, 0), 220);
  CHECK_EQ(at(60, 40, 2), 130);
}
static void black_letters_on_white_stay_black(void) {
  fill(0, 0, W, H, 255, 255, 255, 255);
  fill(40, 20, 90, 60, 0, 0, 0, 255);
  CHECK_EQ(logobox_clear(px, W, H, W * 4), LOGOBOX_CLEARED);
  CHECK_EQ(at(5, 5, 3), 0);
  CHECK_EQ(at(60, 40, 0), 0);
  CHECK_EQ(at(60, 40, 3), 255);
}
static void cut_out_is_untouched(void) {
  fill(0, 0, W, H, 0, 0, 0, 0);
  fill(40, 20, 90, 60, 10, 10, 10, 255);
  CHECK_EQ(logobox_clear(px, W, H, W * 4), LOGOBOX_NO);
  CHECK_EQ(at(60, 40, 0), 10);
}
static void coloured_box_is_design(void) {
  fill(0, 0, W, H, 200, 10, 20, 255);
  fill(40, 20, 90, 60, 255, 255, 255, 255);
  CHECK_EQ(logobox_clear(px, W, H, W * 4), LOGOBOX_NO);
  CHECK_EQ(at(5, 5, 3), 255);
}
static void uneven_background_is_left_as_it_is(void) {
  for (int x = 0; x < W; x++) fill(x, 0, x + 1, H, x, x, x, 255);
  CHECK_EQ(logobox_clear(px, W, H, W * 4), LOGOBOX_KEPT);
  CHECK_EQ(at(5, 5, 3), 255);
}
// "O Meu Primo Vinny" (#85): dark letters over a dark block with light letters in it.
static void letters_over_a_block(int inside) {
  fill(0, 0, W, H, 0, 0, 0, 0);
  for (int k = 0; k < 6; k++) fill(10 + k * 30, 4, 22 + k * 30, 28, 28, 27, 27, 255);
  fill(4, 34, 196, 78, 0, 0, 0, 255);
  for (int k = 0; k < 5; k++) fill(16 + k * 36, 40, 28 + k * 36, 72, inside, inside, inside, 255);
}
static void block_with_light_letters_stays_and_the_rest_turns_white(void) {
  letters_over_a_block(255);
  CHECK_EQ(logobox_inside(px, W, H, W * 4, 1), 1);
  CHECK_EQ(at(15, 10, 0), 255);   // a letter above
  CHECK_EQ(at(15, 10, 3), 255);
  CHECK_EQ(at(8, 38, 0), 0);      // the block
  CHECK_EQ(at(20, 50, 0), 255);   // a letter in it
  CHECK_EQ(at(2, 2, 3), 0);
}
static void block_is_only_marked_when_not_a_title_logo(void) {
  letters_over_a_block(255);
  CHECK_EQ(logobox_inside(px, W, H, W * 4, 0), 1);
  CHECK_EQ(at(15, 10, 0), 28);
}
static void block_without_light_letters_is_an_ordinary_dark_logo(void) {
  letters_over_a_block(30);
  CHECK_EQ(logobox_inside(px, W, H, W * 4, 1), 0);
  CHECK_EQ(at(15, 10, 0), 28);
}
static void light_letters_over_a_block_are_untouched(void) {
  letters_over_a_block(255);
  for (int k = 0; k < 6; k++) fill(10 + k * 30, 4, 22 + k * 30, 28, 250, 250, 250, 255);
  fill(4, 34, 196, 50, 200, 200, 200, 255);
  CHECK_EQ(logobox_inside(px, W, H, W * 4, 1), 0);
}
// Two bars, one above the other, and a dark word beside them: both keep their letters.
static void two_blocks_both_keep_their_letters(void) {
  fill(0, 0, W, H, 0, 0, 0, 0);
  for (int b = 0; b < 2; b++) {
    fill(4, 2 + b * 40, 150, 36 + b * 40, 0, 0, 0, 255);
    for (int k = 0; k < 4; k++) fill(16 + k * 34, 8 + b * 40, 28 + k * 34, 30 + b * 40, 255, 255, 255, 255);
  }
  fill(160, 10, 190, 60, 20, 20, 20, 255);
  CHECK_EQ(logobox_inside(px, W, H, W * 4, 1), 1);
  CHECK_EQ(at(8, 5, 0), 0);
  CHECK_EQ(at(8, 45, 0), 0);
  CHECK_EQ(at(20, 60, 0), 255);
  CHECK_EQ(at(170, 30, 0), 255);
}
// Dune: a black disc with light letters in it, and light letters beside it.
static void a_disc_with_light_letters_is_shown_as_it_is(void) {
  fill(0, 0, W, H, 0, 0, 0, 0);
  for (int y = 0; y < H; y++) for (int x = 60; x < 140; x++)
    if ((x - 100) * (x - 100) + (y - 40) * (y - 40) < 38 * 38) fill(x, y, x + 1, y + 1, 0, 0, 0, 255);
  fill(80, 30, 90, 50, 230, 225, 220, 255);
  fill(105, 25, 120, 50, 230, 225, 220, 255);
  fill(10, 30, 24, 50, 170, 150, 140, 255);
  CHECK_EQ(logobox_inside(px, W, H, W * 4, 1), 1);
  CHECK_EQ(at(100, 10, 0), 0);
  CHECK_EQ(at(12, 32, 0), 170);
}
// The same disc over a line of black letters: they would be lost on a dark background, so the logo is painted.
static void black_letters_beside_the_disc_still_turn_white(void) {
  fill(0, 0, W, H, 0, 0, 0, 0);
  for (int y = 0; y < H; y++) for (int x = 60; x < 140; x++)
    if ((x - 100) * (x - 100) + (y - 40) * (y - 40) < 38 * 38) fill(x, y, x + 1, y + 1, 0, 0, 0, 255);
  fill(80, 25, 120, 50, 230, 225, 220, 255);
  for (int i = 0; i < 4; i++) { fill(4 + i * 14, 20, 14 + i * 14, 60, 10, 10, 10, 255); fill(142 + i * 14, 20, 152 + i * 14, 60, 10, 10, 10, 255); }
  CHECK_EQ(logobox_inside(px, W, H, W * 4, 1), 0);
}
// A dark word with a few light scratches (Once Upon a Time in the West) needs the paint.
static void a_few_light_scratches_are_not_lettering(void) {
  fill(0, 0, W, H, 0, 0, 0, 0);
  for (int i = 0; i < 6; i++) { fill(10 + i * 30, 10, 34 + i * 30, 70, 60, 20, 20, 255); fill(12 + i * 30, 12, 14 + i * 30, 60, 210, 200, 190, 255); }
  CHECK_EQ(logobox_inside(px, W, H, W * 4, 1), 0);
}
int main(void) {
  RUN(a_disc_with_light_letters_is_shown_as_it_is);
  RUN(black_letters_beside_the_disc_still_turn_white);
  RUN(a_few_light_scratches_are_not_lettering);
  RUN(block_with_light_letters_stays_and_the_rest_turns_white);
  RUN(two_blocks_both_keep_their_letters);
  RUN(block_is_only_marked_when_not_a_title_logo);
  RUN(block_without_light_letters_is_an_ordinary_dark_logo);
  RUN(light_letters_over_a_block_are_untouched);
  RUN(gold_letters_on_black_keep_their_colour);
  RUN(black_letters_on_white_stay_black);
  RUN(cut_out_is_untouched);
  RUN(coloured_box_is_design);
  RUN(uneven_background_is_left_as_it_is);
  return T_END("logobox");
}
