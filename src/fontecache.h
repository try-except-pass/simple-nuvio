// Cache of recent movie/episode source lists, plus the background prefetch of
// the next episode (posplay). The prefetch only queries metadata (no video
// preload, no debrid) and gives way (fontecache_ceder) to any real request.
// An empty list is never stored.
#ifndef NV_FONTECACHE_H
#define NV_FONTECACHE_H
#include "streams.h"
#include <stdint.h>

// --- o lado de addons.c ---------------------------------------------------------

// A CONSULTA AOS ADDONS, SINCRONA E REENTRANTE — definida em addons.c e
// declarada aqui porque addons.h nao pode depender de streams.h (ver la).
// Pergunta a todos os addons de fonte por `id`/`tipo` com ate `fios` fios em
// paralelo e devolve a lista em *saida (o chamador libera com free). Nao toca no
// alvo, no estado nem no resultado de addons_buscar — e o que permite ao
// prefetch correr ao lado de uma busca real sem atropela-la. BLOQUEIA: chamar
// de fio proprio.
//
// `cancelado(ctx)`, quando dado, e consultado entre um addon e outro; devolvendo
// 1, os addons que faltam nao sao perguntados, o que ja veio e descartado e a
// funcao devolve -1 com *saida NULL. Devolve o numero de fontes (0 = nenhum
// addon respondeu com fonte) nos demais casos.
int  addons_consultar(const char *id, const char *tipo, const char *base, int fios,
                      int (*cancelado)(void *), void *ctx, Stream **saida);
int addons_consultar_sessao(const char *id, const char *tipo, const char *base, int fios,
                      int (*cancelado)(void *), void *ctx, Stream **saida, uint64_t sessao);

enum { FC_NADA = 0, FC_ACERTO };


// UM PEDIDO REAL VAI A REDE AGORA. O prefetch em curso, se houver, para de
// pedir aos addons que faltam e descarta o que juntou: uma lista pela metade
// nao pode ficar guardada como se fosse inteira. O download que ja esta no ar
// termina sozinho (libcurl nao interrompe), por isso o custo do cancelamento e
// no maximo FONTECACHE_FIOS respostas de addons a mais chegando.
void fontecache_ceder(void);

// Cancela e espera o fio de prefetch, e esvazia o cache. addons_encerrar chama.
void fontecache_encerrar(void);
// Invalida listas e pedidos antigos sem esperar a rede em curso.
void fontecache_abrir_sessao(void);

// Respostas VOD. A chave inclui conta/perfil,
// versao dos addons e origem, alem de id/tipo (o id inclui T/E em series).
// `geracao` e capturada antes da rede; limpar invalida tambem respostas tardias.
typedef struct {
  char conta[80];
  int perfil;
  unsigned addons, geracao;
  uint64_t sessao;
} FontecacheEscopo;
// UI: mesmo escopo que addons_buscar; proximo usa origem vazia (todos).
void addons_capturar_escopo(FontecacheEscopo *escopo);
int fontecache_precarregar_proximo(const char *id, const FontecacheEscopo *escopo);
void fontecache_cancelar_proximo(void);
unsigned fontecache_vod_geracao(void);
void fontecache_vod_limpar(void);
// Copia a resposta completa, sem truncar. `quando` e o fim da consulta original,
// nao o momento da publicacao na UI. Vazio/erro/lista grande ficam fora.
void fontecache_vod_guardar(const char *id, const char *tipo, const char *origem,
                            const FontecacheEscopo *escopo,
                            const Stream *lista, int n, Uint32 quando);
// Devolve uma copia e a idade original. A entrada continua disponivel ate o
// prazo original, sem prolongar a validade a cada acerto. Nenhuma rede aqui.
int fontecache_vod_pegar(const char *id, const char *tipo, const char *origem,
                        const FontecacheEscopo *escopo,
                        Stream **lista, int *n, Uint32 *idade);
// Recarregar/iniciar retry descarta a resposta anterior deste alvo.
void fontecache_vod_apagar(const char *id, const char *tipo, const char *origem,
                          const FontecacheEscopo *escopo);
#define FONTECACHE_VOD_MAX 2
#define FONTECACHE_VOD_BYTES (512u * 1024u)
#define FONTECACHE_VOD_VALIDADE_MS 30000

// VOD tem teto em bytes: duas listas de no maximo 512 KiB cada (1 MiB). Hoje cabem 63 fontes por lista; se
// Stream crescer, o limite de bytes continua valendo. Listas maiores seguem
// funcionando pela busca normal e nao entram no cache. So memoria, sem disco.

// Fios de rede do prefetch: dois, e nao os ADD_FIOS (12) da busca real. O
// prefetch divide o mesmo enlace com o pedido real que pode chegar a qualquer
// momento; metade dos fios e metade da concorrencia que ele impoe.
#define FONTECACHE_FIOS 2

#endif
