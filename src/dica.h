// Which key hints are only noise: OK selects, Back closes and arrows move
// everywhere. A hint stays when it tells of something else.
#ifndef NV_DICA_H
#define NV_DICA_H
#include "idioma.h"
#include <string.h>

static inline int dica_igual(const char *a, const char *pt) { return !strcmp(a, pt) || !strcmp(a, i18n(pt)); }

// 1 = leave this "key action" pair out.
static inline int dica_obvia(const char *tecla, const char *acao) {
  // Labels that say something OK or the arrows would not.
  static const char *const EXTRA[] = { "Fontes", "Maiúsculas", "na 1ª coluna move",
                                       "Só a fileira", "Bloco do addon", "Mover o bloco" };
  static const char *const KEYS[] = { "OK", "Voltar", "Setas", "↑ ↓", "← →" };
  for (int i = 0; i < (int)(sizeof EXTRA / sizeof *EXTRA); i++) if (dica_igual(acao, EXTRA[i])) return 0;
  for (int i = 0; i < (int)(sizeof KEYS / sizeof *KEYS); i++) if (dica_igual(tecla, KEYS[i])) return 1;
  return 0;
}
#endif
