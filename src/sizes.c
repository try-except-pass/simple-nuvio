#include "sizes.h"
#include "gfx.h"
#include "layout.h"

typedef struct { float def, min, max; } Range;
typedef struct {
  const char *name;
  Range w, h, row;
  float rowDesign, wDesign;   // row and narrowest width the contents were drawn for
} Entry;

// Defaults: NuvioDesktop's sizes where it has the element (redesign-prep/sizes.md).
static const Entry LIST[SIZE_COUNT] = {
  [SIZE_SOURCES]    = { "sources",      { 616, 480, 1200 }, { 1080, 540, 1080 }, {  84, 67, 140 }, 112,  820 },
  [SIZE_TRACKS]     = { "tracks",       { 540, 420, 1100 }, { 1080, 540, 1080 }, {  66, 53, 110 },  88,  720 },
  [SIZE_EPISODES]   = { "episodes",     { 616, 480, 1200 }, { 1080, 540, 1080 }, { 120, 96, 200 }, 160,  820 },
  [SIZE_CONTINUE]   = { "continue",     { 1344, 896, 1792 }, { 0, 0, 0 },        { 500, 370, 660 }, 414, 1120 },
  [SIZE_CLOCK]      = { "clock",        { 0, 0, 0 }, { 0, 0, 0 },                {  64, 48, 112 },  56,    0 },
  [SIZE_PAUSE_PILL] = { "pause bubble", { 0, 0, 0 }, { 0, 0, 0 },                {  84, 56, 168 },  56,    0 },
};

static struct { float w, h, row; } chosen[SIZE_COUNT];   // 0 = the default

static float pick(float v, Range r) {
  if (v <= 0.0f) return r.def;
  return v < r.min ? r.min : v > r.max ? r.max : v;
}

void size_set(SizeId id, float w, float h, float row) {
  if (id <= SIZE_NONE || id >= SIZE_COUNT) return;
  chosen[id].w = w; chosen[id].h = h; chosen[id].row = row;
}

void size_get(SizeId id, float *w, float *h, float *row) {
  const Entry *e = &LIST[id];
  float vw = pick(chosen[id].w, e->w), vh = pick(chosen[id].h, e->h);
  // A box cannot be larger than the screen, less the island's margins.
  float mw = NV_TELA_BASE_W - 2.0f * NV_ILHA_MARGEM_D * gfx_escala_ui();
  float mh = NV_TELA_BASE_H - 2.0f * NV_ILHA_Y * gfx_escala_ui();
  if (w) *w = vw > mw ? mw : vw;
  if (h) *h = vh > mh ? mh : vh;
  if (row) *row = pick(chosen[id].row, e->row);
}

float size_factor(SizeId id) {
  const Entry *e;
  float w, row, f;
  if (id <= SIZE_NONE || id >= SIZE_COUNT) return gfx_escala_ui();
  e = &LIST[id];
  size_get(id, &w, 0, &row);
  f = row / e->rowDesign;
  // Contents never leave their box: a narrow panel holds smaller contents.
  if (e->wDesign > 0.0f && f > w / e->wDesign) f = w / e->wDesign;
  return f;
}

float size_k(SizeId id) { return size_factor(id) / gfx_escala_ui(); }

float size_width(SizeId id) {
  float w;
  size_get(id, &w, 0, 0);
  return w / size_factor(id);
}

float size_height(SizeId id) {
  float h;
  size_get(id, 0, &h, 0);
  return h / size_factor(id);
}
