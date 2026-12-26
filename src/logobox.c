// See logobox.h.
#include "logobox.h"
#include <stdlib.h>

#define OPAQUE 200
#define FLAT 20        // how far an edge pixel may be from the background's colour (JPEG noise)
#define NEAR 10        // closer than this is background
#define FAR 58         // from here on it is lettering; between the two, the soft edge of a letter

static int apart(const unsigned char *q, const int *bg) {
  int d = 0;
  for (int c = 0; c < 3; c++) { int k = abs(q[c] - bg[c]); if (k > d) d = k; }
  return d;
}

int logobox_clear(unsigned char *rgba, int w, int h, int pitch) {
  long all = 0, solid = 0, sum[3] = { 0, 0, 0 }, edge = 0, flat = 0, letters = 0;
  int bg[3], hi, lo;
  if (!rgba || w < 16 || h < 16) return LOGOBOX_NO;
  for (int y = 0; y < h; y += 2) for (int x = 0; x < w; x += 2) {
    all++;
    if (rgba[(size_t)y * pitch + (size_t)x * 4 + 3] >= OPAQUE) solid++;
  }
  // Cut-out logos measured 0.28 to 0.47 of the picture opaque, one on a box 1.00.
  if (solid * 10 < all * 9) return LOGOBOX_NO;
  // The background is the most common colour of the outline; a frame drawn there is the minority.
  { int count[16] = { 0 }, best = 0;
    for (int pass = 0; pass < 3; pass++) {
      for (int i = 0; i < 2 * (w + h); i++) {
        int x = i < 2 * w ? i % w : i < 2 * w + h ? 0 : w - 1;
        int y = i < w ? 0 : i < 2 * w ? h - 1 : (i - 2 * w) % h;
        const unsigned char *q = rgba + (size_t)y * pitch + (size_t)x * 4;
        int light;
        if (q[3] < OPAQUE) continue;
        light = (q[0] * 2 + q[1] * 5 + q[2]) / 8;
        if (pass == 0) count[light >> 4]++;
        else if (pass == 1) {
          if ((light >> 4) == best) { for (int c = 0; c < 3; c++) sum[c] += q[c]; edge++; }
        } else { edge++; if (apart(q, bg) <= FLAT) flat++; }
      }
      if (pass == 0) { for (int k = 1; k < 16; k++) if (count[k] > count[best]) best = k; }
      else if (pass == 1) {
        if (!edge) return LOGOBOX_KEPT;
        for (int c = 0; c < 3; c++) bg[c] = (int)(sum[c] / edge);
        edge = 0;
      }
    } }
  hi = bg[0] > bg[1] ? bg[0] : bg[1]; if (bg[2] > hi) hi = bg[2];
  lo = bg[0] < bg[1] ? bg[0] : bg[1]; if (bg[2] < lo) lo = bg[2];
  if (hi - lo >= 45) return LOGOBOX_NO;
  if (flat * 10 < edge * 8) return LOGOBOX_KEPT;
  all = 0;
  for (int y = 0; y < h; y += 2) for (int x = 0; x < w; x += 2) {
    all++;
    if (apart(rgba + (size_t)y * pitch + (size_t)x * 4, bg) >= FAR) letters++;
  }
  // Nearly nothing or nearly everything left: it was not lettering on a background.
  if (letters * 100 < all * 2 || letters * 100 > all * 80) return LOGOBOX_KEPT;
  for (int y = 0; y < h; y++) {
    unsigned char *q = rgba + (size_t)y * pitch;
    for (int x = 0; x < w; x++, q += 4) {
      int d = apart(q, bg), a;
      if (d <= NEAR) { q[0] = q[1] = q[2] = q[3] = 0; continue; }
      if (d >= FAR) continue;
      a = (d - NEAR) * 255 / (FAR - NEAR);
      // the background's share leaves the colour too, or a dark or light rim stays round each letter
      for (int c = 0; c < 3; c++) {
        int v = bg[c] + (q[c] - bg[c]) * 255 / a;
        q[c] = (unsigned char)(v < 0 ? 0 : v > 255 ? 255 : v);
      }
      q[3] = (unsigned char)(q[3] * a / 255);
    }
  }
  return LOGOBOX_CLEARED;
}
