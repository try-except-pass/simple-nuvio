// The compressor against a reader written separately from the format's description (etc2_read.h).
#include "t.h"
#include "etc2.h"
#include "etc2_read.h"
#include <stdlib.h>
#include <string.h>
#define W 64
#define H 48
static unsigned char px[W * H * 4], back[W * H * 4], code[W * H];
static double run(int w, int h) {
  etc2OutOfRange = 0;
  memset(code, 0xee, sizeof code);
  double told = etc2_encode(px, w, h, w * 4, code);
  etc2_read(code, w, h, back);
  CHECK_EQ(etc2OutOfRange, 0);
  CHECK_EQ(code[etc2_bytes(w, h)], 0xee);   // not a byte past its size
  return told;
}
static int worst(int w, int h) {
  int most = 0;
  for (int i = 0; i < w * h * 4; i++) if (i % 4 != 3 && abs(px[i] - back[i]) > most) most = abs(px[i] - back[i]);
  return most;
}
static void set(int x, int y, int w, int r, int g, int b) {
  unsigned char *q = px + (y * w + x) * 4;
  q[0] = (unsigned char)r; q[1] = (unsigned char)g; q[2] = (unsigned char)b; q[3] = 255;
}
static void sizes_round_up_to_blocks(void) {
  CHECK_EQ(etc2_bytes(1280, 720), 460800);
  CHECK_EQ(etc2_bytes(1, 1), 8);
  CHECK_EQ(etc2_bytes(5, 4), 16);
}
// Seen from a sofa: the colour of each area of 16x16 against the real one.
static double farthestArea(void) {
  double most = 0;
  for (int by = 0; by < H; by += 16) for (int bx = 0; bx < W; bx += 16) for (int k = 0; k < 3; k++) {
    double off = 0;
    for (int y = by; y < by + 16; y++) for (int x = bx; x < bx + 16; x++) off += back[(y * W + x) * 4 + k] - px[(y * W + x) * 4 + k];
    if (off < 0) off = -off;
    if (off / 256 > most) most = off / 256;
  }
  return most;
}
static void every_flat_colour_stays_close(void) {
  double most = 0; int far = 0;
  for (int c = 0; c < 256; c++) {
    for (int y = 0; y < H; y++) for (int x = 0; x < W; x++) set(x, y, W, c, 255 - c, c / 2);
    run(W, H);
    if (farthestArea() > most) most = farthestArea();
    if (worst(W, H) > far) far = worst(W, H);
  }
  printf("  flat colours: area off by %.2f at most, a pixel by %d\n", most, far);
  CHECK(most <= 2.0);
  CHECK(far <= 7);
}
// The dark ramp behind a title, the slowest there is: no bands.
static void a_dark_ramp_has_no_bands(void) {
  for (int y = 0; y < H; y++) for (int x = 0; x < W; x++) set(x, y, W, 4 + x / 20, 6 + x / 16 + y / 24, 14 + x / 14);
  run(W, H);
  CHECK(worst(W, H) <= 5);
  CHECK(farthestArea() <= 1.0);
}
static void what_it_says_was_lost_is_what_was_lost(void) {
  double real = 0;
  srand(7);
  for (int i = 0; i < W * H * 4; i++) px[i] = i % 4 == 3 ? 255 : (unsigned char)((i / 16 % 5) * 40 + rand() % 60);
  double told = run(W, H);
  for (int i = 0; i < W * H * 4; i++) if (i % 4 != 3) real += (px[i] - back[i]) * (px[i] - back[i]);
  CHECK(told == real);
  CHECK(real > 0);
}
static void sizes_that_are_not_whole_blocks(void) {
  static const int S[][2] = {{1, 1}, {2, 3}, {5, 7}, {63, 45}, {37, 1}};
  for (int i = 0; i < 5; i++) {
    int w = S[i][0], h = S[i][1];
    for (int y = 0; y < h; y++) for (int x = 0; x < w; x++) set(x, y, w, 200, 40 + x / 2, 30);
    run(w, h);
    CHECK(worst(w, h) <= 8);
  }
}
static void black_and_white_edges_stay_sharp(void) {
  for (int y = 0; y < H; y++) for (int x = 0; x < W; x++) { int v = (x / 3 + y / 5) & 1 ? 255 : 0; set(x, y, W, v, v, v); }
  run(W, H);
  CHECK(worst(W, H) <= 90);
}
// Each pixel of the half is the mean of its four, at every place of the fast path and of the leftovers.
static void half_the_size_is_the_mean_of_four(void) {
  static unsigned char half[W * H];
  int bad = 0;
  srand(3);
  for (int i = 0; i < W * H * 4; i++) px[i] = (unsigned char)rand();
  for (int w = 2; w <= 22; w += 2) {
    etc2_half(px, w, 6, W * 4, half);
    for (int y = 0; y < 3; y++) for (int x = 0; x < w / 2; x++) for (int c = 0; c < 4; c++) {
      const unsigned char *q = px + y * 2 * W * 4 + x * 8 + c;
      if (half[(y * (w / 2) + x) * 4 + c] != (q[0] + q[4] + q[W * 4] + q[W * 4 + 4] + 2) / 4) bad++;
    }
  }
  CHECK_EQ(bad, 0);
}
int main(void) {
  RUN(half_the_size_is_the_mean_of_four);
  RUN(sizes_round_up_to_blocks);
  RUN(every_flat_colour_stays_close);
  RUN(a_dark_ramp_has_no_bands);
  RUN(what_it_says_was_lost_is_what_was_lost);
  RUN(sizes_that_are_not_whole_blocks);
  RUN(black_and_white_edges_stay_sharp);
  return T_END("etc2");
}
