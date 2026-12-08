// A tabela de traducao esta ORDENADA e responde? Sao as duas unicas maneiras
// de ela falhar: fora de ordem a busca binaria erra em silencio, e chave
// ausente devolve o portugues sem avisar.
//
//   cc tests/idioma.c src/idioma.c -Isrc -I/opt/homebrew/include \
//      -o /tmp/t-idioma && /tmp/t-idioma
//
// Cobre os dois idiomas (en e pt-PT): toda chave de idioma_tab.h tem de voltar
// com os MESMOS marcadores printf e os mesmos \n que o portugues.
// O -I do Homebrew e por causa do ajustes.h, que inclui SDL so pelo tipo de
// evento; nada de SDL e chamado por este teste.
#include "idioma.h"
#include "idiomacod.h"
#include <stdio.h>
#include <string.h>

// Dubles: o teste nao sobe ajustes.c inteiro so para saber o idioma.
static int lg = IDIOMA_EN;
int ajustes_idioma(void) { return lg; }
int ajustes_idioma_ingles(void) { return lg == IDIOMA_EN; }

// As chaves, para varrer a tabela inteira sem tocar em idioma.c.
static const struct { const char *pt, *en; } CHAVES[] = {
#include "idioma_tab.h"
};

static int falhas;
static void confere(const char *pt, const char *esperado) {
  const char *r = i18n(pt);
  if (strcmp(r, esperado) != 0) {
    printf("FALHOU: \"%s\" -> \"%s\" (esperava \"%s\")\n", pt, r, esperado);
    falhas++;
  }
}

// Marcadores printf de `s`, na ordem, um por linha de saida ("%d%s%.1f..."), sem
// os "%%". Comparados como texto: "%d" contra "%s" e diferente.
static void marcadores(const char *s, char *out, size_t cap) {
  const char *inicio = s;
  size_t o = 0;
  while (*s) {
    const char *p;
    // A percent sign after a number is literal UI text, not a format.
    if (*s != '%' || (s > inicio && s[-1] >= '0' && s[-1] <= '9')) { s++; continue; }
    if (s[1] == '%') { s += 2; continue; }
    // flags, largura, precisao e tamanho; so conta se terminar numa conversao
    // (um "50%" solto no fim de "Escuro 50%" nao e marcador).
    p = s + 1;
    while (*p && strchr("-+ #0", *p)) p++;
    while (*p >= '0' && *p <= '9') p++;
    if (*p == '.') { p++; while (*p >= '0' && *p <= '9') p++; }
    while (*p && strchr("hlzjt", *p)) p++;
    if (*p && strchr("diouxXeEfgGcsp", *p) && o + (size_t)(p - s) + 3 < cap) {
      memcpy(out + o, s, (size_t)(p - s) + 1); o += (size_t)(p - s) + 1; out[o++] = ';';
      s = p + 1;
    } else s++;
  }
  out[o] = 0;
}
static int quebras(const char *s) { int n = 0; for (; *s; s++) if (*s == '\n') n++; return n; }

static void varredura(void) {
  size_t i, k, n = sizeof CHAVES / sizeof *CHAVES;
  for (k = IDIOMA_PTPT; k <= IDIOMA_EN; k++) {
    lg = (int)k;
    for (i = 0; i < n; i++) {
      const char *r = i18n(CHAVES[i].pt);
      char mk[128], mr[128];
      if (!r) { printf("FALHOU: idioma %d sem traducao de \"%s\"\n", lg, CHAVES[i].pt); falhas++; continue; }
      if (!*r) r = CHAVES[i].en;   // untranslated table rows use English
      if (lg == IDIOMA_EN && strcmp(r, CHAVES[i].en) != 0) {
        printf("FALHOU: en de \"%s\" -> \"%s\"\n", CHAVES[i].pt, r); falhas++; }
      marcadores(CHAVES[i].pt, mk, sizeof mk); marcadores(r, mr, sizeof mr);
      if (strcmp(mk, mr) != 0 || quebras(CHAVES[i].pt) != quebras(r)) {
        printf("FALHOU: marcadores/quebras de \"%s\" no idioma %d: \"%s\"\n", CHAVES[i].pt, lg, r); falhas++; }
      if (falhas > 30) return;
    }
  }
}

int main(void) {
  for (size_t i = 1; i < sizeof CHAVES / sizeof *CHAVES; i++) {
    if (strcmp(CHAVES[i - 1].pt, CHAVES[i].pt) >= 0) {
      printf("FAIL: keys out of order or duplicated: \"%s\" before \"%s\"\n",
             CHAVES[i - 1].pt, CHAVES[i].pt);
      return 1;
    }
  }
  // Uma de cada tela, incluindo as que tem acento no meio e aspas escapadas.
  confere("Continuar assistindo", "Continue Watching");
  confere("Ajustes", "Settings");
  confere("Quem está assistindo?", "Who's watching?");
  confere("Nenhuma fonte direta disponível. Use Recarregar para tentar novamente.",
          "No direct source available. Use Reload to try again.");
  confere("Ficção científica", "Science Fiction");
  confere("Sáb", "Sat");
  confere("Mostrar \"Continuar assistindo\"", "Show \"Continue Watching\"");

  // Os selos da guia parental: nao sao literais no ponto de desenho (vem de
  // parental_rotulo/parental_gravidade), entao a varredura estatica nao os
  // cobre. Ficaram em portugues ate a v1.0.35 por isso.
  confere("Nudez", "Nudity");
  confere("Violência", "Violence");
  confere("Leve", "Mild");
  confere("Moderado", "Moderate");
  confere("Severo", "Severe");

  // Legendas montadas com %s: a frase pronta nunca casa com chave, entao a
  // parte em portugues tem de ser traduzida ANTES de entrar no formato.
  confere("Seleção do seu catálogo", "A selection from your catalog");
  confere("Conhecido por  %s", "Known for  %s");

  // Sem chave: devolve o proprio texto. E o caso de todo titulo de filme.
  confere("Blade Runner 2049", "Blade Runner 2049");
  confere("", "");

  // Em portugues NADA e traduzido, nem o que esta na tabela.
  lg = IDIOMA_PT;
  confere("Ajustes", "Ajustes");
  confere("Continuar assistindo", "Continuar assistindo");

  lg = IDIOMA_PTPT;
  confere("Ajustes", "Defini\xc3\xa7\xc3\xb5" "es");
  confere("Quem está assistindo?", "Quem está a ver?");
  confere("Blade Runner 2049", "Blade Runner 2049");
  // Trocar de idioma com o cache quente devolve o idioma NOVO.
  lg = IDIOMA_EN; confere("Ajustes", "Settings");

  // Mes abreviado, ordem da data curta e caixa alta (titulos em qualquer escrita).
  { char o[96];
    if (strcmp(idioma_mes_curto(IDIOMA_PTPT, 8), "set") || idioma_mes_curto(IDIOMA_EN, 12)[0]) {
      printf("FALHOU: mes curto\n"); falhas++; }
    idioma_data_curta(IDIOMA_PTPT, 21, "set", 0, o, sizeof o);
    if (strcmp(o, "21 set")) { printf("FALHOU: data curta pt -> %s\n", o); falhas++; }
    idioma_data_curta(IDIOMA_EN, 21, "Sep", 2025, o, sizeof o);
    if (strcmp(o, "Sep 21, 2025")) { printf("FALHOU: data curta en -> %s\n", o); falhas++; }
    static const char *const U[][2] = {
      { "Σεπτέμβριος ς", "ΣΕΠΤΕΜΒΡΙΟΣ Σ" },
      { "tháng chín ơ ư đ ạ", "THÁNG CHÍN Ơ Ư Đ Ạ" },
      { "łódź říjen ő", "ŁÓDŹ ŘÍJEN Ő" },
      { "януари", "ЯНУАРИ" },
      { "… abc ÿ œ", "… ABC Ÿ Œ" },
    };
    for (size_t i = 0; i < sizeof U / sizeof *U; i++) {
      idioma_maiusc(o, sizeof o, U[i][0]);
      if (strcmp(o, U[i][1])) { printf("FALHOU: maiusc \"%s\" -> \"%s\"\n", U[i][0], o); falhas++; } } }

  // GENEROS: desc_genero_pt manda o nome portugues pela tabela (descoberta.c). Toda
  // chave que ele usa tem de existir na mestra, senao o genero sai em ingles.
  { static const char *G[] = { "Ação", "Aventura", "Animação", "Biografia",
      "Comé" "dia", "Crime", "Documentário", "Drama", "Família", "Fantasia", "Noir",
      "Game show", "História", "Terror", "Música", "Musical", "Mistério", "Notícias",
      "Reality", "Romance", "Ficção científica", "Curta", "Esporte", "Talk show",
      "Suspense", "Guerra", "Faroeste", "Infantil", "Novela", "Adulto" };
    size_t i, k, n = sizeof CHAVES / sizeof *CHAVES;
    for (i = 0; i < sizeof G / sizeof *G; i++) {
      for (k = 0; k < n && strcmp(CHAVES[k].pt, G[i]); k++) {}
      if (k == n) { printf("FALHOU: genero \"%s\" nao esta na tabela\n", G[i]); falhas++; } } }

  lg = IDIOMA_EN;
  confere("Pa\xc3\xad" "ses Baixos", "Netherlands");
  confere("Lan\xc3\xa7" "ado", "Released");

  // A tabela inteira, em cada idioma.
  varredura();
  lg = IDIOMA_EN;

  if (falhas) { printf("%d falha(s)\n", falhas); return 1; }
  printf("idioma ok\n");
  return 0;
}
