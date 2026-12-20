#ifndef NV_ATUALIZACAO_REGRAS_H
#define NV_ATUALIZACAO_REGRAS_H
// The updater's two decisions, pure (tests/logic/test_update.c).
#include <stdlib.h>
#include <string.h>

#define AT_REPO   "try-except-pass/nuvio-native-legacy-PT-PT"
#define AT_PAGINA "https://github.com/" AT_REPO "/releases"
#define AT_BASE   AT_PAGINA "/download/"

// "1.0.54" > "1.0.53"? Number by number; what is not a number counts as 0.
static inline int maisNova(const char *a, const char *b) {
  while (*a || *b) {
    long na = strtol(a, (char **)&a, 10), nb = strtol(b, (char **)&b, 10);
    if (na != nb) return na > nb;
    if (*a == '.') a++;
    if (*b == '.') b++;
    if (!*a && !*b) break;
    if ((*a && *a != '.' && (*a < '0' || *a > '9')) ||
        (*b && *b != '.' && (*b < '0' || *b > '9'))) break;
  }
  return 0;
}

// rede.c does not check certificates (old TVs cannot), so the release reply can be forged, and the address ends
// up inside a shell command and then gets installed: only this repository's release files, plain characters and a
// real sha256 pass.
static inline int anexoConfiavel(const char *url, const char *hash) {
  static const char OK[] = "abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789._-/:";
  return !strncmp(url, AT_BASE, sizeof AT_BASE - 1) && !strstr(url, "..") && strspn(url, OK) == strlen(url) &&
         strlen(hash) == 64 && strspn(hash, "0123456789abcdef") == 64;
}

#endif
