// See logobox.h.
#include "logobox.h"
#include "layout.h"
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

static int light(const unsigned char *q) { return (q[0] * 299 + q[1] * 587 + q[2] * 114) / 1000; }
// Dark and nearly without colour, by the same measure that has a logo painted white (tex_marca_escura), with holes.
static int darkCutOut(const unsigned char *rgba, int w, int h, int pitch) {
  long all = 0, n = 0, sum = 0, colour = 0;
  for (int y = 0; y < h; y += 4) for (int x = 0; x < w; x += 4) {
    const unsigned char *q = rgba + (size_t)y * pitch + (size_t)x * 4;
    int hi = q[0] > q[1] ? q[0] : q[1], lo = q[0] < q[1] ? q[0] : q[1];
    all++;
    if (q[3] < OPAQUE) continue;
    if (q[2] > hi) hi = q[2];
    if (q[2] < lo) lo = q[2];
    n++; sum += light(q); colour += hi - lo;
  }
  return n && n * 10 < all * 9 && sum / n < NV_LOGO_LUM_MIN && colour / n < NV_LOGO_CROMA_MAX;
}
#define BLOCKS 6   // each is a sixth of the picture at least
int logobox_inside(unsigned char *rgba, int w, int h, int pitch, int paint) {
  int *stack, box[BLOCKS][4], found = 0;
  long darkAll = 0, darkLit = 0;   // dark pixels, and those in a piece with light lettering of its own
  unsigned char *seen;
  if (!rgba || w < 16 || h < 16 || !darkCutOut(rgba, w, h, pitch)) return 0;
  seen = calloc((size_t)w, (size_t)h);
  stack = malloc(sizeof *stack * (size_t)w * (size_t)h);
  // Each piece of the logo in turn: the full rectangles, dark with light lettering in them, are its blocks.
  for (int start = 0; seen && stack && start < w * h; start++) {
    long n = 0, bright = 0, dark = 0, area;
    int top = 0, x0 = w, x1 = 0, y0 = h, y1 = 0;
    if (seen[start] || rgba[(size_t)(start / w) * pitch + (size_t)(start % w) * 4 + 3] < OPAQUE) continue;
    seen[start] = 1; stack[top++] = start;
    while (top) {
      const int at = stack[--top], x = at % w, y = at / w, v = light(rgba + (size_t)y * pitch + (size_t)x * 4);
      const int next[4] = { x > 0 ? at - 1 : -1, x < w - 1 ? at + 1 : -1, y > 0 ? at - w : -1, y < h - 1 ? at + w : -1 };
      n++; bright += v >= 160; dark += v < NV_LOGO_LUM_MIN;
      if (x < x0) x0 = x;
      if (x > x1) x1 = x;
      if (y < y0) y0 = y;
      if (y > y1) y1 = y;
      for (int k = 0; k < 4; k++)
        if (next[k] >= 0 && !seen[next[k]] && rgba[(size_t)(next[k] / w) * pitch + (size_t)(next[k] % w) * 4 + 3] >= OPAQUE) {
          seen[next[k]] = 1; stack[top++] = next[k];
        }
    }
    darkAll += dark;
    if (bright * 100 >= n * 10 && dark * 100 >= n * 20) darkLit += dark;
    area = (long)(x1 - x0 + 1) * (y1 - y0 + 1);
    // A sixth of the picture at least: the bar of a letter is a full rectangle too, but small and all of one colour.
    if (found < BLOCKS && n * 10 >= area * 9 && area * 6 >= (long)w * h && bright * 100 >= n * 8 && dark * 100 >= n * 20) {
      box[found][0] = x0; box[found][1] = y0; box[found][2] = x1; box[found][3] = y1; found++;
    }
  }
  free(seen); free(stack);
  for (int y = 0; found && paint && y < h; y++) for (int x = 0; x < w; x++) {
    unsigned char *q = rgba + (size_t)y * pitch + (size_t)x * 4;
    int inside = 0;
    // one pixel round a block is its own soft edge
    for (int k = 0; k < found && !inside; k++)
      inside = x >= box[k][0] - 1 && x <= box[k][2] + 1 && y >= box[k][1] - 1 && y <= box[k][3] + 1;
    if (inside) continue;
    q[0] = q[1] = q[2] = 255;
  }
  // Any other shape: only when hardly any dark lettering is left without light of its own, which nobody would see.
  return found > 0 || (darkAll > 0 && darkLit * 100 >= darkAll * 85);
}
