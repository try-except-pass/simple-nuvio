#include "pessoa.h"
#include "descoberta.h"
#include "ajustes.h"
#include "idbase.h"
#include "rede.h"
#include "js.h"
#include <pthread.h>
#include <string.h>
#include <stdio.h>
#include <stdlib.h>

#define TMDB "https://api.themoviedb.org/3"

// Nomeada porque a ordenacao por popularidade precisa de uma variavel
// temporaria do mesmo tipo, e struct anonima nao permite declarar outra.
typedef struct {
  char t[120], p[80], y[8], po[160], im[16];
  // O credito de combined_credits NAO tem imdb_id — esse campo so existe no
  // endpoint detalhado do titulo. Sem guardar o id do TMDB e o tipo, nao havia
  // como traduzir o credito em nada que o Cinemeta entenda, e o OK nao fazia
  // coisa nenhuma (o `im` ficava sempre vazio).
  long tmdb;
  char tipo[8];          // "movie" ou "tv"
  double pop;
  int ord;               // posicao no TMDB: desempata a popularidade
} Credito;
static Credito cred[PES_MAX];
static int nCred;

static char nome[80], foto[200], bio[1400], area[24];
static long idPedido;
static unsigned geracao;
typedef struct {
  long id;
  unsigned geracao;
  char nome[80], foto[200], imdb[24], tipo[16];
} Pedido;
static char nomeSemente[80], fotoSemente[200];
static char ctxImdb[24], ctxTipo[16];
static int  pronta, fioVivo, falhou;
static pthread_t fio;
static pthread_mutex_t trava = PTHREAD_MUTEX_INITIALIZER;

void pessoa_contexto_titulo(const char *imdb, const char *tipo) {
  pthread_mutex_lock(&trava);
  snprintf(ctxImdb, sizeof ctxImdb, "%s", imdb ? imdb : "");
  snprintf(ctxTipo, sizeof ctxTipo, "%s", tipo ? tipo : "");
  pthread_mutex_unlock(&trava);
}

static void codificar(const char *s, char *dst, size_t cap) {
  size_t z = 0;
  for (const unsigned char *c = (const unsigned char *)s; *c && z + 4 < cap; c++) {
    if ((*c >= 'a' && *c <= 'z') || (*c >= 'A' && *c <= 'Z') || (*c >= '0' && *c <= '9'))
      dst[z++] = *c;
    else if (*c == ' ') dst[z++] = '+';
    else { snprintf(dst + z, 4, "%%%02X", *c); z += 3; }
  }
  dst[z] = 0;
}

static char normDobra(unsigned char c) {
  switch (c) {
    case 0xA0: case 0xA1: return 'a'; case 0xA2: return 'a'; case 0xA3: return 'a';
    case 0xA7: return 'c'; case 0xA9: return 'e'; case 0xAA: return 'e';
    case 0xAD: return 'i'; case 0xB3: return 'o'; case 0xB5: return 'o';
    case 0xBA: return 'u'; default: return 0;
  }
}

static void normNome(const char *s, char *dst, size_t tam) {
  const unsigned char *p = (const unsigned char *)(s ? s : "");
  size_t k = 0;
  while (*p && k + 1 < tam) {
    unsigned char c = *p++;
    char o = 0;
    if (c >= 'A' && c <= 'Z') o = (char)(c + 32);
    else if ((c >= 'a' && c <= 'z') || (c >= '0' && c <= '9')) o = (char)c;
    else if (c == 0xC3 && *p && (o = normDobra(*p))) p++;
    else if (c >= 0x80) { dst[k++] = (char)c; continue; }
    if (o) dst[k++] = o;
  }
  dst[k] = 0;
}

static int mesmoNome(const char *a, const char *b) {
  char na[64], nb[64];
  if (!a[0] || !b[0]) return 0;
  if (!strcmp(a, b)) return 1;
  normNome(a, na, sizeof na);
  normNome(b, nb, sizeof nb);
  return na[0] && !strcmp(na, nb);
}

static long resolverId(const char *nomeAlvo, const char *imdb, const char *tipo) {
  const char *chave = desc_chave_tmdb_reserva();
  char url[700], enc[300], *corpo = NULL;
  long idPessoa = 0, idTitulo = 0;
  int serie = !strcmp(tipo, "series");
  if (!chave || !chave[0] || !ajustes_tmdb_elenco() || !nomeAlvo[0]) return 0;
  if (idbase_e_imdb(imdb)) {
    snprintf(url, sizeof url, "%s/find/%s?api_key=%s&external_source=imdb_id",
             TMDB, imdb, chave);
    corpo = rede_baixar(url, 20);
    if (corpo) {
      const char *p = js_array(corpo, NULL, serie ? "tv_results" : "movie_results");
      if (p) idTitulo = (long)js_num(p, js_fim(p), "id", 0);
      free(corpo);
    }
  }
  if (idTitulo > 0) {
    snprintf(url, sizeof url, "%s/%s/%ld/credits?api_key=%s&language=%s",
             TMDB, serie ? "tv" : "movie", idTitulo, chave, desc_tmdb_idioma());
    corpo = rede_baixar(url, 20);
    if (corpo) {
      const char *p = js_array(corpo, NULL, "cast");
      while (p && !idPessoa) {
        const char *f = js_fim(p);
        char nome[96] = "";
        js_texto(p, f, "name", nome, sizeof nome);
        if (mesmoNome(nome, nomeAlvo)) idPessoa = (long)js_num(p, f, "id", 0);
        p = js_prox(f);
      }
      free(corpo);
    }
  }
  if (!idPessoa) {
    codificar(nomeAlvo, enc, sizeof enc);
    snprintf(url, sizeof url, "%s/search/person?api_key=%s&language=%s&query=%s",
             TMDB, chave, desc_tmdb_idioma(), enc);
    corpo = rede_baixar(url, 20);
    if (corpo) {
      const char *r = js_array(corpo, NULL, "results");
      int correspondencias = 0;
      while (r) {
        const char *fr = js_fim(r);
        char nome[96] = "";
        js_texto(r, fr, "name", nome, sizeof nome);
        if (mesmoNome(nome, nomeAlvo)) {
          if (++correspondencias > 1) { idPessoa = 0; break; }
          idPessoa = (long)js_num(r, fr, "id", 0);
        }
        r = js_prox(fr);
      }
      free(corpo);
    }
  }
  return idPessoa;
}

// known_for_department vem em ingles do TMDB mesmo com language=pt-BR.
static const char *traduzArea(const char *s) {
  if (!strcmp(s, "Acting"))    return "Atua\xc3\xa7\xc3\xa3" "o";
  if (!strcmp(s, "Directing")) return "Dire\xc3\xa7\xc3\xa3" "o";
  if (!strcmp(s, "Writing"))   return "Roteiro";
  if (!strcmp(s, "Production"))return "Produ\xc3\xa7\xc3\xa3" "o";
  if (!strcmp(s, "Sound"))     return "Som";
  if (!strcmp(s, "Camera"))    return "Fotografia";
  return s;
}

// `combined_credits.cast` -> `ach`: duplicates out (the same title can be listed twice), undated ones out,
// newest first, and within a year the popular one comes first.
// The array comes after the key and js_array finds the first "cast": the root has no other one.
static int comparaAno(const void *a, const void *b) {
  const Credito *x = a, *y = b;
  int ax = atoi(x->y), ay = atoi(y->y);
  if (ax != ay) return ay - ax;
  if (x->pop != y->pop) return x->pop < y->pop ? 1 : -1;
  return x->ord - y->ord;
}
static int lerCreditos(const char *corpo, Credito *ach, int max) {
  int k = 0;
  const char *p = js_array(corpo, NULL, "cast");
  while (p && k < max) {
    const char *fim = js_fim(p);
    char data[16] = "", caminho[128] = "";
    Credito *c = &ach[k];
    int j;
    memset(c, 0, sizeof *c);
    // Filme tem "title"/"release_date"; serie tem "name"/"first_air_date".
    if (!js_texto(p, fim, "title", c->t, sizeof c->t)) js_texto(p, fim, "name", c->t, sizeof c->t);
    js_texto(p, fim, "character", c->p, sizeof c->p);
    if (!js_texto(p, fim, "release_date", data, sizeof data)) js_texto(p, fim, "first_air_date", data, sizeof data);
    if (strlen(data) >= 4) { memcpy(c->y, data, 4); c->y[4] = 0; }
    if (js_texto(p, fim, "poster_path", caminho, sizeof caminho) && caminho[0] == '/')
      snprintf(c->po, sizeof c->po, "https://image.tmdb.org/t/p/w342%s", caminho);
    js_texto(p, fim, "imdb_id", c->im, sizeof c->im);
    c->tmdb = (long)js_num(p, fim, "id", 0.0);
    js_texto(p, fim, "media_type", c->tipo, sizeof c->tipo);
    c->pop = js_num(p, fim, "popularity", 0.0);
    for (j = 0; j < k && c->tmdb > 0; j++) if (ach[j].tmdb == c->tmdb && !strcmp(ach[j].tipo, c->tipo)) break;
    // No date is an announced project with no poster yet: it would show as a blank card.
    if (c->t[0] && c->y[0] && j == k) { c->ord = k; k++; }   // else undated, untitled or already listed: the slot is reused
    p = js_prox(fim);
  }
  qsort(ach, (size_t)k, sizeof *ach, comparaAno);
  return k;
}

int pessoa_ler_creditos(const char *corpo) {
  Credito *ach = malloc(PES_MAX * sizeof *ach);
  int k;
  if (!ach || !corpo) { free(ach); return 0; }
  k = lerCreditos(corpo, ach, PES_MAX);
  pthread_mutex_lock(&trava);
  memcpy(cred, ach, (size_t)k * sizeof *ach);
  nCred = k;
  pthread_mutex_unlock(&trava);
  free(ach);
  return k;
}

void pessoa_amostra(int n) {
  pthread_mutex_lock(&trava);
  geracao++;   // a request still in flight cannot publish over the sample
  idPedido = 0;
  snprintf(nome, sizeof nome, "%s", "Sample Actor With A Long Name");
  foto[0] = 0; area[0] = 0;
  snprintf(bio, sizeof bio, "%s", "A sample biography, long enough to fill the lines it is given. Born in a small town, started on the stage, "
           "and found a long career on screen. This text is only here so the layout can be seen.");
  snprintf(area, sizeof area, "%s", "Acting");
  nCred = n < 0 ? 0 : n > PES_MAX ? PES_MAX : n;
  // Real art from the catalogue already on screen, so the sample looks like a page; the ids stay fake.
  for (int i = 0; i < cat_n() && !foto[0]; i++)
    for (int e = 0; e < cat_item(i)->nElenco && e < CAT_ELENCO_MAX; e++)
      if (cat_item(i)->elenco[e].foto[0] && strlen(cat_item(i)->elenco[e].foto) < sizeof foto) {
        snprintf(foto, sizeof foto, "%s", cat_item(i)->elenco[e].foto); break;
      }
  for (int i = 0; i < nCred; i++) {
    memset(&cred[i], 0, sizeof cred[i]);
    snprintf(cred[i].t, sizeof cred[i].t, "Sample film %d", i + 1);
    snprintf(cred[i].y, sizeof cred[i].y, "%d", 2026 - i / 4);   // a few per year, so the timeline has rows to show
    snprintf(cred[i].tipo, sizeof cred[i].tipo, "movie");
    if (cat_n() > 0) {
      const char *po = cat_item(i % cat_n())->poster;
      if (strlen(po) < sizeof cred[i].po) snprintf(cred[i].po, sizeof cred[i].po, "%s", po);
    }
  }
  pronta = 1; falhou = 0;
  pthread_mutex_unlock(&trava);
}

static void buscarPedido(const Pedido *pedido) {
  char url[400], *corpo;
  long id = pedido->id;
  const char *chave = desc_chave_tmdb_reserva();

  if (!chave || !chave[0]) return;
  if (id <= 0)
    id = resolverId(pedido->nome, pedido->imdb, pedido->tipo);
  if (id <= 0) return;
  pthread_mutex_lock(&trava);
  int atual = pedido->geracao == geracao;
  pthread_mutex_unlock(&trava);
  if (!atual) return;

  // O MESMO pedido do web (castDetailScreen.js:204): a ficha e os creditos
  // combinados numa chamada so. Separado seriam dois pedidos para desenhar uma
  // tela — e o segundo so serve se o primeiro deu certo.
  snprintf(url, sizeof url,
           "%s/person/%ld?api_key=%s&language=%s"
           "&append_to_response=combined_credits", TMDB, id, chave, desc_tmdb_idioma());
  corpo = rede_baixar(url, 20);
  if (!corpo) return;

  {
    char n[80] = "", f[160] = "", b[1400] = "", a[24] = "";
    Credito *ach = malloc(PES_MAX * sizeof *ach);   // 600 credits: too big for a thread's stack
    int k = 0;
    if (!ach) { free(corpo); return; }

    js_texto(corpo, NULL, "name", n, sizeof n);
    js_texto(corpo, NULL, "biography", b, sizeof b);
    js_texto(corpo, NULL, "known_for_department", a, sizeof a);
    { char caminho[128] = "";
      if (js_texto(corpo, NULL, "profile_path", caminho, sizeof caminho) &&
          caminho[0] == '/')
        snprintf(f, sizeof f, "https://image.tmdb.org/t/p/w342%s", caminho); }

    k = lerCreditos(corpo, ach, PES_MAX);

    pthread_mutex_lock(&trava);
    if (pedido->geracao == geracao && n[0]) {
      idPedido = id;
      int i;
      snprintf(nome, sizeof nome, "%s", n[0] ? n : pedido->nome);
      snprintf(foto, sizeof foto, "%s", f[0] ? f : pedido->foto);
      snprintf(bio,  sizeof bio,  "%s", b);
      snprintf(area, sizeof area, "%s", a[0] ? traduzArea(a) : "");
      for (i = 0; i < k; i++) cred[i] = ach[i];
      nCred = k;
      pronta = 1;
    }
    pthread_mutex_unlock(&trava);
    printf("[pessoa] %ld %s -> %d creditos\n", id, n, k); fflush(stdout);
    free(ach);
  }
  free(corpo);
}

static void *buscar(void *arg) {
  (void)arg;
  pthread_mutex_lock(&trava);
  for (;;) {
    Pedido pedido = { .id = idPedido, .geracao = geracao };
    snprintf(pedido.nome, sizeof pedido.nome, "%s", nomeSemente);
    snprintf(pedido.foto, sizeof pedido.foto, "%s", fotoSemente);
    snprintf(pedido.imdb, sizeof pedido.imdb, "%s", ctxImdb);
    snprintf(pedido.tipo, sizeof pedido.tipo, "%s", ctxTipo);
    pthread_mutex_unlock(&trava);
    buscarPedido(&pedido);
    pthread_mutex_lock(&trava);
    if (pedido.geracao != geracao) continue;
    falhou = !pronta;
    fioVivo = 0;
    pthread_mutex_unlock(&trava);
    return NULL;
  }
}

void pessoa_pedir(long tmdbId, const char *nomeConhecido, const char *fotoConhecida) {
  if (tmdbId <= 0 && !(nomeConhecido && nomeConhecido[0])) return;
  pthread_mutex_lock(&trava);
  if (tmdbId > 0 && idPedido == tmdbId && pronta) { pthread_mutex_unlock(&trava); return; }
  geracao++;
  idPedido = tmdbId;
  nCred = 0; pronta = 0; falhou = 0; bio[0] = 0; area[0] = 0;
  // O nome e a foto que o elenco ja tinha entram na hora, para a tela abrir
  // com conteudo em vez de vazia enquanto a rede responde.
  snprintf(nomeSemente, sizeof nomeSemente, "%s", nomeConhecido ? nomeConhecido : "");
  snprintf(fotoSemente, sizeof fotoSemente, "%s", fotoConhecida ? fotoConhecida : "");
  snprintf(nome, sizeof nome, "%s", nomeSemente);
  snprintf(foto, sizeof foto, "%s", fotoSemente);
  // One worker drains the latest selection; older results cannot publish.
  if (!fioVivo) {
    fioVivo = 1;
    if (pthread_create(&fio, NULL, buscar, NULL) != 0) {
      fioVivo = 0;
      falhou = 1;
    } else pthread_detach(fio);
  }
  pthread_mutex_unlock(&trava);
}

int pessoa_falhou(void) {
  pthread_mutex_lock(&trava);
  int erro = falhou;
  pthread_mutex_unlock(&trava);
  return erro;
}
int  pessoa_pronta(void)     { return pronta; }
const char *pessoa_nome(void){ return nome; }
const char *pessoa_foto(void){ return foto; }

int pessoa_n_creditos(void)  { return nCred; }
const char *pessoa_credito_titulo(int i) {
  return (i >= 0 && i < nCred) ? cred[i].t : "";
}
const char *pessoa_credito_ano(int i) {
  return (i >= 0 && i < nCred) ? cred[i].y : "";
}
const char *pessoa_credito_poster(int i) {
  return (i >= 0 && i < nCred) ? cred[i].po : "";
}
const char *pessoa_credito_imdb(int i) {
  return (i >= 0 && i < nCred) ? cred[i].im : "";
}
long pessoa_credito_tmdb(int i) {
  return (i >= 0 && i < nCred) ? cred[i].tmdb : 0;
}
const char *pessoa_credito_tipo(int i) {
  return (i >= 0 && i < nCred) ? cred[i].tipo : "";
}
