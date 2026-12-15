// The guide cards used to cut a long title with "..." ("4 / 19 · Home and Gallery: names on...").
// The card grows to the whole title instead, as far as the screen allows.
#ifndef NV_GUIACARTAO_H
#define NV_GUIACARTAO_H
#include "layout.h"
#include "text.h"

static inline float guia_cartao_larg(float w, TxtEstilo estilo, const char *titulo) {
  float need = (float)txt_largura(estilo, titulo) + 64.0f, max = NV_TELA_BASE_W - 64.0f;
  return need > w ? (need < max ? need : max) : w;
}
#endif
