// Completes catalogue items (art, synopsis, rating, remaining minutes, next
// episode) from metadata providers. Used by Continue Watching and the catalogue.
// The trakt_ prefix is historical: this code came out of the removed trakt.c.
#include "enfeitar.h"
#include "perfisessao.h"
#include "ajustes.h"
#include "artemetahub.h"
#include "descoberta.h"
#include "idioma.h"
#include "rede.h"
#include "metaprov.h"
#include "fichameta.h"
#include "js.h"
#include "cwordem.h"
#include "metaep.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <pthread.h>
#include <time.h>

// OBRAS JA TENTADAS NO CINEMETA PARA A NOTA, nesta sessao (#243). Sem isto, quem
// o Cinemeta nao da nota (ou que estoura o tempo) voltava a rede a cada refacao
// da fileira. Tentou uma vez (achou, sem nota ou falhou), conta como satisfeito.
#define TK_TENTADAS_MAX 64
static char tentadas[TK_TENTADAS_MAX][24];
static int nTentadas, proxTentada;
static pthread_mutex_t tentadasTrava = PTHREAD_MUTEX_INITIALIZER;
static void obraBase(const char *imdb, char *out, size_t n) {
  size_t i = 0;
  while (imdb[i] && imdb[i] != ':' && i + 1 < n) { out[i] = imdb[i]; i++; }
  out[i] = 0;
}
static int jaTentada(const char *imdb) {
  char b[24]; int i, r = 0;
  obraBase(imdb, b, sizeof b);
  pthread_mutex_lock(&tentadasTrava);
  for (i = 0; i < nTentadas && !r; i++) r = !strcmp(tentadas[i], b);
  pthread_mutex_unlock(&tentadasTrava);
  return r;
}
static void marcarTentada(const char *imdb) {
  char b[24];
  obraBase(imdb, b, sizeof b);
  if (jaTentada(imdb)) return;
  pthread_mutex_lock(&tentadasTrava);
  if (nTentadas < TK_TENTADAS_MAX) snprintf(tentadas[nTentadas++], sizeof tentadas[0], "%s", b);
  else { snprintf(tentadas[proxTentada], sizeof tentadas[0], "%s", b);
         proxTentada = (proxTentada + 1) % TK_TENTADAS_MAX; }
  pthread_mutex_unlock(&tentadasTrava);
}

// MEMORIA DAS FICHAS DO CATALOGO (B2, arranque). O log da C9 mostra os MESMOS
// ids sendo baixados de novo a cada volta da descoberta (tt4955642 tres vezes
// nos primeiros 40 s, a lista inteira do "Continuar" refeita 3x): cada volta
// pagava de novo uma ficha por titulo, ~12-20 GETs, para o texto e a duracao que
// nao mudam em minutos. Guarda o corpo por (tipo, id, idioma) por 15 min, no
// maximo 24 fichas e so as de ate 256 KB (o videos[] de serie longa e grande).
// Falha nunca e guardada: o proximo ciclo tenta a rede de novo.
#define TK_FICHA_MAX 24
#define TK_FICHA_TTL_S 900
#define TK_FICHA_BYTES (256 * 1024)
static struct { char chave[64]; char *corpo; time_t quando; } fichas[TK_FICHA_MAX];
static int fichaProx;
static pthread_mutex_t fichaTrava = PTHREAD_MUTEX_INITIALIZER;

static char *fichaChave(char *k, size_t n, const char *tipo, const char *id) {
  snprintf(k, n, "%s/%s/%s", tipo, id, metaprov_idioma());
  return k;
}
static char *fichaBuscar(const char *tipo, const char *id) {
  char k[64], *r = NULL;
  int i;
  fichaChave(k, sizeof k, tipo, id);
  pthread_mutex_lock(&fichaTrava);
  for (i = 0; i < TK_FICHA_MAX && !r; i++)
    if (fichas[i].corpo && !strcmp(fichas[i].chave, k) &&
        time(NULL) - fichas[i].quando < TK_FICHA_TTL_S)
      r = strdup(fichas[i].corpo);
  pthread_mutex_unlock(&fichaTrava);
  return r;
}
static void fichaGuardar(const char *tipo, const char *id, const char *corpo) {
  char k[64], *c;
  int i;
  if (!corpo || strlen(corpo) > TK_FICHA_BYTES) return;
  c = strdup(corpo);
  if (!c) return;
  fichaChave(k, sizeof k, tipo, id);
  pthread_mutex_lock(&fichaTrava);
  for (i = 0; i < TK_FICHA_MAX; i++)
    if (fichas[i].corpo && !strcmp(fichas[i].chave, k)) break;
  if (i == TK_FICHA_MAX) { i = fichaProx; fichaProx = (fichaProx + 1) % TK_FICHA_MAX; }
  free(fichas[i].corpo);
  snprintf(fichas[i].chave, sizeof fichas[i].chave, "%s", k);
  fichas[i].corpo = c; fichas[i].quando = time(NULL);
  pthread_mutex_unlock(&fichaTrava);
}

// CACHE NEGATIVO DO CINEMETA (P2). 329 linhas de "episodio ausente na
// ficha Nuvio; Cinemeta tambem nao tem" em 14 registros, com os MESMOS tt SxEy
// repetidos a cada sync (155 num so registro). Duas coisas se repetiam:
//   1. a LINHA, por episodio (tt:SxEy) — o ruido de log;
//   2. o GET ao Cinemeta, por serie — a rede.
// As duas ficam 24 h sem repetir. A chave do log e o EPISODIO (S9E19 nao
// some, mas nao reimprime; S9E2 continua sendo conferido, #356). A chave do GET
// e a SERIE, porque sem ficha nao ha o que conferir de qualquer episodio — e
// isso so vale quando a resposta foi "nao tem": serie que o Cinemeta tem fica
// no cache positivo (fichaGuardar), que vem antes.
#define TK_CINE_NEG_MAX 32
#define TK_CINE_NEG_S (24 * 3600)
static struct { char chave[32]; time_t quando; } cineNeg[TK_CINE_NEG_MAX];
static int cineNegProx;
static pthread_mutex_t cineNegTrava = PTHREAD_MUTEX_INITIALIZER;

// 1 = a chave (episodio "tt:SxEy" ou serie "tt") ja deu negativo no prazo.
static int cineNegSabe(const char *chave) {
  int i, r = 0;
  pthread_mutex_lock(&cineNegTrava);
  for (i = 0; i < TK_CINE_NEG_MAX && !r; i++)
    if (cineNeg[i].chave[0] && !strcmp(cineNeg[i].chave, chave) &&
        time(NULL) - cineNeg[i].quando < TK_CINE_NEG_S)
      r = 1;
  pthread_mutex_unlock(&cineNegTrava);
  return r;
}

static void cineNegMarcar(const char *chave) {
  int i;
  pthread_mutex_lock(&cineNegTrava);
  for (i = 0; i < TK_CINE_NEG_MAX; i++)
    if (!strcmp(cineNeg[i].chave, chave)) break;
  if (i == TK_CINE_NEG_MAX) {
    for (i = 0; i < TK_CINE_NEG_MAX; i++)
      if (!cineNeg[i].chave[0]) break;
    if (i == TK_CINE_NEG_MAX) { i = cineNegProx; cineNegProx = (cineNegProx + 1) % TK_CINE_NEG_MAX; }
  }
  snprintf(cineNeg[i].chave, sizeof cineNeg[i].chave, "%s", chave);
  cineNeg[i].quando = time(NULL);
  pthread_mutex_unlock(&cineNegTrava);
}

// Ficha do Cinemeta (so ele) em cache proprio, para conferir episodios que a
// ficha do Nuvio nao lista. Devolve copia (free) ou NULL.
static char *cinemetaDaSerie(const char *tipo, const char *serie) {
  MetaprovCineResult result;
  char *c = fichaBuscar("cinemeta-series", serie);
  if (c) return c;
  if (cineNegSabe(serie)) return NULL;   // ja nao tinha: nao pergunta de novo
  c = metaprov_meta_cinemeta_com(tipo, serie, 8, NULL, NULL, &result);
  if (result == METAPROV_CINE_FOUND) fichaGuardar("cinemeta-series", serie, c);
  else if (result == METAPROV_CINE_ABSENT) cineNegMarcar(serie);
  return c;
}

static int enfeitar(CatItem *d, const char *tipo, uint64_t sessao) {
  if (!nv_perfil_sessao_atual(sessao)) return 0;
  char url[300], *corpo;
  char serie[24];
  const char *dp;
  int precisaCinemeta, proximo, daConta, virou = 0, provFicha = -1;
  const char *epc;   // de onde saem o nome e a data do episodio "a seguir"
  char *corpoCine = NULL;
  // Arte PRIMEIRO, sem rede: mesma URL que trakt_lista ja monta. Antes cada
  // item do historico/local fazia GET ao Cinemeta so para ler poster/logo —
  // medido 2,1 s no Mac com paralelismo, e pior: se o Cinemeta falhava o
  // item SUMIA da fileira (compactacao). Metahub e deterministico pelo tt.
  arte_metahub_preencher(d);
  // Cinemeta only understands IMDb.
  if (strncmp(d->imdb, "tt", 2))
    return d->poster[0] != 0;
  snprintf(serie, sizeof serie, "%s", d->imdb);
  dp = strchr(serie, ':');
  if (dp) *(char *)dp = 0;
  // Cinemeta so para o que o metahub nao tem: validar "a seguir", sinopse,
  // runtime/meta e nota. Arte ja esta; falha la NAO apaga o item.
  if (!nv_perfil_sessao_travar(sessao)) return 0;
  daConta = cwo_conta_a_seguir(d->imdb);
  proximo = daConta;
  nv_perfil_sessao_destravar();
  precisaCinemeta = proximo || !d->sinopse[0] ||
                    !d->meta[0] || d->nota <= 0;
  if (!precisaCinemeta)
    return d->poster[0] != 0;

  // 8 s e nao 20: ate oito destes em paralelo antes da primeira fileira.
  // Medido no Mac: 2,1 s no caso bom; com um item lento eram 20 s vazios.
  // Catalogo do Nuvio primeiro (5 s, e some por 1 min se cair), Cinemeta depois.
  { int deCache = 0;
    char dk[64];
    corpo = fichaBuscar(tipo, serie);
    if (!corpo) {
      // Disco: a ficha de uma execucao anterior (6 h). Mostra titulo, sinopse e
      // duracao na primeira volta sem rede; a memoria e a rede a renovam.
      fichaChave(dk, sizeof dk, tipo, serie);
      corpo = fichameta_ler(dk, 6 * 3600);
      if (corpo) fichaGuardar(tipo, serie, corpo);
    }
    deCache = corpo != NULL;
    // "A seguir" que o cache nao confirma pode ser episodio novo: pergunta a
    // rede antes de descartar o item.
    if (corpo && proximo &&
        !metaep_existe(corpo, d->temporada, d->episodio) &&
        !metaep_proximo(corpo, d->temporada, d->episodio, NULL)) {
      free(corpo); corpo = NULL; deCache = 0;
    }
    if (!corpo) {
      corpo = metaprov_meta(tipo, serie, 8, &provFicha);
      if (corpo) {
        fichaGuardar(tipo, serie, corpo);
        fichaChave(dk, sizeof dk, tipo, serie);
        fichameta_gravar(dk, corpo);
      }
    }
    (void)deCache; }
  marcarTentada(d->imdb);
  if (!corpo) {
    // A "next up" guess that metadata cannot confirm is dropped.
    if (proximo) return 0;
    return d->poster[0] != 0;
  }
  // Guesses may advance to another metadata episode.
  epc = corpo;
  if (proximo && !metaep_existe(corpo, d->temporada, d->episodio) &&
      !metaep_proximo(corpo, d->temporada, d->episodio, NULL) &&
      provFicha != METAPROV_CINEMETA && !strcmp(tipo, "series")) {
    // A ficha do Nuvio pode estar atras do Cinemeta (The Rookie: 1 futuro
    // contra 18). Antes de largar o item, confere la; a ficha do Nuvio segue
    // valendo para todo o resto.
    corpoCine = cinemetaDaSerie(tipo, serie);
    if (corpoCine) {
      MetaEpInfo prox;
      if (metaep_existe(corpoCine, d->temporada, d->episodio)) {
        printf("[enfeite] episodio ausente na ficha Nuvio; Cinemeta tem: %s S%dE%d\n",
               serie, d->temporada, d->episodio);
        epc = corpoCine;
      } else if (metaep_proximo(corpoCine, d->temporada, d->episodio, &prox)) {
        printf("[enfeite] episodio ausente na ficha Nuvio; Cinemeta tem: %s S%dE%d\n",
               serie, prox.temporada, prox.episodio);
        epc = corpoCine;
      }
    }
    if (epc == corpo && (corpoCine || cineNegSabe(serie))) {
      char chave[32];
      snprintf(chave, sizeof chave, "%s:%d:%d", serie, d->temporada, d->episodio);
      // A LINHA nao reimprime dentro de 24 h: era o ruido do mapa (155 vezes o
      // mesmo tt SxEy num registro). Outro episodio da mesma serie ainda sai.
      if (!cineNegSabe(chave)) {
        printf("[enfeite] episodio ausente na ficha Nuvio; Cinemeta tambem nao tem: %s S%dE%d\n",
               serie, d->temporada, d->episodio);
        cineNegMarcar(chave);
      }
    }
  }
  if (proximo) {
    MetaEpInfo prox;
    if (!metaep_existe(epc, d->temporada, d->episodio)) {
      if (metaep_proximo(epc, d->temporada, d->episodio, &prox)) {
        char velho[sizeof d->imdb];
        snprintf(velho, sizeof velho, "%s", d->imdb);
        d->temporada = prox.temporada;
        d->episodio = prox.episodio;
        snprintf(d->imdb, sizeof d->imdb, "%s:%d:%d", serie, d->temporada, d->episodio);
        if (daConta && nv_perfil_sessao_travar(sessao)) {
          cwo_conta_trocar(velho, d->imdb); nv_perfil_sessao_destravar();
        }
        virou = 1;
      } else { free(corpo); free(corpoCine); return 0; }
    }
    metaep_nome(epc, d->temporada, d->episodio, d->nomeEpisodio, sizeof d->nomeEpisodio);
  }
  // A DATA DE ESTREIA DO EPISODIO "A SEGUIR" (issue #127), do mesmo videos[]
  // que acabou de confirmar que ele existe. E ela que separa o que ja foi ao ar
  // do que ainda vai — a Ordenacao de Continuar assistindo (cwordem.h) poe os
  // futuros no fim ou numa fileira propria. Episodio sem
  // `released` fica sem data, e sem data conta como exibido, como no web.
  if (d->progresso == 0 && d->temporada >= 0 && d->episodio > 0 && !strcmp(tipo, "series")) {
    char quando[40] = "";
    long long ms;
    if (metaep_lancamento(epc, d->temporada, d->episodio, quando, sizeof quando)) {
      ms = js_ms_iso(quando);
      if (nv_perfil_sessao_travar(sessao)) {
        cwo_marcar_estreia(d->imdb, ms > 0 ? ms : CWO_SEM_DATA); nv_perfil_sessao_destravar();
      }
      if (ms <= 0)
        printf("[enfeite] estreia: %s sem released/firstAired no Cinemeta (\"%s\")\n",
               d->imdb, quando);
      // TEMPORADA NOVA DA CONTA: so com data, e ate 7 dias a frente
      // (cwo_virada_aceita). Serie terminada com a temporada seguinte so
      // anunciada nao vira "a seguir".
      if (daConta && virou &&
          !cwo_virada_aceita(ms > 0 ? ms : CWO_SEM_DATA, (long long)time(NULL) * 1000LL)) {
        printf("[enfeite] a seguir da conta %s: temporada nova sem data ou a mais de 7 dias; fora\n",
               d->imdb);
        free(corpo); free(corpoCine);
        return 0;
      }
    } else {
      printf("[enfeite] estreia: %s fora do videos[] do Cinemeta; sem data\n", d->imdb);
      if (daConta && virou) { free(corpo); free(corpoCine); return 0; }
    }
  }
  // So completa buracos: nao trocar metahub por vazio se o Cinemeta omitir.
  if (!d->poster[0])   js_texto(corpo, NULL, "poster", d->poster, sizeof d->poster);
  if (!d->backdrop[0]) js_texto(corpo, NULL, "background", d->backdrop, sizeof d->backdrop);
  if (!d->logo[0])     js_texto(corpo, NULL, "logo", d->logo, sizeof d->logo);
  // Continuar assistindo SEM arte: ids sem "tt" (ou metahub sem o titulo).
  // Com `tmdb_enrich_continue_watching`, o TMDB completa. Com tt o metahub
  // ja preencheu; este bloco quase nao roda mais no caminho quente.
  if (ajustes_tmdb_cw() && (!d->backdrop[0] || !d->poster[0])) {
    const char *chave = desc_chave_tmdb();
    if (chave[0]) {
      char *c2;
      snprintf(url, sizeof url,
               "https://api.themoviedb.org/3/find/%s?api_key=%s"
               "&external_source=imdb_id", serie, chave);
      c2 = rede_baixar(url, 8);
      if (c2) {
        long idT = 0;
        const char *p = js_array(c2, NULL,
                      !strcmp(tipo, "series") ? "tv_results" : "movie_results");
        if (p) idT = (long)js_num(p, js_fim(p), "id", 0.0);
        free(c2);
        if (idT > 0) {
          snprintf(url, sizeof url,
                   "https://api.themoviedb.org/3/%s/%ld?api_key=%s&language=%s",
                   !strcmp(tipo, "series") ? "tv" : "movie", idT, chave,
                   desc_tmdb_idioma());
          c2 = rede_baixar(url, 8);
          if (c2) {
            char pp[160] = "";
            if (!d->backdrop[0] &&
                js_texto(c2, NULL, "backdrop_path", pp, sizeof pp) &&
                pp[0] == '/')
              // w1280 como no resto do app: w780 esticado para o hero de
              // 1421 (ou 1920 em tela cheia) saia borrado — #54.
              snprintf(d->backdrop, sizeof d->backdrop,
                       "https://image.tmdb.org/t/p/w1280%s", pp);
            pp[0] = 0;
            if (!d->poster[0] &&
                js_texto(c2, NULL, "poster_path", pp, sizeof pp) &&
                pp[0] == '/')
              snprintf(d->poster, sizeof d->poster,
                       "https://image.tmdb.org/t/p/w342%s", pp);
            free(c2);
          }
        }
      }
    }
  }
  if (!d->titulo[0]) js_texto(corpo, NULL, "name", d->titulo, sizeof d->titulo);
  if (!d->sinopse[0]) js_texto(corpo, NULL, "description", d->sinopse, sizeof d->sinopse);
  if (!d->backdrop[0] && strlen(d->poster) < sizeof d->backdrop)
    snprintf(d->backdrop, sizeof d->backdrop, "%s", d->poster);
  if (!d->meta[0] || d->restanteMin <= 0) {
    char r[24] = "", ano[24] = "";
    js_texto(corpo, NULL, "runtime", r, sizeof r);
    // O catalogo do Nuvio nao tem duracao de SERIE, so por episodio ("25min"):
    // a do primeiro episodio faz o papel da "54 min" do Cinemeta.
    if (!r[0]) { const char *v = js_videos_temporadas_falsas(corpo) ? NULL : js_array(corpo, NULL, "videos");
                 if (v) js_texto(v, js_fim(v), "runtime", r, sizeof r); }
    metaprov_duracao(r, sizeof r);
    js_texto(corpo, NULL, "releaseInfo", ano, sizeof ano);
    { char *tr = strstr(ano, "\xe2\x80\x93"); if (tr) *tr = 0; }
    if (ano[0] >= '0' && ano[0] <= '9' && ano[1] && ano[2] && ano[3] && ano[4] == '-') ano[4] = 0;
    if (!d->meta[0])
      snprintf(d->meta, sizeof d->meta, "%.20s%s%.20s", ano,
               (ano[0] && r[0]) ? "  \xc2\xb7  " : "", r);
    // Minutos que faltam: o progresso da a %, Cinemeta a duracao.
    if (d->restanteMin <= 0) {
      if (d->progresso > 0 && d->progresso < 100) {
        int total = atoi(r);
        if (total > 0) d->restanteMin = total - (total * d->progresso) / 100;
      } else if (d->progresso == 0) {
        d->restanteMin = atoi(r);
      }
    }
  }
  if (!d->genero[0])
    snprintf(d->genero, sizeof d->genero, "%s",
             i18n(strcmp(tipo, "series") ? "Filme" : "Programa de TV"));
  // A NOTA VEM DA RAIZ: em serie o meta tem videos[] embaixo, mas imdbRating
  // so existe no objeto de fora (mesmo campo do catalogo). x10, issue #87.
  if (d->nota <= 0) {
    double nota = js_num(corpo, NULL, "imdbRating", 0.0);
    if (nota > 0.0) {
      int n10 = (int)(nota * 10.0 + 0.5);
      if (n10 > 99) n10 /= 10;
      d->nota = n10;
    }
  }
  free(corpo);
  free(corpoCine);
  return d->poster[0] != 0;
}

// PRONTO = arte + sinopse + NOTA (#243). Sem a nota o item que veio do Trakt
// (extended=full traz arte e sinopse) nunca chegava ao Cinemeta, a unica fonte
// do `nota`, e o selo IMDb ficava em branco. A guarda continua: so pula a rede
// de quem ja tem tudo.
static int itemPronto(const CatItem *d) {
  return d->poster[0] && d->backdrop[0] && d->sinopse[0] &&
         (d->nota > 0 || jaTentada(d->imdb));
}

// ENFEITAR EM PARALELO.
//
// Arte vem do metahub (sem GET). O Cinemeta so entra quando falta sinopse/
// runtime/nota ou para validar "a seguir". Ate 8 GETs em paralelo no pior
// caso; quem ja veio do Trakt `extended=full` pula tudo.
//
// Cada `enfeitar` so escreve no seu proprio CatItem e nao toca estado
// compartilhado, entao a paralelizacao e direta. A ordem do historico e
// preservada porque cada fio escreve na posicao que ja era dele.
#define TK_FIOS 3

typedef struct { CatItem *d; char tipo[8]; int ok; } TarefaEnf;
// A FILA DE CADA LOTE E DO LOTE (B2, arranque). Eram globais (enfTarefas/enfN/
// enfProx), o que obrigava quem enfeita a rodar um de cada vez: o feed social
// esperava a fileira "Continuar assistindo" inteira (medido na LG: 7 s, e 2,7 s
// no Android) so porque os dois dividiam esta fila. Com a fila por lote, os dois
// lotes enfeitam ao mesmo tempo; cada fio so escreve no CatItem que pegou.
typedef struct {
  TarefaEnf *t;
  int n, prox;
  uint64_t sessao;
  pthread_mutex_t trava;
} FilaEnf;

static void *fioEnfeitar(void *u) {
  FilaEnf *f = (FilaEnf *)u;
  for (;;) {
    int meu;
    pthread_mutex_lock(&f->trava);
    if (f->prox >= f->n) { pthread_mutex_unlock(&f->trava); return NULL; }
    meu = f->prox++;
    pthread_mutex_unlock(&f->trava);
    { CatItem *d = f->t[meu].d;
      // Pronto = arte + sinopse. Arte so (metahub) ainda pode querer o
      // Cinemeta para texto; `ok` 1 sobrevive a compactacao.
      if (itemPronto(d)) f->t[meu].ok = 1;
      else f->t[meu].ok = enfeitar(d, f->t[meu].tipo, f->sessao); }
  }
}

// Roda a fila em TK_FIOS fios e espera todos.
static void enfeitarFila(FilaEnf *f) {
  pthread_t fios[TK_FIOS];
  int criados = 0, q;
  pthread_mutex_init(&f->trava, NULL);
  f->prox = 0;
  for (q = 0; q < TK_FIOS; q++)
    if (pthread_create(&fios[criados], NULL, fioEnfeitar, f) == 0) criados++;
  if (!criados) fioEnfeitar(f);      // sem fios: em serie, mesmo resultado
  for (q = 0; q < criados; q++) pthread_join(fios[q], NULL);
  pthread_mutex_destroy(&f->trava);
}

// ENFEITAR os n itens em TK_FIOS fios, e so entao compactar. Compacta quem
// ficou sem poster (id sem tt / sem metahub) ou "a seguir" cujo episodio o
// Cinemeta nao confirma — NAO compacta mais por falha generica do Cinemeta:
// a arte ja veio do metahub.
//
// Publico porque a fileira "Continuar assistindo" montada do progresso LOCAL
// (descoberta.c, sem Trakt) precisa exatamente do mesmo enfeite: tem imdb,
// tipo e porcentagem, e falta arte, sinopse e minutos restantes.
int trakt_enfeitar_lote_sessao(CatItem *saida, int n, uint64_t sessao) {
  int jaFeitos = 0, q0;
  if (!nv_perfil_sessao_atual(sessao) || n <= 0) return 0;
  // QUEM JA TEM TUDO NAO VOLTA A REDE. O item vindo do Trakt com
  // `?extended=full` chega com arte e sinopse (ver doBlocoTrakt); o item vindo
  // do progresso LOCAL chega zerado — metahub cobre a arte sem Cinemeta, e o
  // Cinemeta so e tentado para texto. Guarda por CONTEUDO, nao por origem.
  for (q0 = 0; q0 < n; q0++)
    if (itemPronto(&saida[q0])) jaFeitos++;
  if (jaFeitos) { printf("[enfeite] enfeite: %d de %d ja vieram prontos\n", jaFeitos, n);
                  fflush(stdout); }
  if (jaFeitos == n) return n;
  { FilaEnf fila;
    fila.t = calloc((size_t)n, sizeof(TarefaEnf));
    fila.n = n; fila.sessao = sessao;
    if (fila.t) {
      int q, r, w;
      for (q = 0; q < n; q++) {
        fila.t[q].d = &saida[q];
        snprintf(fila.t[q].tipo, sizeof fila.t[q].tipo, "%s", saida[q].tipo);
      }
      enfeitarFila(&fila);
      for (r = 0, w = 0; r < n; r++)
        if (fila.t[r].ok) { if (w != r) saida[w] = saida[r]; w++; }
      n = w;
      free(fila.t);
    } else {
      // Sem memoria para a fila: em serie, no proprio fio.
      int r, w;
      for (r = 0, w = 0; r < n; r++)
        if (itemPronto(&saida[r]) ||
            enfeitar(&saida[r], saida[r].tipo, sessao)) { if (w != r) saida[w] = saida[r]; w++; }
      n = w;
    } }
  return nv_perfil_sessao_atual(sessao) ? n : 0;
}

int trakt_enfeitar_lote(CatItem *saida, int n) {
  return trakt_enfeitar_lote_sessao(saida, n, nv_perfil_sessao_ler());
}
