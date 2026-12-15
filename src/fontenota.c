#include "fontenota.h"
#include "linguas.h"
#include <ctype.h>
#include <string.h>
#include <strings.h>

// Fronteira de palavra: so letra/digito ASCII prende. Byte >= 0x80 (emoji,
// acento) conta como separador, para "🇬🇧English" casar "english".
static int prende(unsigned char c) { return c < 0x80 && isalnum(c); }

// Posicao do termo como palavra (sem caixa), a partir de `de`; NULL = nao ha.
static const char *palavraEm(const char *t, const char *de, const char *termo) {
  size_t n = strlen(termo);
  for (const char *q = de; *q; q++) {
    if (strncasecmp(q, termo, n)) continue;
    if (q > t && prende((unsigned char)q[-1])) continue;
    if (prende((unsigned char)q[n])) continue;
    return q;
  }
  return NULL;
}
typedef struct { const char *cod; const char *palavras[9]; const char *bandeiras[4]; } Lingua;
static const Lingua LINGUAS[] = {
  { "en", { "english", "eng", "ingles", "inglês", NULL }, { "GB", "US", NULL } },
  // "JAP"/"JP" (anime: "JAP+Sub", "Eng Jap"): amostra 2026-10-27, titulos japoneses com fonte etiquetada
  // 26 -> 35 de 35; 0 mudancas nas outras linguas (nenhum titulo nao japones tem o token).
  { "ja", { "japanese", "jpn", "japones", "japonês", "jap", "jp", NULL }, { "JP", NULL } },
  // Portugal e Brasil sao linhas separadas: preferencia "pt" (= Portugal) nao
  // aceita fonte "pt-br"/"dublado"/bandeira BR como audio em portugues.
  { "pt-pt", { "portuguese", "português", "portugues", "pt-pt", "ptpt", "european portuguese", NULL },
          { "PT", NULL } },
  { "pt-br", { "portuguese", "português", "portugues", "pt-br", "ptbr", "brazilian", "nacional", "dublado", NULL },
          { "BR", NULL } },
  { "es", { "spanish", "español", "espanol", "castellano", "latino", "doblado", "spa", NULL }, { "ES", "MX", NULL } },
  { "fr", { "french", "français", "francais", "truefrench", "vff", "fre", NULL }, { "FR", NULL } },
  { "de", { "german", "deutsch", "ger", NULL }, { "DE", NULL } },
  { "it", { "italian", "italiano", "ita", NULL }, { "IT", NULL } },
  { "ko", { "korean", "kor", NULL }, { "KR", NULL } },
  { "zh", { "chinese", "mandarin", "cantonese", NULL }, { "CN", "TW", "HK", NULL } },
  { "ru", { "russian", "rus", NULL }, { "RU", NULL } },
  { "hi", { "hindi", "hin", NULL }, { "IN", NULL } },
  { "ar", { "arabic", "ara", NULL }, { "SA", "AE", "EG", NULL } },
  { "da", { "danish", "dansk", "dan", NULL }, { "DK", NULL } },
  { "el", { "greek", "ell", "gre", NULL }, { "GR", NULL } },
  { "he", { "hebrew", "heb", NULL }, { "IL", NULL } },
  { "nl", { "dutch", "nederlands", "nld", "dut", NULL }, { "NL", NULL } },
  { "hu", { "hungarian", "magyar", "hun", NULL }, { "HU", NULL } },
  { "id", { "indonesian", "ind", NULL }, { "ID", NULL } },
  { "no", { "norwegian", "norsk", "nor", "nob", "nno", NULL }, { "NO", NULL } },
  { "pl", { "polish", "polski", "pol", NULL }, { "PL", NULL } },
  { "ro", { "romanian", "română", "romana", "ron", "rum", NULL }, { "RO", NULL } },
  { "sv", { "swedish", "svenska", "swe", NULL }, { "SE", NULL } },
  { "th", { "thai", "tha", NULL }, { "TH", NULL } },
  { "cs", { "czech", "čeština", "cestina", "ces", "cze", NULL }, { "CZ", NULL } },
  { "tr", { "turkish", "türkçe", "turkce", "tur", NULL }, { "TR", NULL } },
  { "uk", { "ukrainian", "ukr", NULL }, { "UA", NULL } },
  { "vi", { "vietnamese", "vie", NULL }, { "VN", NULL } },
  { "fi", { "finnish", "suomi", "fin", NULL }, { "FI", NULL } },
  // Amostra de fontes publicas (2026-10-27): filmes tamil/telugu/persa nunca casavam o audio original porque
  // a lingua nao estava aqui ("Telugu.720p" passava em branco). Sem os codigos curtos que sao palavra comum
  // ("per", "ben", "tel", "mal", "fil"). "cn" e o cantones do TMDB, que nao casa com "zh".
  { "cn", { "cantonese", "yue", NULL }, { "HK", NULL } },
  { "ta", { "tamil", "tam", NULL }, { NULL } },
  { "te", { "telugu", NULL }, { NULL } },
  { "ml", { "malayalam", NULL }, { NULL } },
  { "kn", { "kannada", NULL }, { NULL } },
  { "fa", { "persian", "farsi", "fas", NULL }, { "IR", NULL } },
  { "bn", { "bengali", "bangla", NULL }, { "BD", NULL } },
  { "mr", { "marathi", NULL }, { NULL } },
  { "tl", { "tagalog", "filipino", NULL }, { "PH", NULL } },
  { "ms", { "malay", "melayu", NULL }, { "MY", NULL } },
};

// A MENCAO E DE LEGENDA? "English Subs", "Subs: English", "ENG-SUB": a palavra
// fala da legenda, nao do audio. Janela na MESMA linha, poucos bytes para cada
// lado — e heuristica, e por isso o idioma so desempata e nunca filtra.
static int deLegenda(const char *t, const char *p, size_t n) {
  const char *a = p, *b = p + n;
  for (int k = 0; k < 14 && a > t && a[-1] != '\n'; k++) a--;
  for (int k = 0; k < 12 && *b && *b != '\n'; k++) b++;
  for (const char *q = a; q + 3 <= b; q++)
    if (!strncasecmp(q, "sub", 3) || !strncasecmp(q, "leg", 3)) return 1;
  return 0;
}
static int palavraDeAudio(const char *t, const char *termo) {
  for (const char *p = palavraEm(t, t, termo); p; p = palavraEm(t, p + 1, termo))
    if (!deLegenda(t, p, strlen(termo))) return 1;
  return 0;
}
// Bandeira = dois "regional indicator" (F0 9F 87 A6+x): 🇬🇧 -> "GB".
static int bandeiraDeAudio(const char *t, const char *pais) {
  const unsigned char *u = (const unsigned char *)t;
  for (size_t i = 0; u[i]; i++) {
    if (u[i] != 0xF0 || u[i + 1] != 0x9F || u[i + 2] != 0x87 || u[i + 3] < 0xA6 || u[i + 3] > 0xBF) continue;
    if (u[i + 4] != 0xF0 || u[i + 5] != 0x9F || u[i + 6] != 0x87 || u[i + 7] < 0xA6 || u[i + 7] > 0xBF) continue;
    if ('A' + (u[i + 3] - 0xA6) == pais[0] && 'A' + (u[i + 7] - 0xA6) == pais[1] && !deLegenda(t, t + i, 8))
      return 1;
    i += 7;
  }
  return 0;
}

int fontenota_idioma(const char *t, const char *pref) {
  const Lingua *l = NULL;
  if (!t || !pref || !pref[0]) return FN_IDIOMA_NADA;
  for (size_t k = 0; k < sizeof LINGUAS / sizeof LINGUAS[0]; k++)
    if (ling_casa(LINGUAS[k].cod, pref)) { l = &LINGUAS[k]; break; }
  if (!l) return FN_IDIOMA_NADA;
  for (int i = 0; l->palavras[i]; i++) if (palavraDeAudio(t, l->palavras[i])) return FN_IDIOMA_EXPLICITO;
  for (int i = 0; l->bandeiras[i]; i++) if (bandeiraDeAudio(t, l->bandeiras[i])) return FN_IDIOMA_EXPLICITO;
  if (palavraDeAudio(t, "dual audio") || palavraDeAudio(t, "dual-audio") || palavraDeAudio(t, "dualaudio") ||
      palavraDeAudio(t, "dual") || palavraDeAudio(t, "multi audio") || palavraDeAudio(t, "multi-audio") ||
      palavraDeAudio(t, "multi"))
    return FN_IDIOMA_DUAL;
  return FN_IDIOMA_NADA;
}
