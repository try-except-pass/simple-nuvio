#include "fontecache.h"
#include "addons.h"
#include "player.h"
#include "perfisessao.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <pthread.h>

#if defined(__GNUC__) || defined(__clang__)
extern int addons_consultar_sessao(const char *, const char *, const char *, int,
    int (*)(void *), void *, Stream **, uint64_t) NV_PERFIL_OPCIONAL;
#endif
// O relogio e um macro para o teste poder avancar o tempo sem dormir. No app
// e SDL_GetTicks, o mesmo relogio de stream_idade_ms.
#ifndef FC_AGORA
#define FC_AGORA() SDL_GetTicks()
#endif


typedef struct {
  char    id[64];
  char    tipo[16];
  Stream *lista;          // malloc de n * sizeof(Stream); NULL = vaga
  int     n;
  uint64_t sessao;
  Uint32  quando;         // FC_AGORA() de quando a lista chegou
} Entrada;

// TUDO ABAIXO E COMPARTILHADO entre o fio da UI (engatilhar/pegar/avancar), o
// fio da busca principal (guardar) e o fio do prefetch. Uma trava so, no
// padrao de addTrava/legTrava em addons.c: as secoes sao curtas e nenhuma faz
// rede com a trava tomada.
static pthread_mutex_t trava = PTHREAD_MUTEX_INITIALIZER;
typedef struct {
  Entrada resposta;
  FontecacheEscopo escopo;
  char origem[600];
} EntradaVod;
static EntradaVod vod[FONTECACHE_VOD_MAX];
static unsigned vodGeracao;

// O prefetch em curso. `emCurso` e o id na rede; `cancelar` e lido pelo fio de
// rede entre um addon e outro; `criado` diz se ha um pthread_t para juntar
// (o padrao de fioLegCriado), porque um fio terminado que ninguem junta vaza.
static pthread_t fio;
static int    vivo, criado;
static char   emCurso[64];
static int    cancelar;
static FontecacheEscopo preEscopo;
static uint64_t preSessao;


// Com a trava tomada.
static void soltar(Entrada *e) {
  free(e->lista);
  memset(e, 0, sizeof *e);
}








static int ehVod(const char *tipo) {
  return tipo && (!strcmp(tipo, "movie") || !strcmp(tipo, "series"));
}

static int mesmoEscopo(const FontecacheEscopo *a, const FontecacheEscopo *b) {
  return a->sessao == b->sessao && a->perfil == b->perfil && a->addons == b->addons &&
         a->geracao == b->geracao && !strcmp(a->conta, b->conta);
}

// Com a trava. Uma troca de conta/perfil/configuracao tambem solta os dados
// anteriores, em vez de deixa-los ocupados ate alguem pedir o mesmo titulo.
static void podarVod(const FontecacheEscopo *escopo, Uint32 agora) {
  for (int i = 0; i < FONTECACHE_VOD_MAX; i++) {
    Entrada *e = &vod[i].resposta;
    if (e->lista && ((Uint32)(agora - e->quando) >= FONTECACHE_VOD_VALIDADE_MS ||
                    !mesmoEscopo(&vod[i].escopo, escopo)))
      soltar(e);
  }
}

unsigned fontecache_vod_geracao(void) {
  unsigned g;
  pthread_mutex_lock(&trava);
  g = vodGeracao;
  pthread_mutex_unlock(&trava);
  return g;
}

void fontecache_vod_limpar(void) {
  pthread_mutex_lock(&trava);
  vodGeracao++;
  if (vivo) cancelar = 1;
  for (int i = 0; i < FONTECACHE_VOD_MAX; i++) soltar(&vod[i].resposta);
  pthread_mutex_unlock(&trava);
}

static int guardarVodSemTrava(const char *id, const char *tipo, const char *origem,
                            const FontecacheEscopo *escopo,
                            const Stream *lista, int n, Uint32 quando) {
  int alvo = -1;
  Uint32 agora = FC_AGORA();
  Stream *copia;
  size_t bytes;
  origem = origem ? origem : "";
  if (!id || !*id || !ehVod(tipo) || !escopo || !lista || n <= 0 ||
      strlen(id) >= sizeof vod[0].resposta.id ||
      strlen(origem) >= sizeof vod[0].origem ||
      (size_t)n > FONTECACHE_VOD_BYTES / sizeof(Stream) ||
      (Uint32)(agora - quando) >= FONTECACHE_VOD_VALIDADE_MS) return 0;
  bytes = sizeof(Stream) * (size_t)n;
  if (!nv_perfil_sessao_atual(escopo->sessao) || escopo->geracao != vodGeracao) return 0;
  podarVod(escopo, agora);
  for (int i = 0; i < FONTECACHE_VOD_MAX; i++)
    if (vod[i].resposta.lista && !strcmp(vod[i].resposta.id, id) &&
        !strcmp(vod[i].resposta.tipo, tipo) && !strcmp(vod[i].origem, origem)) {
      alvo = i; break;
    }
  if (alvo < 0)
    for (int i = 0; i < FONTECACHE_VOD_MAX; i++)
      if (!vod[i].resposta.lista) { alvo = i; break; }
  if (alvo < 0) {
    alvo = 0;
    for (int i = 1; i < FONTECACHE_VOD_MAX; i++)
      if ((Uint32)(agora - vod[i].resposta.quando) >
          (Uint32)(agora - vod[alvo].resposta.quando)) alvo = i;
  }
  // Solta antes de alocar: mesmo a substituicao respeita o teto do cache.
  soltar(&vod[alvo].resposta);
  copia = malloc(bytes);
  if (copia) {
    Entrada *e = &vod[alvo].resposta;
    memcpy(copia, lista, bytes);
    snprintf(e->id, sizeof e->id, "%s", id);
    snprintf(e->tipo, sizeof e->tipo, "%s", tipo);
    e->lista = copia; e->n = n; e->quando = quando;
    vod[alvo].escopo = *escopo;
    snprintf(vod[alvo].origem, sizeof vod[alvo].origem, "%s", origem);
  }
  return copia != NULL;
}

void fontecache_vod_guardar(const char *id, const char *tipo, const char *origem,
                            const FontecacheEscopo *escopo,
                            const Stream *lista, int n, Uint32 quando) {
  pthread_mutex_lock(&trava);
  guardarVodSemTrava(id, tipo, origem, escopo, lista, n, quando);
  pthread_mutex_unlock(&trava);
}

int fontecache_vod_pegar(const char *id, const char *tipo, const char *origem,
                        const FontecacheEscopo *escopo,
                        Stream **lista, int *n, Uint32 *idade) {
  int r = FC_NADA;
  Uint32 agora = FC_AGORA();
  if (lista) *lista = NULL;
  if (n) *n = 0;
  if (idade) *idade = 0;
  if (!id || !*id || !ehVod(tipo) || !escopo || !lista || !n) return FC_NADA;
  origem = origem ? origem : "";
  pthread_mutex_lock(&trava);
  if (!nv_perfil_sessao_atual(escopo->sessao) || escopo->geracao != vodGeracao) { pthread_mutex_unlock(&trava); return FC_NADA; }
  podarVod(escopo, agora);
  for (int i = 0; i < FONTECACHE_VOD_MAX; i++) {
    Entrada *e = &vod[i].resposta;
    if (!e->lista || strcmp(e->id, id) || strcmp(e->tipo, tipo) ||
        strcmp(vod[i].origem, origem)) continue;
    *lista = malloc(sizeof(Stream) * (size_t)e->n);
    if (*lista) {
      memcpy(*lista, e->lista, sizeof(Stream) * (size_t)e->n);
      *n = e->n;
      if (idade) *idade = agora - e->quando;
      r = FC_ACERTO;
    }
    break;
  }
  pthread_mutex_unlock(&trava);
  return r;
}

void fontecache_vod_apagar(const char *id, const char *tipo, const char *origem,
                          const FontecacheEscopo *escopo) {
  if (!id || !tipo || !escopo) return;
  origem = origem ? origem : "";
  pthread_mutex_lock(&trava);
  for (int i = 0; i < FONTECACHE_VOD_MAX; i++) {
    Entrada *e = &vod[i].resposta;
    if (e->lista && mesmoEscopo(&vod[i].escopo, escopo) &&
        !strcmp(e->id, id) && !strcmp(e->tipo, tipo) &&
        !strcmp(vod[i].origem, origem)) soltar(e);
  }
  pthread_mutex_unlock(&trava);
}

// --- o fio de prefetch ------------------------------------------------------------

static int cancelado(void *u) {
  int c;
  (void)u;
  pthread_mutex_lock(&trava); c = cancelar || !nv_perfil_sessao_atual(preSessao); pthread_mutex_unlock(&trava);
  return c;
}

static void *prefetch(void *u) {
  Stream *lista = NULL;
  char id[64];
  int n;
  uint64_t sessao;
  FontecacheEscopo escopo;
  Uint32 inicio = FC_AGORA();
  (void)u;
  pthread_mutex_lock(&trava);
  snprintf(id, sizeof id, "%s", emCurso);
  sessao = preSessao; escopo = preEscopo;
  pthread_mutex_unlock(&trava);

  n = -1;
  if (nv_perfil_sessao_atual(sessao)) {
#if defined(__GNUC__) || defined(__clang__)
    if (!addons_consultar_sessao)
      n = addons_consultar(id, "series", "", FONTECACHE_FIOS, cancelado, NULL, &lista);
    else
#endif
      n = addons_consultar_sessao(id, "series", "",
                                 FONTECACHE_FIOS, cancelado, NULL, &lista, sessao);
  }

  int atual = nv_perfil_sessao_travar(sessao);
  pthread_mutex_lock(&trava);
  if (cancelar || !atual) {
    // Cedeu a um pedido real, ou o app esta fechando. O que veio pode estar
    // pela metade: fora.
    printf("[fontecache] %s: prefetch cedeu (%d fontes descartadas)\n", id, n > 0 ? n : 0);
  } else if (guardarVodSemTrava(id, "series", "", &escopo, lista, n, FC_AGORA())) {
    printf("[proximo] fontes do proximo pre-carregadas: %s %d fontes (%u ms)\n",
           id, n, (unsigned)(FC_AGORA() - inicio));
  }
  emCurso[0] = 0;
  vivo = 0;
  pthread_mutex_unlock(&trava);
  if (atual) nv_perfil_sessao_destravar();
  free(lista);
  fflush(stdout);
  return NULL;
}


// Chamado pela UI;
// nunca ocupa o estado/resultado da busca real de addons.c.
int fontecache_precarregar_proximo(const char *id, const FontecacheEscopo *escopo) {
  int juntar, ok;
  if (!id || !*id || strlen(id) >= sizeof emCurso || !escopo || addons_ocupado()) return 0;
  pthread_mutex_lock(&trava);
  if (vivo) { pthread_mutex_unlock(&trava); return 0; }
  juntar = criado;
  pthread_mutex_unlock(&trava);
  if (juntar) pthread_join(fio, NULL);
  pthread_mutex_lock(&trava);
  criado = 0; cancelar = 0; vivo = 1;
  preEscopo = *escopo; preSessao = escopo->sessao;
  snprintf(emCurso, sizeof emCurso, "%s", id);
  ok = pthread_create(&fio, NULL, prefetch, NULL) == 0;
  if (ok) criado = 1;
  else { vivo = 0; emCurso[0] = 0; }
  pthread_mutex_unlock(&trava);
  return ok;
}

void fontecache_cancelar_proximo(void) {
  pthread_mutex_lock(&trava);
  if (vivo) cancelar = 1;
  pthread_mutex_unlock(&trava);
}



void fontecache_ceder(void) {
  pthread_mutex_lock(&trava);
  if (vivo) cancelar = 1;
  pthread_mutex_unlock(&trava);
}

void fontecache_abrir_sessao(void) {
  int i;
  pthread_mutex_lock(&trava);
  cancelar = 1;
  vodGeracao++;
  for (i = 0; i < FONTECACHE_VOD_MAX; i++) soltar(&vod[i].resposta);
  pthread_mutex_unlock(&trava);
}

void fontecache_encerrar(void) {
  int juntar, i;
  pthread_mutex_lock(&trava);
  cancelar = 1;
  juntar = criado;
  pthread_mutex_unlock(&trava);
  if (juntar) pthread_join(fio, NULL);
  pthread_mutex_lock(&trava);
  criado = vivo = 0;
  emCurso[0] = 0;
  vodGeracao++;
  for (i = 0; i < FONTECACHE_VOD_MAX; i++) soltar(&vod[i].resposta);
  pthread_mutex_unlock(&trava);
}
