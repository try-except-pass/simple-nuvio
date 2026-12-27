// Reads ETC2 RGB8 as a graphics chip does (ETC1 and planar blocks; the other two modes are never written).
// Written from the format's description, not from the encoder, so that a mistake in one shows in the other.
#include <stdint.h>
static int etc2OutOfRange;   // blocks of the two modes the encoder must not write
static int e2c(int v) { return v < 0 ? 0 : v > 255 ? 255 : v; }
static unsigned e2b(uint64_t v, int hi, int lo) { return (unsigned)(v >> lo & ((1ull << (hi - lo + 1)) - 1)); }
static void etc2_read(const unsigned char *in, int w, int h, unsigned char *rgba) {
  static const int T[8][4] = {{2, 8, -2, -8}, {5, 17, -5, -17}, {9, 29, -9, -29}, {13, 42, -13, -42},
                              {18, 60, -18, -60}, {24, 80, -24, -80}, {33, 106, -33, -106}, {47, 183, -47, -183}};
  for (int by = 0; by < h; by += 4) for (int bx = 0; bx < w; bx += 4) {
    uint64_t v = 0;
    for (int i = 0; i < 8; i++) v = v << 8 | *in++;
    int c[2][3], isPlanar = 0;
    for (int k = 0; k < 3; k++) {
      int at = 63 - 8 * k;
      if (e2b(v, 33, 33)) {
        int a = (int)e2b(v, at, at - 4), d = (int)e2b(v, at - 5, at - 7), z;
        if (d > 3) d -= 8;
        z = a + d;
        if (z < 0 || z > 31) { if (k == 2) isPlanar = 1; else etc2OutOfRange++; z = 0; }
        c[0][k] = a << 3 | a >> 2; c[1][k] = z << 3 | z >> 2;
      } else { c[0][k] = (int)e2b(v, at, at - 3) * 17; c[1][k] = (int)e2b(v, at - 4, at - 7) * 17; }
    }
    int O[3], H[3], V[3];
    if (isPlanar) {
      int ro = e2b(v, 62, 57), go = e2b(v, 56, 56) << 6 | e2b(v, 54, 49);
      int bo = e2b(v, 48, 48) << 5 | e2b(v, 44, 43) << 3 | e2b(v, 41, 39);
      int rh = e2b(v, 38, 34) << 1 | e2b(v, 32, 32), gh = e2b(v, 31, 25), bh = e2b(v, 24, 19);
      int rv = e2b(v, 18, 13), gv = e2b(v, 12, 6), bv = e2b(v, 5, 0);
      O[0] = ro << 2 | ro >> 4; O[1] = go << 1 | go >> 6; O[2] = bo << 2 | bo >> 4;
      H[0] = rh << 2 | rh >> 4; H[1] = gh << 1 | gh >> 6; H[2] = bh << 2 | bh >> 4;
      V[0] = rv << 2 | rv >> 4; V[1] = gv << 1 | gv >> 6; V[2] = bv << 2 | bv >> 4;
    }
    for (int x = 0; x < 4; x++) for (int y = 0; y < 4; y++) {
      if (bx + x >= w || by + y >= h) continue;
      unsigned char *q = rgba + ((size_t)(by + y) * w + bx + x) * 4;
      int i = x * 4 + y, half = e2b(v, 32, 32) ? y >= 2 : x >= 2;
      int m = T[half ? e2b(v, 36, 34) : e2b(v, 39, 37)][(v >> (i + 16) & 1) * 2 + (v >> i & 1)];
      for (int k = 0; k < 3; k++)
        q[k] = (unsigned char)(isPlanar ? e2c((x * (H[k] - O[k]) + y * (V[k] - O[k]) + 4 * O[k] + 2) >> 2) : e2c(c[half][k] + m));
      q[3] = 255;
    }
  }
}
