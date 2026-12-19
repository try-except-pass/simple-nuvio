// Codigos dos idiomas da interface e os pedacos de texto que dependem so do
// idioma (mes abreviado, caixa alta em UTF-8). Sem dependencia de ajustes.h:
// cwordem.c e compilado isolado por testes e nao pode puxar a biblioteca grafica
// so por causa de um numero.
#ifndef NV_IDIOMACOD_H
#define NV_IDIOMACOD_H

#include <stddef.h>
#include <stdio.h>
#include <string.h>

// The interface ships English and European Portuguese. IDIOMA_PT is the Brazilian
// Portuguese of the i18n keys (idioma.h): untranslated text, never selectable.
// These numbers are not the saved ones: see idioma_de_disco/idioma_para_disco.
enum { IDIOMA_PTPT = 0, IDIOMA_EN = 1, IDIOMA_PT = 2, IDIOMA_N = 3 };

// TMDB fills a title it has no translation for with the original one. 1 = `title`
// is that filler, so the English title already held stays.
static inline int tmdb_titulo_sem_traducao(const char *title, const char *original,
                                           const char *origLang, const char *asked) {
  return title[0] && !strcmp(title, original) && strcmp(origLang, "en") && strncmp(origLang, asked, 2);
}

// ajustes.txt keeps the numbers of the old 31-language list: 0 pt-BR, 1 English,
// 12 pt-PT, 2..30 the other (removed) languages.
#define IDIOMA_DISCO_N 31
static inline int idioma_de_disco(int n) {
  return n == 0 || n == 12 ? IDIOMA_PTPT : IDIOMA_EN;
}
static inline int idioma_para_disco(int idioma) {
  return idioma == IDIOMA_EN ? 1 : idioma == IDIOMA_PT ? 0 : 12;
}

// Codigo ISO 639-1 do idioma da interface: o prefixo de "pt-BR"/"en-US".
static inline const char *idioma_iso(int idioma) {
  return idioma == IDIOMA_EN ? "en" : "pt";
}

// 1 = a interface escreve o decimal com PONTO ("8.4"); 0 = com virgula ("8,4").
static inline int idioma_ponto_decimal(int idioma) {
  return idioma == IDIOMA_EN;
}

// Integer grouping follows the selected UI locale, independent of LC_NUMERIC.
static inline void idioma_inteiro(int idioma, int valor, char *out, unsigned cap) {
  char raw[32];
  const char *sep = idioma_ponto_decimal(idioma) ? "," : ".";
  snprintf(raw,sizeof raw,"%d",valor);
  unsigned n=(unsigned)strlen(raw), pos=0;
  for (unsigned i=0;i<n && pos+1<cap;i++) {
    if (i && raw[i-1]!='-' && (n-i)%3==0 && pos+2<cap) out[pos++]=*sep;
    out[pos++]=raw[i];
  }
  if (cap) out[pos]=0;
}

// Troca, NO LUGAR, o ponto decimal de um texto ja montado por virgula quando o
// idioma escreve com virgula: "24.1 mi" -> "24,1 mi". So mexe em ponto entre
// dois digitos, entao "E1. Piloto" e "1.5" distinguem-se. snprintf("%.1f") sai
// sempre com ponto (main.c fixa LC_NUMERIC "C"); toda frase de tela com decimal
// passa por aqui depois do snprintf.
static inline void idioma_decimal_texto(char *s, int idioma) {
  char *p;
  if (!s || idioma_ponto_decimal(idioma)) return;
  for (p = s; *p; p++)
    if (*p == '.' && p > s && p[-1] >= '0' && p[-1] <= '9' && p[1] >= '0' && p[1] <= '9') *p = ',';
}

// Mes abreviado, m0 = 0..11: "Sep" em ingles, "set" em portugues.
static inline const char *idioma_mes_curto(int idioma, int m0) {
  static const char *EN[] = { "Jan","Feb","Mar","Apr","May","Jun","Jul","Aug","Sep","Oct","Nov","Dec" };
  static const char *PT[] = { "jan","fev","mar","abr","mai","jun","jul","ago","set","out","nov","dez" };
  if (m0 < 0 || m0 > 11) return "";
  return idioma == IDIOMA_EN ? EN[m0] : PT[m0];
}

// Data curta: "Sep 21, 2026" / "Sep 21" em ingles, "21 set 2026" / "21 set" em
// portugues. `mes` e o nome ja escolhido; `ano` 0 = sem ano.
static inline void idioma_data_curta(int idioma, int dia, const char *mes, int ano,
                                     char *dst, size_t cap) {
  if (!dst || !cap) return;
  if (idioma == IDIOMA_EN) {
    if (ano) snprintf(dst, cap, "%s %d, %d", mes, dia, ano);
    else     snprintf(dst, cap, "%s %d", mes, dia);
  } else {
    if (ano) snprintf(dst, cap, "%d %s %d", dia, mes, ano);
    else     snprintf(dst, cap, "%d %s", dia, mes);
  }
}

// Caixa alta em UTF-8 para as escritas que a interface usa: ASCII, Latin-1
// (acentos do portugues, do frances, do alemao e do espanhol; o "ß" fica como
// esta, porque "SS" mudaria o tamanho), o "œ" do frances, todo o Latin Estendido-A
// (polones, tcheco, eslovaco, hungaro, lituano, servo-croata, romeno com breve
// e virgula), o vietnamita (ơ ư đ ĩ ũ e o bloco U+1EA0-1EF9), o grego (sem
// acento na caixa alta, como o idioma pede: "Σεπτέμβριος" -> "ΣΕΠΤΕΜΒΡΙΟΣ"; o
// "ς" final vira "Σ") e o cirilico do russo, do ucraniano e do bulgaro.
// toupper() byte a byte trocaria o primeiro byte de "ação" ou "мая" por lixo.
// Devolve o tamanho escrito. All scripts stay: this also uppercases media metadata.
static inline size_t idioma_maiusc_em(int idioma, char *dst, size_t tam, const char *s) {
  size_t i = 0, o = 0;
  (void)idioma;
  if (!tam) return 0;
  dst[0] = 0;
  if (!s) return 0;
  while (s[i] && o + 3 < tam) {
    unsigned char c = (unsigned char)s[i], d = (unsigned char)s[i + 1];
    unsigned char a = c, b = d, e2 = 0;
    int n = 1;
    if (c < 0x80) {
      if (c >= 'a' && c <= 'z') a = (unsigned char)(c - 32);
    } else if ((c & 0xF0) == 0xE0 && d && s[i + 2]) {
      // 3 bytes: vietnamita (U+1EA0-1EF9, minuscula = impar) e nada mais.
      unsigned char f = (unsigned char)s[i + 2];
      n = 3; e2 = f;
      if (c == 0xE1 && (d == 0xBA || d == 0xBB) && (f & 1)) {
        int cp = 0x1000 | ((d & 0x3F) << 6) | (f & 0x3F);
        if (cp >= 0x1EA1 && cp <= 0x1EF9) e2 = (unsigned char)(f - 1);
      }
    } else if (d) {
      n = 2;
      if (c == 0xC3 && d >= 0xA0 && d <= 0xBE && d != 0xB7) b = (unsigned char)(d - 0x20);
      else if (c == 0xC3 && d == 0xBF) { a = 0xC5; b = 0xB8; }         /* ÿ */
      else if (c == 0xC4 && d == 0xB1) { dst[o++] = 'I'; i += 2; continue; }  /* ı */
      // Latin Estendido-A (U+0100-017F): pares maiuscula/minuscula, com a
      // paridade INVERTIDA entre U+0139 e U+0148 e de U+0179 a U+017E. O
      // caso do "ŀ" (U+0140, o par cruza o byte) fica de fora: so o catalao usa.
      else if (c == 0xC4 && d >= 0x80 && d <= 0xBF) {
        int cp = 0x100 + (d - 0x80);
        if (cp <= 0x137 ? ((cp & 1) && cp != 0x131) : (cp >= 0x13A && !(cp & 1))) b = (unsigned char)(d - 1);
      }
      else if (c == 0xC5 && d >= 0x80 && d <= 0xBF) {
        int cp = 0x140 + (d - 0x80);
        if (cp <= 0x148 ? (cp >= 0x142 && !(cp & 1))
                        : cp >= 0x14B && cp <= 0x177 ? (cp & 1)
                        : (cp >= 0x17A && cp <= 0x17E && !(cp & 1))) b = (unsigned char)(d - 1);
      }
      else if (c == 0xC6 && d == 0xA1) b = 0xA0;                     /* ơ */
      else if (c == 0xC6 && d == 0xB0) b = 0xAF;                     /* ư */
      else if (c == 0xC8 && (d == 0x99 || d == 0x9B)) b = (unsigned char)(d - 1); /* ș ț */
      else if (c == 0xCE && d == 0x86) b = 0x91;                     /* Ά */
      else if (c == 0xCE && (d == 0x88 || d == 0x89 || d == 0x8A)) b = (unsigned char)(d + (d == 0x88 ? 0x0D : d == 0x89 ? 0x0E : 0x0F));
      else if (c == 0xCE && d == 0x8C) b = 0x9F;                     /* Ό */
      else if (c == 0xCE && d == 0x8E) b = 0xA5;                     /* Ύ */
      else if (c == 0xCE && d == 0x8F) b = 0xA9;                     /* Ώ */
      else if (c == 0xCE && (d == 0x90 || d == 0xB0)) b = d == 0x90 ? 0x99 : 0xA5; /* ΐ ΰ */
      else if (c == 0xCE && d == 0xAC) b = 0x91;                     /* ά */
      else if (c == 0xCE && d == 0xAD) b = 0x95;                     /* έ */
      else if (c == 0xCE && d == 0xAE) b = 0x97;                     /* ή */
      else if (c == 0xCE && d == 0xAF) b = 0x99;                     /* ί */
      else if (c == 0xCE && d >= 0xB1 && d <= 0xBF) b = (unsigned char)(d - 0x20);   /* α..ο */
      else if (c == 0xCF && (d == 0x80 || d == 0x81)) { a = 0xCE; b = (unsigned char)(d + 0x20); } /* π ρ */
      else if (c == 0xCF && (d == 0x82 || d == 0x83)) { a = 0xCE; b = 0xA3; }         /* ς σ */
      else if (c == 0xCF && d >= 0x84 && d <= 0x89) { a = 0xCE; b = (unsigned char)(d + 0x20); } /* τ..ω */
      else if (c == 0xCF && d == 0x8A) { a = 0xCE; b = 0x99; }       /* ϊ */
      else if (c == 0xCF && d == 0x8B) { a = 0xCE; b = 0xA5; }       /* ϋ */
      else if (c == 0xCF && d == 0x8C) { a = 0xCE; b = 0x9F; }       /* ό */
      else if (c == 0xCF && d == 0x8D) { a = 0xCE; b = 0xA5; }       /* ύ */
      else if (c == 0xCF && d == 0x8E) { a = 0xCE; b = 0xA9; }       /* ώ */
      else if (c == 0xD0 && d >= 0xB0 && d <= 0xBF) b = (unsigned char)(d - 0x20);
      else if (c == 0xD1 && d >= 0x80 && d <= 0x8F) { a = 0xD0; b = (unsigned char)(d + 0x20); }
      else if (c == 0xD1 && (d == 0x91 || d == 0x94 || d == 0x96 || d == 0x97)) {
        a = 0xD0; b = (unsigned char)(d - 0x10); }                    /* ё є і ї */
      else if (c == 0xD2 && d == 0x91) b = 0x90;                     /* ґ */
    }
    dst[o++] = (char)a;
    if (n >= 2) dst[o++] = (char)(n == 3 ? d : b);
    if (n == 3) dst[o++] = (char)e2;
    i += (size_t)n;
    /* bytes 3 e 4 de uma sequencia longa passam crus no laco seguinte: nenhum
       deles cai nas faixas acima, porque sao bytes de continuacao (0x80-0xBF). */
  }
  dst[o] = 0;
  return o;
}

// Mesma coisa, sem o idioma.
static inline size_t idioma_maiusc(char *dst, size_t tam, const char *s) {
  return idioma_maiusc_em(IDIOMA_PT, dst, tam, s);
}

#endif
