#include "trailerapple.h"
// O .tpk toca pelo mesmo servidor de midia do .wgt (muse-server), e o master
// HLS da Apple o trava ("[DEADLOCK] ... 90 second", ver varianteMidia): la
// vale o caminho da Samsung, a playlist de UMA variante, e nao o reduzido em
// file:// da LG (o player roda em outro processo, fora da pasta do app).
// ANDROID: NV_TRAILER_SAMSUNG fica DESLIGADO de proposito. O ExoPlayer toca HLS
// master, mas o ramo da LG (reduzido de UMA variante em <dados>/trailer, entregue
// como file://) nao depende de nada do webOS: so de dados_caminho e de
// rede_baixar_com. E o que se quer aqui: variante fixa, sem ABR trocando o
// tamanho do quadro no meio e invalidando o recorte. NAO PROVADO no aparelho
// (o video_android precisa aceitar file:// de HLS).
#include "rede.h"
#include "js.h"
#include "dados.h"
#include "ajustes.h"
#include <SDL2/SDL.h>
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <time.h>
#include <sys/stat.h>

#define TA_MAX 32
typedef struct {
  char imdb[16];
  char url[1024];       // master da Apple (ABR completo)
  char toca[600];       // LG: file:// do master reduzido a UMA variante; Samsung: URL da playlist de midia dela (varianteMidia); ou vazio
  int  tocaQual;        // teto de qualidade com que `toca` foi montado
  long expira;
  int  emVoo, respondeu;
} Entrada;
static Entrada tab[TA_MAX];
static int nTab, prox;
static SDL_mutex *mtx;

#define UTS_HOST "https://tv.apple.com/api/uts/v3"
#define UTS_QUERY "caller=web&sf=143441&v=76&pfm=appletv&locale=en-US&l=en&utsk=6e3013c6d6fae3c2::::::235656c069bb0efb"
// The Portuguese (Portugal) storefront: its titles and logos are the ones sold in Portugal (trailerapple_logo_pt).
#define UTS_QUERY_PT "caller=web&sf=143453&v=76&pfm=appletv&locale=pt-PT&l=pt-PT&utsk=6e3013c6d6fae3c2::::::235656c069bb0efb"
static const char *const CABS[] = { "Accept: application/json", "Origin: https://tv.apple.com", NULL };

static void trancar(void)   { if (!mtx) mtx = SDL_CreateMutex(); SDL_LockMutex(mtx); }
static void destrancar(void){ SDL_UnlockMutex(mtx); }

static Entrada *achar(const char *imdb) {
  int i;
  for (i = 0; i < nTab; i++) if (!strcmp(tab[i].imdb, imdb)) return &tab[i];
  return NULL;
}
static Entrada *reservar(const char *imdb) {
  Entrada *e = achar(imdb);
  if (e) return e;
  if (nTab < TA_MAX) e = &tab[nTab++];
  else { e = &tab[prox]; prox = (prox + 1) % TA_MAX; }
  memset(e, 0, sizeof *e);
  snprintf(e->imdb, sizeof e->imdb, "%s", imdb);
  return e;
}

static void caminhoDisco(const char *imdb, char *dst, unsigned tam) {
  char pasta[512];
  dst[0] = 0;
  if (!dados_caminho(pasta, sizeof pasta, "trailer")) return;
  mkdir(pasta, 0755);
  snprintf(dst, tam, "%s/%s-apple", pasta, imdb);
}
static int lerDisco(Entrada *e) {
  char c[600], linha[1200];
  FILE *f;
  caminhoDisco(e->imdb, c, sizeof c);
  if (!c[0] || !(f = fopen(c, "r"))) return 0;
  if (!fgets(linha, sizeof linha, f)) { fclose(f); return 0; }
  e->expira = atol(linha);
  e->url[0] = 0;
  if (fgets(linha, sizeof linha, f)) { linha[strcspn(linha, "\r\n")] = 0; if (strcmp(linha, "-")) snprintf(e->url, sizeof e->url, "%s", linha); }
  fclose(f);
  return 1;
}
static void gravarDisco(const Entrada *e) {
  char c[600];
  FILE *f;
  caminhoDisco(e->imdb, c, sizeof c);
  if (!c[0] || !(f = fopen(c, "w"))) return;
  // Terceira linha: a variante de midia da Samsung ("-" na LG, que monta o
  // reduzido do master em disco). Cache antigo sem ela e refeito (ver
  // trailerapple_pedir).
  fprintf(f, "%ld\n%s\n%s\n", e->expira, e->url[0] ? e->url : "-", e->toca[0] && strncmp(e->toca, "file://", 7) ? e->toca : "-");
  fclose(f);
  dados_marcar_sujo(1);   // IDBFS (Samsung): cache re-obtivel, descarga leve
}
static int valido(const Entrada *e) { return e->respondeu && e->expira > (long)time(NULL); }

static void caminhoMaster(const char *imdb, char *dst, unsigned tam, const char *sufixo) {
  char pasta[512];
  dst[0] = 0;
  if (!dados_caminho(pasta, sizeof pasta, "trailer")) return;
  snprintf(dst, tam, "%s/%s-apple%s", pasta, imdb, sufixo);
}

// UMA VARIANTE, NAO O ABR. Medido na C9 (20/09/2026): entregue o master
// inteiro, o uMS comeca pela variante mais baixa (556x232) e sobe aos poucos —
// e cada troca muda o tamanho do quadro, o que invalida o recorte de fonte
// calculado no videoInfo anterior. Um master reduzido a uma variante (com o
// grupo de audio dela) toca fixo na definicao escolhida desde o primeiro
// quadro. Escolha: a maior largura que cabe no teto dos Ajustes, sem Dolby
// Vision (dvh1/dvhe: trailer mudo no fundo nao e lugar para trocar o modo da
// TV), avc1 preferido a hvc1 na mesma largura (decodifica em qualquer LG).
static int atributo(const char *linha, const char *nome, char *dst, unsigned tam) {
  const char *p = linha;
  size_t n = strlen(nome);
  unsigned k = 0;
  while ((p = strstr(p, nome)) != NULL) {
    if ((p == linha || p[-1] == ',' || p[-1] == ':') && p[n] == '=') {
      p += n + 1;
      if (*p == '"') { p++; while (*p && *p != '"' && k + 1 < tam) dst[k++] = *p++; }
      else while (*p && *p != ',' && *p != '\r' && *p != '\n' && k + 1 < tam) dst[k++] = *p++;
      dst[k] = 0;
      return 1;
    }
    p += n;
  }
  dst[0] = 0;
  return 0;
}

static int montarReduzido(const char *imdb, int teto, char *saida, unsigned tam) {
  char cm[600], cr[600], linha[2048];
  char melhorInf[2048] = "", melhorUri[1024] = "", melhorAudio[128] = "";
  int melhorW = 0, melhorAvc = 0;
  FILE *f, *g;
  caminhoMaster(imdb, cm, sizeof cm, ".m3u8");
  caminhoMaster(imdb, cr, sizeof cr, "-play.m3u8");
  if (!cm[0] || !(f = fopen(cm, "r"))) return 0;
  // Passo 1: escolher a variante.
  while (fgets(linha, sizeof linha, f)) {
    char res[32], cod[128], aud[128], uri[1024];
    int w = 0, avc;
    if (strncmp(linha, "#EXT-X-STREAM-INF:", 18)) continue;
    atributo(linha, "RESOLUTION", res, sizeof res);
    atributo(linha, "CODECS", cod, sizeof cod);
    atributo(linha, "AUDIO", aud, sizeof aud);
    w = atoi(res);
    if (w <= 0) continue;
    if (strstr(cod, "dvh1") || strstr(cod, "dvhe")) continue;
    if (teto && w > (teto >= 1080 ? 1920 : teto >= 720 ? 1280 : 864)) continue;
    avc = strstr(cod, "avc1") != NULL;
    if (!fgets(uri, sizeof uri, f)) break;
    uri[strcspn(uri, "\r\n")] = 0;
    if (uri[0] == '#' || strncmp(uri, "http", 4)) continue;
    if (w > melhorW || (w == melhorW && avc && !melhorAvc)) {
      melhorW = w; melhorAvc = avc;
      snprintf(melhorInf, sizeof melhorInf, "%s", linha);
      snprintf(melhorUri, sizeof melhorUri, "%s", uri);
      snprintf(melhorAudio, sizeof melhorAudio, "%s", aud);
    }
  }
  if (!melhorW) { fclose(f); return 0; }
  // Passo 2: escrever o reduzido com o grupo de audio da variante.
  g = fopen(cr, "w");
  if (!g) { fclose(f); return 0; }
  fprintf(g, "#EXTM3U\n#EXT-X-VERSION:6\n#EXT-X-INDEPENDENT-SEGMENTS\n");
  rewind(f);
  while (fgets(linha, sizeof linha, f)) {
    char grp[128];
    if (strncmp(linha, "#EXT-X-MEDIA:", 13)) continue;
    if (!strstr(linha, "TYPE=AUDIO")) continue;
    atributo(linha, "GROUP-ID", grp, sizeof grp);
    if (melhorAudio[0] && !strcmp(grp, melhorAudio)) { fputs(linha, g); break; }
  }
  fputs(melhorInf, g);
  fprintf(g, "%s\n", melhorUri);
  fclose(g); fclose(f);
  printf("[trailer] apple %s: variante %dpx %s (teto %d)\n", imdb, melhorW, melhorAvc ? "avc1" : "hvc1", teto);
  fflush(stdout);
  snprintf(saida, tam, "file://%s", cr);
  return 1;
}


// NORMALIZACAO igual a do tvOS: minusculas, sem acento (so o bloco latino de
// dois bytes, que e o que titulo de filme tem), "&" vira " and ", tudo que
// nao e letra ou digito vira espaco, espacos colapsados. Artigos FICAM: "The
// Batman" e "Batman" sao filmes diferentes.
static void normalizar(const char *s, char *dst, unsigned tam) {
  static const char *const acent = "ÀÁÂÃÄÅàáâãäåÈÉÊËèéêëÌÍÎÏìíîïÒÓÔÕÖØòóôõöøÙÚÛÜùúûüÝýÿÑñÇç";
  static const char *const base  = "AAAAAAaaaaaaEEEEeeeeIIIIiiiiOOOOOOooooooUUUUuuuuYyyNnCc";
  unsigned k = 0;
  int espaco = 1;
  const unsigned char *p = (const unsigned char *)s;
  while (*p && k + 2 < tam) {
    int c = -1;
    if (*p == '&') { c = ' '; /* " and " abaixo */
      if (!espaco && k + 1 < tam) dst[k++] = ' ';
      if (k + 4 < tam) { memcpy(dst + k, "and ", 4); k += 4; }
      espaco = 1; p++; continue; }
    if (*p < 0x80) { c = *p++; }
    else if ((*p & 0xE0) == 0xC0 && p[1]) {
      const char *q = acent; int i = 0; c = ' ';
      while (*q) { if ((unsigned char)q[0] == p[0] && (unsigned char)q[1] == p[1]) { c = base[i]; break; } q += 2; i++; }
      p += 2;
    } else { c = ' '; while ((*p & 0xC0) == 0x80 || *p >= 0xC0) { p++; if (!*p) break; if ((*p & 0xC0) != 0x80) break; } }
    if (isalnum(c)) { dst[k++] = (char)tolower(c); espaco = 0; }
    else if (!espaco) { dst[k++] = ' '; espaco = 1; }
  }
  while (k && dst[k - 1] == ' ') k--;
  dst[k] = 0;
}

static int anoDe(const char *meta) {
  const char *p = meta;
  while (p && *p) {
    if (isdigit((unsigned char)p[0]) && isdigit((unsigned char)p[1]) && isdigit((unsigned char)p[2]) && isdigit((unsigned char)p[3]) &&
        !isdigit((unsigned char)p[4])) { int a = atoi(p); if (a > 1880 && a < 2100) return a; }
    p++;
  }
  return 0;
}

static void urlEncode(const char *s, char *dst, unsigned tam) {
  static const char hex[] = "0123456789ABCDEF";
  unsigned k = 0;
  for (; *s && k + 4 < tam; s++) {
    unsigned char c = (unsigned char)*s;
    if (isalnum(c) || c == '-' || c == '_' || c == '.' || c == '~') dst[k++] = (char)c;
    else { dst[k++] = '%'; dst[k++] = hex[c >> 4]; dst[k++] = hex[c & 15]; }
  }
  dst[k] = 0;
}

static int anoDeEpoca(double ms) {
  time_t t = (time_t)(ms / 1000.0);
  struct tm tmv;
  if (ms <= 0) return 0;
  gmtime_r(&t, &tmv);
  return tmv.tm_year + 1900;
}

// THE KEY AT THE TOP LEVEL of the object, not the first occurrence: a search item carries genres[0].type="Genre" and
// genres[0].id BEFORE its own type/id, and js_texto (which finds the first) returned the genre. Walks the object
// skipping each nested value whole. Returns the pointer to the key (for js_texto/js_num to read from) or NULL.
static const char *chaveTopo(const char *obj, const char *fim, const char *chave) {
  const char *p = obj;
  size_t n = strlen(chave);
  if (!p || *p != '{') return NULL;
  p++;
  while (p < fim && *p) {
    const char *k;
    while (p < fim && (*p == ' ' || *p == ',' || *p == '\n' || *p == '\r' || *p == '\t')) p++;
    if (p >= fim || *p == '}') return NULL;
    if (*p != '"') return NULL;
    k = p + 1;
    p = k;
    while (p < fim && *p && *p != '"') { if (*p == '\\') p++; p++; }
    if (p >= fim) return NULL;
    if ((size_t)(p - k) == n && !strncmp(k, chave, n)) return k - 1;
    p++;
    while (p < fim && (*p == ' ' || *p == ':')) p++;
    if (*p == '{' || *p == '[') p = js_fim(p);
    else if (*p == '"') { p++; while (p < fim && *p && *p != '"') { if (*p == '\\') p++; p++; } if (p < fim) p++; }
    else while (p < fim && *p && *p != ',' && *p != '}') p++;
  }
  return NULL;
}

// THE ART THE SAME SEARCH ALREADY BRINGS (2026-09-23). Each search item comes with images.shelfImageBackground: the
// title's key art, 3840x2160, WITHOUT the name written on it (checked on Dune: Part Two: two figures against the
// sunset, no lettering), served by mzstatic at any size through the "{w}x{h}.{f}" template. MEASURED on the C9:
// 1920x1080.jpg = 300 KB in 0.25-0.29 s on a new connection (mzstatic is 30 ms away; TMDB 150). It is the hero's
// "Apple TV" source: no extra request when the trailer already searched for the title.
static void arteDoItem(const char *it, const char *ie, char *arte, unsigned tam) {
  const char *b = strstr(it, "\"shelfImageBackground\"");
  if (!arte || !tam) return;
  arte[0] = 0;
  if (!b || b > ie) return;
  if (!js_texto(b, ie, "url", arte, tam) || !strstr(arte, "{w}x{h}") ||
      strncmp(arte, "https://", 8)) arte[0] = 0;
}

// Search: a single id with the right type, the same normalized title and year +-1. Two distinct candidates = none (a
// remake in the same year is the case where guessing goes wrong). No network: `corpo` is the /search answer.
static int escolherNaBusca(const char *corpo, const char *titulo, int ano, int serie,
                           char *id, unsigned tam, char *arte, unsigned tamArte) {
  char norm[256], achado[80] = "", arteAchada[600] = "";
  const char *fim, *shelves, *sh;
  int n = 0, anoAchado = 0;
  if (arte && tamArte) arte[0] = 0;
  normalizar(titulo, norm, sizeof norm);
  if (!norm[0] || !corpo) return 0;
  fim = corpo + strlen(corpo);
  shelves = js_array(corpo, fim, "shelves");
  for (sh = shelves; sh; sh = js_prox(js_fim(sh))) {
    const char *she = js_fim(sh), *it;
    for (it = js_array(sh, she, "items"); it; it = js_prox(js_fim(it))) {
      const char *ie = js_fim(it);
      char tipo[16] = "", iid[80], tit[256], tn[256];
      const char *kt = chaveTopo(it, ie, "type"), *ki = chaveTopo(it, ie, "id"),
                 *kn = chaveTopo(it, ie, "title"), *kd = chaveTopo(it, ie, "releaseDate");
      int a;
      if (kt) js_texto(kt, ie, "type", tipo, sizeof tipo);
      if (strcmp(tipo, serie ? "Show" : "Movie")) continue;
      if (!ki || !kn || !js_texto(ki, ie, "id", iid, sizeof iid) || !js_texto(kn, ie, "title", tit, sizeof tit)) continue;
      normalizar(tit, tn, sizeof tn);
      if (strcmp(tn, norm)) continue;
      a = kd ? anoDeEpoca(js_num(kd, ie, "releaseDate", 0)) : 0;
      if (!a || abs(a - ano) > 1) continue;
      if (achado[0] && strcmp(achado, iid)) { n = 2; break; }
      if (!achado[0]) {
        snprintf(achado, sizeof achado, "%s", iid); n = 1; anoAchado = a;
        arteDoItem(it, ie, arteAchada, sizeof arteAchada);
      }
    }
    if (n > 1) break;
  }
  printf("[arte-apple] busca titulo=%.160s ano=%d tipo=%s candidatos=%d id=%s ano_encontrado=%d arte=%d\n",
         titulo, ano, serie ? "Show" : "Movie", n,
         n == 1 ? achado : "-", n == 1 ? anoAchado : 0, n == 1 && arteAchada[0] != 0);
  if (n != 1) return 0;
  snprintf(id, tam, "%s", achado);
  if (arte && tamArte) snprintf(arte, tamArte, "%s", arteAchada);
  return 1;
}

// THE TITLE LOGO OF THE PORTUGUESE STORE (owner, 2026-12-23: logos in pt-PT). TMDB and fanart.tv tag logos with the
// language only ("pt"), so a European Portuguese logo cannot be told from a Brazilian one, and the app used none
// (desc_tmdb_arte_idioma). The Apple TV store for Portugal (sf=143453) has its own titles and logos: "Sozinho em Casa"
// where Brazil has "Esqueceram de Mim" (checked 2026-12-23). Search there by the Portuguese title (then the original
// one), the same match as the trailer (exact normalized title, year +-1, one candidate), and take the title page's
// contentLogo: a transparent PNG served from mzstatic at any size by its "{w}x{h}.{f}" template.
// The object value of the top-level key `chave` of `obj`, or NULL (`*fim` = its end).
static const char *objetoTopo(const char *obj, const char *chave, const char **fim) {
  const char *f = obj && *obj == '{' ? js_fim(obj) : NULL, *k = f ? chaveTopo(obj, f, chave) : NULL;
  if (!k) return NULL;
  k = strchr(k + strlen(chave) + 2, ':');
  if (!k) return NULL;
  k++;
  while (*k == ' ' || *k == '\n' || *k == '\r' || *k == '\t') k++;
  if (*k != '{' || !(*fim = js_fim(k))) return NULL;
  return k;
}
// ONLY data.content.images.contentLogo: the same answer has shelves of related titles, each with its own
// contentLogo, and the first one in the text is one of theirs (Severance, checked 2026-12-23). The content's id
// must be the one asked for.
static int logoDoDetalhe(const char *corpo, const char *id, char *url, size_t n) {
  const char *raiz = corpo ? strchr(corpo, '{') : NULL, *fim, *o;
  char modelo[600], w[16], cid[80] = "";
  double lw, lh;
  char *p;
  o = objetoTopo(raiz, "data", &fim);
  o = objetoTopo(o, "content", &fim);
  if (!o) return 0;
  { const char *k = chaveTopo(o, fim, "id");
    if (!k || !js_texto(k, fim, "id", cid, sizeof cid) || strcmp(cid, id)) return 0; }
  o = objetoTopo(o, "images", &fim);
  o = objetoTopo(o, "contentLogo", &fim);
  if (!o) return 0;
  if ( !js_texto(o, fim, "url", modelo, sizeof modelo) || strncmp(modelo, "https://", 8) ||
      !(p = strstr(modelo, "{w}x{h}.{f}")))
    return 0;
  lw = js_num(o, fim, "width", 0.0);
  lh = js_num(o, fim, "height", 0.0);
  // 1000 px wide (the hero logo is at most ~860), the height from the logo's own aspect.
  snprintf(w, sizeof w, "%d", lw > 0.0 && lh > 0.0 ? (int)(1000.0 * lh / lw + 0.5) : 400);
  *p = 0;
  snprintf(url, n, "%s1000x%s.png", modelo, w);
  return 1;
}
static int buscarIdEm(const char *query, const char *titulo, int ano, int serie, char *id, unsigned tam) {
  char enc[768], url[1100];
  char *corpo;
  int r;
  urlEncode(titulo, enc, sizeof enc);
  snprintf(url, sizeof url, UTS_HOST "/search?%s&searchTerm=%s", query, enc);
  // 5 s, not the trailer's 12: this runs before the translated text is saved and while the title page loads.
  corpo = rede_baixar_com(url, 5, CABS);
  if (!corpo) return -1;
  r = escolherNaBusca(corpo, titulo, ano, serie, id, tam, NULL, 0);
  free(corpo);
  return r;
}
// Answers remembered for the session (the title page and the Home both ask), and a pause after failures: the
// translation thread asks title after title, and a store that does not answer would cost 12 s each.
#define LOGO_PT_N 96
static struct { char chave[200]; char url[400]; int r; } logoPt[LOGO_PT_N];
static int logoPtProx, logoPtFalhas;
static long logoPtPausaAte;
static pthread_mutex_t logoPtTrava = PTHREAD_MUTEX_INITIALIZER;

static int logoPtBuscar(const char *titulo, const char *original, int ano, int serie, char *url, size_t n);

int trailerapple_logo_pt(const char *titulo, const char *original, int ano, int serie, char *url, size_t n) {
  char chave[200];
  int i, r;
  if (url && n) url[0] = 0;
  if (!url || !n || ano <= 0) return 0;
  snprintf(chave, sizeof chave, "%d|%d|%.90s|%.90s", serie, ano, titulo ? titulo : "", original ? original : "");
  pthread_mutex_lock(&logoPtTrava);
  for (i = 0; i < LOGO_PT_N; i++)
    if (logoPt[i].chave[0] && !strcmp(logoPt[i].chave, chave)) {
      r = logoPt[i].r;
      snprintf(url, n, "%s", logoPt[i].url);
      pthread_mutex_unlock(&logoPtTrava);
      return r;
    }
  r = time(NULL) < logoPtPausaAte;
  pthread_mutex_unlock(&logoPtTrava);
  if (r) return -1;
  r = logoPtBuscar(titulo, original, ano, serie, url, n);
  pthread_mutex_lock(&logoPtTrava);
  if (r < 0) {
    if (++logoPtFalhas >= 3) { logoPtPausaAte = (long)time(NULL) + 600; logoPtFalhas = 0; }
  } else {
    logoPtFalhas = 0;
    snprintf(logoPt[logoPtProx].chave, sizeof logoPt[logoPtProx].chave, "%s", chave);
    snprintf(logoPt[logoPtProx].url, sizeof logoPt[logoPtProx].url, "%s", r > 0 ? url : "");
    logoPt[logoPtProx].r = r;
    logoPtProx = (logoPtProx + 1) % LOGO_PT_N;
  }
  pthread_mutex_unlock(&logoPtTrava);
  return r;
}

static int logoPtBuscar(const char *titulo, const char *original, int ano, int serie, char *url, size_t n) {
  char id[80], u[400];
  char *corpo;
  int r = 0, i;
  const char *nomes[2] = { titulo, original };
  for (i = 0; i < 2 && r == 0; i++) {
    if (!nomes[i] || !nomes[i][0] || (i == 1 && titulo && !strcmp(titulo, original))) continue;
    r = buscarIdEm(UTS_QUERY_PT, nomes[i], ano, serie, id, sizeof id);
  }
  // A failed search is not "no logo": it is not remembered, and the next pass asks again.
  if (r <= 0) return r;
  snprintf(u, sizeof u, UTS_HOST "/%s/%s?" UTS_QUERY_PT, serie ? "shows" : "movies", id);
  corpo = rede_baixar_com(u, 5, CABS);
  if (!corpo) return -1;
  r = logoDoDetalhe(corpo, id, url, n);
  free(corpo);
  printf("[logo-apple-pt] %.120s (%d): %s\n", titulo && titulo[0] ? titulo : original, ano, r ? "PT store logo" : "no logo");
  fflush(stdout);
  return r;
}

static int buscarId(const char *titulo, int ano, int serie, char *id, unsigned tam,
                    char *arte, unsigned tamArte) {
  char norm[256], enc[768], url[1100];
  char *corpo;
  int r;
  normalizar(titulo, norm, sizeof norm);
  if (!norm[0]) return 0;
  urlEncode(titulo, enc, sizeof enc);
  snprintf(url, sizeof url, UTS_HOST "/search?" UTS_QUERY "&searchTerm=%s", enc);
  corpo = rede_baixar_com(url, 12, CABS);
  if (!corpo) return -1;
  r = escolherNaBusca(corpo, titulo, ano, serie, id, tam, arte, tamArte);
  free(corpo);
  return r;
}

// ARTE POR IMDb + ano + tipo, inclusive a semeada pelo trailer: uma busca
// com tipo corrigido nao pode contaminar pedidos de arte do tipo original.
#define TA_ARTE_MAX 64
typedef struct { char imdb[16]; char modelo[600]; int sabida, ano, serie; } ArteApple;
static ArteApple tabArte[TA_ARTE_MAX];
static int proxArte;
// Trava PROPRIA e estatica: trailerapple_arte roda nos fios de rede do
// tex_cache, que podem chegar antes de qualquer trailerapple_pedir — e o
// SDL_mutex de trancar() nasce preguicoso, sem protecao contra dois fios.
static pthread_mutex_t arteTrava = PTHREAD_MUTEX_INITIALIZER;
static void guardarArte(const char *imdb, int ano, int serie, const char *modelo) {
  int i;
  ArteApple *a = NULL;
  for (i = 0; i < TA_ARTE_MAX; i++) if (tabArte[i].sabida && tabArte[i].ano == ano && tabArte[i].serie == serie && !strcmp(tabArte[i].imdb, imdb)) { a = &tabArte[i]; break; }
  if (!a) { a = &tabArte[proxArte]; proxArte = (proxArte + 1) % TA_ARTE_MAX; }
  snprintf(a->imdb, sizeof a->imdb, "%s", imdb);
  snprintf(a->modelo, sizeof a->modelo, "%s", modelo ? modelo : "");
  a->sabida = 1; a->ano = ano; a->serie = serie;
}

int trailerapple_arte(const char *imdb, const char *titulo, int ano, int serie,
                      char *modelo, size_t n) {
  char id[80], arte[600] = "";
  int i, r;
  if (!imdb || !imdb[0] || !titulo || !titulo[0] || ano <= 0 || !modelo || !n) return 0;
  pthread_mutex_lock(&arteTrava);
  for (i = 0; i < TA_ARTE_MAX; i++)
    if (tabArte[i].sabida && tabArte[i].ano == ano && tabArte[i].serie == serie && !strcmp(tabArte[i].imdb, imdb)) {
      snprintf(modelo, n, "%s", tabArte[i].modelo);
      pthread_mutex_unlock(&arteTrava);
      return modelo[0] ? 1 : 0;
    }
  pthread_mutex_unlock(&arteTrava);
  r = buscarId(titulo, ano, serie, id, sizeof id, arte, sizeof arte);
  // Arte exige o tipo pedido; tentar o oposto pode aceitar um homonimo.
  if (r < 0) return -1;
  pthread_mutex_lock(&arteTrava);
  guardarArte(imdb, ano, serie, r > 0 ? arte : "");
  pthread_mutex_unlock(&arteTrava);
  snprintf(modelo, n, "%s", r > 0 ? arte : "");
  return modelo[0] ? 1 : 0;
}

// backgroundVideo primeiro (e o loop que a propria Apple toca atras do titulo
// e traz o 4K mais vezes), movieClips depois. canvas.shelves NAO: e "mais como
// este", trailer de OUTRO filme.
static int hlsDe(const char *id, int serie, char *url, unsigned tam) {
  char u[1100];
  char *corpo;
  const char *fim, *data, *content, *bg, *assets, *pl;
  int ok = 0;
  snprintf(u, sizeof u, UTS_HOST "/%s/%s?" UTS_QUERY, serie ? "shows" : "movies", id);
  corpo = rede_baixar_com(u, 12, CABS);
  if (!corpo) return -1;
  fim = corpo + strlen(corpo);
  data = strstr(corpo, "\"data\"");
  content = data ? strstr(data, "\"content\"") : NULL;
  bg = content ? strstr(content, "\"backgroundVideo\"") : NULL;
  assets = bg ? strstr(bg, "\"assets\"") : NULL;
  if (assets && js_texto(assets, fim, "hlsUrl", url, tam) && url[0]) ok = 1;
  if (!ok) {
    pl = data ? strstr(data, "\"playables\"") : NULL;
    if (pl) { const char *mc = strstr(pl, "\"movieClips\"");
      if (mc && js_texto(mc, fim, "hlsUrl", url, tam) && url[0]) ok = 1; }
  }
  free(corpo);
  return ok;
}

typedef struct { char imdb[16], titulo[200], meta[96]; int serie; } Pedido;

static void *buscar(void *arg) {
  Pedido *p = arg;
  char id[80], url[1024] = "";
  int ano = anoDe(p->meta), r = 0, semResposta = 0;
  Entrada *e;
  if (ano) {
    int serie = p->serie;
    char arte[600] = "";
    r = buscarId(p->titulo, ano, serie, id, sizeof id, arte, sizeof arte);
    // O catalogo nem sempre etiqueta o tipo (item de "continuar assistindo"
    // sem `tipo`, colecao): sem casar como pedido, tenta o outro tipo. Um
    // filme e uma serie com o mesmo nome e ano e caso raro; nao achar o
    // trailer de uma serie da Apple por falta de etiqueta era o caso comum.
    if (r == 0) { serie = !serie; r = buscarId(p->titulo, ano, serie, id, sizeof id, arte, sizeof arte); }
    if (r >= 0) { pthread_mutex_lock(&arteTrava); guardarArte(p->imdb, ano, serie, r > 0 ? arte : ""); pthread_mutex_unlock(&arteTrava); }
    if (r < 0) semResposta = 1;
    else if (r == 1) { r = hlsDe(id, serie, url, sizeof url); if (r < 0) semResposta = 1; }
  }
  if (url[0]) {
    // O master vai para o disco: e dele que sai o reduzido de uma variante.
    // (Na Samsung o master nao vai ao <video>: ver varianteMidia.)
    char cm[600];
    char *m = rede_baixar_com(url, 12, CABS);
    caminhoMaster(p->imdb, cm, sizeof cm, ".m3u8");
    if (m && cm[0]) { FILE *g = fopen(cm, "w"); if (g) { fputs(m, g); fclose(g); } }
    free(m);
  }
  printf("[trailer] apple %s (%s %d): %s\n", p->imdb, p->titulo, ano,
         semResposta ? "sem resposta" : url[0] ? "HLS" : !ano ? "sem ano" : "sem trailer");
  fflush(stdout);
  trancar();
  e = reservar(p->imdb);
  e->emVoo = 0; e->respondeu = 1;
  snprintf(e->url, sizeof e->url, "%s", url);
  e->toca[0] = 0; e->tocaQual = -1;
  e->expira = semResposta ? 0 : (long)time(NULL) + (url[0] ? 3600 : 12 * 3600);
  if (!semResposta) gravarDisco(e);
  destrancar();
  free(p);
  return NULL;
}

void trailerapple_pedir(const char *imdb, const char *titulo, const char *meta, int serie) {
  Entrada *e;
  Pedido *p;
  pthread_t f;
  if (!imdb || !imdb[0] || !titulo || !titulo[0]) return;
  trancar();
  e = reservar(imdb);
  if (!e->respondeu && !e->emVoo && lerDisco(e)) {
    // Resposta do disco so vale com o master junto: sem ele nao ha reduzido,
    // e o master inteiro (ABR) nao serve — o quadro muda de tamanho no meio
    // e o recorte fica errado.
    char cm[600];
    struct stat st;
    caminhoMaster(imdb, cm, sizeof cm, ".m3u8");
    e->respondeu = !e->url[0] || (cm[0] && stat(cm, &st) == 0);
  }
  if (e->emVoo || valido(e)) { destrancar(); return; }
  e->emVoo = 1; e->respondeu = 0;
  destrancar();
  p = calloc(1, sizeof *p);
  if (!p) return;
  snprintf(p->imdb, sizeof p->imdb, "%s", imdb);
  snprintf(p->titulo, sizeof p->titulo, "%s", titulo);
  snprintf(p->meta, sizeof p->meta, "%s", meta ? meta : "");
  p->serie = serie;
  if (pthread_create(&f, NULL, buscar, p) == 0) pthread_detach(f);
  else { free(p); trancar(); e->emVoo = 0; destrancar(); }
}

const char *trailerapple_url(const char *imdb) {
  Entrada *e;
  const char *r = NULL;
  if (!imdb || !imdb[0]) return NULL;
  trancar();
  e = achar(imdb);
  if (e && valido(e) && e->url[0]) {
    int teto = ajustes_trailer_qualidade();
    if (e->tocaQual != teto) {
      e->tocaQual = teto;
      if (!montarReduzido(imdb, teto, e->toca, sizeof e->toca)) e->toca[0] = 0;
    }
    // Sem reduzido, sem Apple: quem chama cai no IMDb.
    r = e->toca[0] ? e->toca : NULL;
  }
  destrancar();
  return r;
}

int trailerapple_respondeu(const char *imdb) {
  Entrada *e;
  int r;
  if (!imdb || !imdb[0]) return 1;
  trancar();
  e = achar(imdb);
  r = !e || e->respondeu;
  destrancar();
  return r;
}
