// The bar under "OK longo termina" in the guides: it fills while OK is held and turns solid when
// the hold is long enough, so the person knows when to let go.
#ifndef NUVIO_GUIAOK_H
#define NUVIO_GUIAOK_H
#include "gfx.h"
#include "layout.h"
#include <SDL2/SDL.h>

static inline void guiaok_barra(float x, float y, float w, int segurado, Uint32 desde) {
  float p;
  if (!segurado) return;
  p = (float)(SDL_GetTicks() - desde) / (float)NV_HOLD_MS;
  if (p > 1.0f) p = 1.0f;
  gfx_cor((GfxRect){ x, y, w, 6.0f }, 0.5f, 1.0f, 1.0f, 1.0f, 0.14f);
  if (w * p >= 1.0f) gfx_cor((GfxRect){ x, y, w * p, 6.0f }, 0.5f, 1.0f, 1.0f, 1.0f, p >= 1.0f ? 1.0f : 0.65f);
}
#endif
