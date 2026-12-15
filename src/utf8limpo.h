// A string cut in the middle of a character (snprintf into a small buffer, a byte-wise copy) is not valid
// UTF-8, and SDL_ttf draws the stray byte as a Latin-1 letter ("â", "Ã"): a random accented letter in a word.
// utf8_limpo returns `s` itself when it is valid, else a copy in `out` with the invalid bytes dropped.
#ifndef NV_UTF8LIMPO_H
#define NV_UTF8LIMPO_H
#include <stddef.h>

static inline int utf8_passo(const unsigned char *p) {   // bytes of the valid character at p, 0 when invalid
  int n = p[0] < 0x80 ? 1 : p[0] >= 0xC2 && p[0] <= 0xDF ? 2 : p[0] >= 0xE0 && p[0] <= 0xEF ? 3 : p[0] >= 0xF0 && p[0] <= 0xF4 ? 4 : 0;
  for (int i = 1; i < n; i++) if ((p[i] & 0xC0) != 0x80) return 0;   // also stops at the end of the string
  if (n >= 3 && ((p[0] == 0xE0 && p[1] < 0xA0) || (p[0] == 0xED && p[1] >= 0xA0) || (p[0] == 0xF0 && p[1] < 0x90) || (p[0] == 0xF4 && p[1] >= 0x90))) return 0;   // overlong, surrogate, past U+10FFFF
  return n;
}
static inline const char *utf8_limpo(const char *s, char *out, size_t cap) {
  const unsigned char *p = (const unsigned char *)s;
  size_t o = 0;
  int ok = 1;
  if (!s || !cap) return s;
  for (const unsigned char *q = p; *q; ) { int n = utf8_passo(q); if (!n) { ok = 0; break; } q += n; }
  if (ok) return s;
  while (*p && o + 4 + 3 < cap) {   // room for a whole character, the ellipsis and the end
    int n = utf8_passo(p);
    if (!n) { p++; continue; }
    for (int i = 0; i < n; i++) out[o++] = (char)p[i];
    p += n;
  }
  if (*p) { out[o++] = (char)0xE2; out[o++] = (char)0x80; out[o++] = (char)0xA6; }   // too long for `out`: cut at a character, marked with "…"
  out[o] = 0;
  return out;
}
#endif
