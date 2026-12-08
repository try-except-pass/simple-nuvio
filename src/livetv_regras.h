// Small pure helpers: movie/series type check and accent folding for search.
#ifndef NV_LIVETV_REGRAS_H
#define NV_LIVETV_REGRAS_H

#include <ctype.h>
#include <string.h>
#include <strings.h>

// Source preferences describe files for movies and episodes. Custom resources
// are not assumed to be VOD: live add-ons can use arbitrary resource names.
static inline int nv_tipo_vod(const char *tipo) {
  return tipo && (!strcasecmp(tipo, "movie") || !strcasecmp(tipo, "series"));
}

// Minusculas sem acento (Latin-1 em UTF-8: a acentuacao de pt/es/fr/ro/de),
// para "sportv" achar "SporTV" e "romania" achar "România". O resto passa como
// veio (cirilico, CJK): casa por igualdade de bytes.
static inline void nv_dobrar(const char *s, char *d, size_t n) {
  static const char *const MAPA_C3 =
    "aaaaaaaceeeeiiii" "dnooooo*ouuuuyts"   /* C3 80..9F (maiusculas) */
    "aaaaaaaceeeeiiii" "dnooooo/ouuuuyty";  /* C3 A0..BF (minusculas) */
  size_t u = 0;
  const unsigned char *p = (const unsigned char *)(s ? s : "");
  if (!n) return;
  while (*p && u + 1 < n) {
    if (p[0] == 0xC3 && p[1] >= 0x80 && p[1] <= 0xBF) { d[u++] = MAPA_C3[p[1] - 0x80]; p += 2; continue; }
    if (p[0] == 0xC4 || p[0] == 0xC5) {        // ă â ș ț ł ő...: a letra-base
      // U+0100..U+017F, a letra-base de cada um (gerado de NFD).
      static const char *const C4 = "aaaaaaccccccccddddeeeeeeeeeegggggggghhhhiiiiiiiiiiiijjkkklllllll";
      static const char *const C5 = "lllnnnnnnnnnoooooooorrrrrrssssssssttttttuuuuuuuuuuuuwwyyyzzzzzzs";
      int i = p[1] - 0x80;
      const char *m = p[0] == 0xC4 ? C4 : C5;
      d[u++] = (i >= 0 && i < 64) ? m[i] : '?';
      p += 2; continue;
    }
    if (*p == 0xC8 && (p[1] == 0x98 || p[1] == 0x99)) { d[u++] = 's'; p += 2; continue; }  // Ș ș
    if (*p == 0xC8 && (p[1] == 0x9A || p[1] == 0x9B)) { d[u++] = 't'; p += 2; continue; }  // Ț ț
    d[u++] = (char)tolower(*p);
    p++;
  }
  d[u] = 0;
}
#endif
