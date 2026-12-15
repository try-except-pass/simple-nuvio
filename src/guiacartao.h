// The guide cards used to cut a long title with "..." ("4 / 19 · Home and Gallery: names on...").
// The card grows to the whole title instead, as far as the screen allows.
#ifndef NV_GUIACARTAO_H
#define NV_GUIACARTAO_H
#include "layout.h"
#include "text.h"
#include "idioma.h"
#include <math.h>
#include <stdio.h>

static inline float guia_cartao_larg(float w, TxtEstilo estilo, const char *titulo) {
  return fmaxf(w, fminf((float)txt_largura(estilo, titulo) + 64.0f, NV_TELA_BASE_W - 64.0f));
}
// "pos / total · name" into `out`, and the card width `*w` grown to hold it.
static inline void guia_cartao_titulo(char *out, size_t n, float *w, int pos, int total, const char *nome) {
  snprintf(out, n, "%d / %d · %s", pos, total, i18n(nome));
  *w = guia_cartao_larg(*w, TXT_PAINEL_TITULO, out);
}
#endif
