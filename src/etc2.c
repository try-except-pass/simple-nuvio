#include "etc2.h"
#include <stdint.h>
#include <string.h>

// Two of the format's ways to describe a block of 4x4 are used, and the better one is kept:
//  - ETC1: two halves, each with one colour and four steps of brightness around it;
//  - planar: three corner colours with a smooth ramp between them. It is what keeps dark gradients free of steps.
//
// It runs for every picture read, on the TV's weak cores: eight pixels at a time, with the compiler's own vectors (NEON
// there, SSE on a PC, so the tests run the same code). Pixel k of a block is at x = k / 4, y = k % 4, as in the format.
typedef int16_t V8 __attribute__((vector_size(16)));
typedef int32_t V4 __attribute__((vector_size(16)));
#define PICK8(a, b, ...) ((V8)__builtin_shufflevector(a, b, __VA_ARGS__))
#define ALL(v) ((V8){0} + (int16_t)(v))

#ifndef ETC2_SMOOTH
#define ETC2_SMOOTH 200   // the squared error of a block up to which a ramp is good enough: 2 of 255 a channel
#endif
#define ETC2_EDGE 1200   // the squared error of a block from which the other way of halving it is tried too

static const int16_t STEP[8][2] = {{2, 8}, {5, 17}, {9, 29}, {13, 42}, {18, 60}, {24, 80}, {33, 106}, {47, 183}};

typedef struct {
  V8 c[2][2][3];     // [way of halving][half][channel]: side by side (0) keeps the order of the format, one over the other (1)
  int sum[2][2][3];
} Block;

size_t etc2_bytes(int w, int h) { return (size_t)((w + 3) / 4) * (size_t)((h + 3) / 4) * 8; }

static inline int add4(V4 v) { return v[0] + v[1] + v[2] + v[3]; }
static inline V8 clamp255(V8 v) {
  v &= (V8)(v > 0);
  V8 over = (V8)(v > 255);
  return (v & ~over) | (over & 255);
}
// The sum of the squares of eight values, and of eight products.
static inline V4 dot(V8 a, V8 b) {
  V4 p = (V4)a, q = (V4)b;
  return (p >> 16) * (q >> 16) + ((p << 16) >> 16) * ((q << 16) >> 16);
}

static void split(const unsigned char *const row[4], Block *b) {
  V4 r[4], t[4], col[4];
  for (int y = 0; y < 4; y++) memcpy(&r[y], row[y], 16);
  t[0] = __builtin_shufflevector(r[0], r[1], 0, 4, 1, 5); t[1] = __builtin_shufflevector(r[2], r[3], 0, 4, 1, 5);
  t[2] = __builtin_shufflevector(r[0], r[1], 2, 6, 3, 7); t[3] = __builtin_shufflevector(r[2], r[3], 2, 6, 3, 7);
  col[0] = __builtin_shufflevector(t[0], t[1], 0, 1, 4, 5); col[1] = __builtin_shufflevector(t[0], t[1], 2, 3, 6, 7);
  col[2] = __builtin_shufflevector(t[2], t[3], 0, 1, 4, 5); col[3] = __builtin_shufflevector(t[2], t[3], 2, 3, 6, 7);
  for (int s = 0; s < 2; s++) {
    V8 p = (V8)col[s * 2], q = (V8)col[s * 2 + 1];
    V8 rg = PICK8(p, q, 0, 2, 4, 6, 8, 10, 12, 14), ba = PICK8(p, q, 1, 3, 5, 7, 9, 11, 13, 15);
    b->c[0][s][0] = rg & 255; b->c[0][s][1] = (rg >> 8) & 255; b->c[0][s][2] = ba & 255;
  }
  for (int k = 0; k < 3; k++) {
    V8 p = b->c[0][0][k], q = b->c[0][1][k];
    b->c[1][0][k] = PICK8(p, q, 0, 1, 4, 5, 8, 9, 12, 13);
    b->c[1][1][k] = PICK8(p, q, 2, 3, 6, 7, 10, 11, 14, 15);
    V8 pairs = PICK8(p, q, 0, 2, 4, 6, 8, 10, 12, 14) + PICK8(p, q, 1, 3, 5, 7, 9, 11, 13, 15);
    int lt = pairs[0] + pairs[2], lb = pairs[1] + pairs[3], rt = pairs[4] + pairs[6], rb = pairs[5] + pairs[7];
    b->sum[0][0][k] = lt + lb; b->sum[0][1][k] = rt + rb;
    b->sum[1][0][k] = lt + rt; b->sum[1][1][k] = lb + rb;
  }
}

// The step table for one half around `base`, and which step each pixel takes. Returns the squared error, clamping included.
static int fitHalf(const V8 *px, const int *base, int *table, unsigned *big, unsigned *neg) {
  static const V8 BIT = {1, 2, 4, 8, 16, 32, 64, 128};
  V8 sum = px[0] + px[1] + px[2] - (int16_t)(base[0] + base[1] + base[2]);
  V8 minus = (V8)(sum < 0), away = (sum ^ minus) - minus;
  V8 m = PICK8(away, away, 4, 5, 6, 7, 0, 1, 2, 3);
  int first = 0, best = 0, bestErr = 0x7fffffff, far;
  m = (away & (V8)(away > m)) | (m & ~(V8)(away > m));
  far = m[0]; for (int i = 1; i < 4; i++) if (m[i] > far) far = m[i];
  // Every step moves the three channels together: only the mean difference counts, here times three. The table that wins
  // is the first whose big step reaches the farthest pixel, or one of the two before it.
  while (first < 7 && STEP[first][1] * 3 < far) first++;
  for (int t = first > 2 ? first - 2 : 0; t <= first; t++) {
    V8 p = away - (int16_t)(STEP[t][0] * 3), q = away - (int16_t)(STEP[t][1] * 3);
    V8 np = (V8)(p < 0), nq = (V8)(q < 0), nearer;
    p = (p ^ np) - np; q = (q ^ nq) - nq; nearer = (V8)(p < q);
    p = (p & nearer) | (q & ~nearer);
    int e = add4(dot(p, p));
    if (e < bestErr) { bestErr = e; best = t; }
  }
  *table = best;
  V8 far8 = (V8)(away * 2 > (int16_t)((STEP[best][0] + STEP[best][1]) * 3));
  V8 step = (ALL(STEP[best][1]) & far8) | (ALL(STEP[best][0]) & ~far8);
  step = (step ^ minus) - minus;
  V4 err = {0};
  for (int k = 0; k < 3; k++) { V8 d = clamp255(step + (int16_t)base[k]) - px[k]; err += dot(d, d); }
  V4 bits = dot((far8 & BIT), ALL(1)), signs = dot((minus & BIT), ALL(1));
  *big = (unsigned)add4(bits); *neg = (unsigned)add4(signs);
  return add4(err);
}

// The bits of a half, back in the order of the format.
static uint32_t inOrder(int flip, unsigned a, unsigned b) {
  if (!flip) return a | b << 8;
  #define TWO(v, i) ((v) >> (i) * 2 & 3u)
  return TWO(a, 0) | TWO(b, 0) << 2 | TWO(a, 1) << 4 | TWO(b, 1) << 6 | TWO(a, 2) << 8 | TWO(b, 2) << 10 |
         TWO(a, 3) << 12 | TWO(b, 3) << 14;
  #undef TWO
}

static int halves(const Block *b, int flip, uint64_t *out) {
  const int (*sum)[3] = b->sum[flip];
  int q[2][3], base[2][3], diff = 1, table[2], err;
  unsigned big[2], neg[2];
  for (int s = 0; s < 2; s++) for (int k = 0; k < 3; k++) q[s][k] = (sum[s][k] * 31 + 1020) / 2040;
  for (int k = 0; k < 3; k++) { int d = q[1][k] - q[0][k]; if (d < -4 || d > 3) diff = 0; }
  for (int s = 0; s < 2; s++) for (int k = 0; k < 3; k++) {
    if (!diff) q[s][k] = (sum[s][k] * 15 + 1020) / 2040;
    base[s][k] = diff ? q[s][k] << 3 | q[s][k] >> 2 : q[s][k] * 17;
  }
  err = fitHalf(b->c[flip][0], base[0], &table[0], &big[0], &neg[0]);
  err += fitHalf(b->c[flip][1], base[1], &table[1], &big[1], &neg[1]);
  uint32_t high = 0;
  for (int k = 0; k < 3; k++)
    high |= (uint32_t)(diff ? q[0][k] << 3 | ((q[1][k] - q[0][k]) & 7) : q[0][k] << 4 | q[1][k]) << (24 - 8 * k);
  high |= (uint32_t)table[0] << 5 | (uint32_t)table[1] << 2 | (uint32_t)diff << 1 | (uint32_t)flip;
  *out = (uint64_t)high << 32 | inOrder(flip, neg[0], neg[1]) << 16 | inOrder(flip, big[0], big[1]);
  return err;
}

static int etc1(const Block *b, uint64_t *out) {
  int64_t even[2] = {0, 0};
  // The halves with the least variation are the ones whose sums have the largest squares: the rest is the same in both.
  for (int f = 0; f < 2; f++) for (int s = 0; s < 2; s++) for (int k = 0; k < 3; k++)
    even[f] += b->sum[f][s][k] * b->sum[f][s][k];
  int flip = even[1] > even[0], err = halves(b, flip, out);
  if (err > ETC2_EDGE) {
    uint64_t other;
    int e = halves(b, !flip, &other);
    if (e < err) { err = e; *out = other; }
  }
  return err;
}

// Least squares of v = o + x*h + y*v over the block; O, H (x = 4) and V (y = 4) are the three stored colours.
// The stored colours have 6 or 7 bits: a very slow ramp would show as bands. Each corner rounds by a share that depends on
// where it is, the same for the four blocks that meet there, so the bands become a grain too fine to see.
static const float SHARE[4][4] = {{0.03f, 0.53f, 0.16f, 0.66f}, {0.78f, 0.28f, 0.91f, 0.41f},
                                  {0.22f, 0.72f, 0.09f, 0.59f}, {0.97f, 0.47f, 0.84f, 0.34f}};
static int planar(const Block *b, int bx, int by, uint64_t *out) {
  static const V8 X[2] = {{0, 0, 0, 0, 1, 1, 1, 1}, {2, 2, 2, 2, 3, 3, 3, 3}}, Y = {0, 1, 2, 3, 0, 1, 2, 3};
  int o[3], h[3], v[3];
  V4 err = {0};
  for (int k = 0; k < 3; k++) {
    const V8 *p = b->c[0][0] + k, *q = b->c[0][1] + k;
    int sx = add4(dot(*p, X[0] * 2 - 3) + dot(*q, X[1] * 2 - 3)), sy = add4(dot(*p + *q, Y * 2 - 3));
    // slope = sx / 40 a pixel, value at the corner = mean - 1.5 * (both slopes)
    float gx = sx / 40.0f, gy = sy / 40.0f, c = (b->sum[0][0][k] + b->sum[0][1][k]) / 16.0f - 1.5f * (gx + gy);
    int top = k == 1 ? 127 : 63;
    float scale = top / 255.0f, val[3] = {c, c + 4 * gx, c + 4 * gy};
    int *dst[3] = {&o[k], &h[k], &v[k]};
    const float share[3] = {SHARE[by & 3][(bx + k) & 3], SHARE[by & 3][(bx + k + 1) & 3], SHARE[(by + 1) & 3][(bx + k) & 3]};
    for (int j = 0; j < 3; j++) {
      float f = val[j] * scale + share[j];
      *dst[j] = f < 0 ? 0 : f > top ? top : (int)f;
    }
    #define WIDE(q) (k == 1 ? (q) << 1 | (q) >> 6 : (q) << 2 | (q) >> 4)
    int O = WIDE(o[k]), dx = WIDE(h[k]) - O, dy = WIDE(v[k]) - O;
    #undef WIDE
    V8 down = Y * (int16_t)dy + (int16_t)(4 * O + 2);
    V8 d = clamp255((X[0] * (int16_t)dx + down) >> 2) - *p, e = clamp255((X[1] * (int16_t)dx + down) >> 2) - *q;
    err += dot(d, d) + dot(e, e);
  }
  // The spare bits make red and green look like an ordinary pair of colours and blue like an impossible one: that is how
  // the format says "planar".
  uint32_t hi = (uint32_t)o[0] << 25 | (uint32_t)(o[1] >> 6) << 24 | (uint32_t)(o[1] & 63) << 17 |
                (uint32_t)(o[2] >> 5) << 16 | (uint32_t)(o[2] >> 3 & 3) << 11 | (uint32_t)(o[2] & 7) << 7 |
                (uint32_t)(h[0] >> 1) << 2 | 2u | (uint32_t)(h[0] & 1);
  uint32_t lo = (uint32_t)h[1] << 25 | (uint32_t)h[2] << 19 | (uint32_t)v[0] << 13 | (uint32_t)v[1] << 6 | (uint32_t)v[2];
  hi |= (hi >> 26 & 1) << 31 | (hi >> 18 & 1) << 23;
  hi |= (hi >> 11 & 3) + (hi >> 8 & 3) >= 4 ? 7u << 13 : 1u << 10;
  *out = (uint64_t)hi << 32 | lo;
  return add4(err);
}

double etc2_encode(const unsigned char *rgba, int w, int h, int pitch, unsigned char *out) {
  double total = 0;
  for (int y = 0; y < h; y += 4) {
    double line = 0;
    for (int x = 0; x < w; x += 4) {
      Block b;
      uint64_t code, other;
      const unsigned char *row[4];
      unsigned char edge[4][16];
      for (int j = 0; j < 4; j++) {
        row[j] = rgba + (size_t)(y + j < h ? y + j : h - 1) * pitch + (size_t)x * 4;
        if (x + 4 > w) {   // the last column repeats to fill the block
          for (int i = 0; i < 4; i++) memcpy(edge[j] + i * 4, row[j] + (x + i < w ? i : w - 1 - x) * 4, 4);
          row[j] = edge[j];
        }
      }
      split(row, &b);
      int err = planar(&b, x / 4, y / 4, &code);
      if (err > ETC2_SMOOTH) {
        int e = etc1(&b, &other);
        if (e < err) { err = e; code = other; }
      }
      line += err;
      for (int i = 0; i < 8; i++) *out++ = (unsigned char)(code >> (56 - 8 * i));
    }
    total += line;
  }
  return total;
}

void etc2_half(const unsigned char *rgba, int w, int h, int pitch, unsigned char *out) {
  typedef uint32_t U4 __attribute__((vector_size(16)));
  for (int y = 0; y < h; y += 2, out += (size_t)(w / 2) * 4) {
    const unsigned char *r[2] = {rgba + (size_t)y * pitch, rgba + (size_t)(y + 1) * pitch};
    int x = 0;
    for (; x + 8 <= w; x += 8) {   // two channels in each half of a word: the sum of four never reaches the other
      U4 a = {0}, b = {0};
      for (int k = 0; k < 2; k++) for (int j = 0; j < 2; j++) {
        U4 p;
        memcpy(&p, r[k] + (size_t)(x + j * 4) * 4, 16);
        U4 lo = p & 0x00ff00ff, hi = (p >> 8) & 0x00ff00ff;
        lo += __builtin_shufflevector(lo, lo, 1, 0, 3, 2); hi += __builtin_shufflevector(hi, hi, 1, 0, 3, 2);
        if (j) { a += __builtin_shufflevector((U4){0}, lo, 0, 1, 4, 6); b += __builtin_shufflevector((U4){0}, hi, 0, 1, 4, 6); }
        else { a += __builtin_shufflevector(lo, (U4){0}, 0, 2, 4, 5); b += __builtin_shufflevector(hi, (U4){0}, 0, 2, 4, 5); }
      }
      a = ((a + 0x00020002) >> 2) & 0x00ff00ff; b = ((b + 0x00020002) >> 2) & 0x00ff00ff;
      a |= b << 8;
      memcpy(out + (size_t)(x / 2) * 4, &a, 16);
    }
    for (; x < w; x += 2) for (int c = 0; c < 4; c++)
      out[(size_t)(x / 2) * 4 + c] = (unsigned char)((r[0][x * 4 + c] + r[0][x * 4 + 4 + c] + r[1][x * 4 + c] + r[1][x * 4 + 4 + c] + 2) >> 2);
  }
}
