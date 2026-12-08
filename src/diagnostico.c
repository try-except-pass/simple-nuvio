// Diagnostico sob demanda dos addons e do caminho de artes, e o OTIMIZADOR que
// aplica um perfil so depois de provar que ele nao piora.
//
// Este modulo mede o que esta sob controle do Nuvio e deixa claro quando um
// defeito esta no servidor externo. Nenhuma URL completa, token ou titulo
// pessoal entra no relatorio.
//
// O FLUXO, na ordem em que acontece:
//   1. fio do diagnostico: manifestos, catalogos, fontes de video e os assets
//      dos manifestos (como sempre foi);
//   2. fio do diagnostico: CADA FONTE DE ARTE que o app sabe usar para fundo e
//      logo (catalogo, Metahub, TMDB via /find, Trakt via /search/imdb, logo),
//      na mesma amostra de ate 3 titulos: resolucao, download, bytes, tamanho;
//   3. fio de desenho: a amostra de artes pelo CACHE DE TEXTURAS, tres vezes —
//      frio (enche o disco), ANTES (perfil atual, disco quente) e DEPOIS (o
//      candidato aplicado, a mesma amostra esquecida e pedida de novo). E o
//      fio de desenho porque tex_obter e tex_esquecer mexem em textura GL;
//   4. comparacao (ptv_decidir): pior -> o anterior volta SOZINHO e a tela
//      diz o motivo; dentro do ruido (sem ganho alem da margem) -> o anterior
//      tambem volta, `mantido_ruido`; ganho medido -> o perfil fica e vai
//      para o disco;
//   5. fio do diagnostico: relatorio (stored locally only).
//
// A FONTE DO DESTAQUE (ajuste do usuario) NUNCA muda sozinha: a medicao por
// fonte vira uma PROPOSTA escrita na tela, e so o botao "Aplicar sugestao"
// troca o ajuste — com o mesmo reteste e a mesma volta automatica.
#include "diagnostico.h"
#include "addons.h"
#include "artehero.h"
#include "artereserva.h"
#include "catalogo.h"
#include "dados.h"
#include "gfx.h"
#include "idioma.h"
#include "ajustes.h"
#include "layout.h"
#include "teclavoltar.h"
#include "perfiltv.h"
#include "rede.h"
#include "tex_cache.h"
#include "text.h"
#include "js.h"
#include "ponteiro.h"
#include "rolagemtoque.h"
#include "telefoneui.h"
#include "telefonecartao.h"
#include "plrui.h"
#include <stdatomic.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifndef NV_VERSAO
#define NV_VERSAO "dev"
#endif
#ifndef NV_DIAG_AUTO_OPT
/* LIGADA desde 22/09/2026. Ficou desligada enquanto nao havia reteste: aplicar
 * um perfil sem comparar era inventar ganho. Agora o candidato so fica se a
 * MESMA amostra, medida antes e depois pelo cache de texturas, nao piorou; se
 * piorou, o anterior volta sozinho (concluirComparacao). -DNV_DIAG_AUTO_OPT=0
 * volta ao modo so-relatorio para um build de medicao. */
#define NV_DIAG_AUTO_OPT 1
#endif

#define DIAG_MAX_ADDONS 32
#define DIAG_MAX_ASSETS 12
#define DIAG_TIMEOUT_S  6
#define DIAG_SESSAO_MS (8u * 60u * 1000u)
#define DIAG_MANIFEST_MAX (512L * 1024L)
#define DIAG_STREAM_MAX   (1024L * 1024L)
#define DIAG_ASSET_MAX    (12L * 1024L * 1024L)
// Amostra: 3 titulos (os mesmos das fontes de video) e ate 10 artes pelo cache.
#define DIAG_MAX_TITULOS 3
#define DIAG_MAX_ARTES   10
// Largura do cartaz pedido na amostra: a do card em pe da home (212 dp) com a
// folga de decode. O numero exato nao importa, importa ser o MESMO nos passes.
#define DIAG_LARG_CARTAZ 240.0f
// Prazo de UM passe pelo cache. 12 s cobrem 10 artes com disco quente mesmo
// na Samsung (fundo de 1280 decodificado em ~1,5 s, medido em 17/09); o que
// passar disso conta como falha do passe, nao trava o diagnostico.
#define DIAG_PASSE_PRAZO_MS 12000u
// Se a tela sair de cena no meio dos passes (a barra lateral abre por cima),
// o fio do diagnostico desiste em 90 s e desfaz o experimento sozinho.
#define DIAG_PASSES_MAX_MS 90000u

typedef enum {
  DR_UNUSED = 0, DR_OK, DR_DESATIVADO, DR_OFFLINE, DR_AUTH,
  DR_NOT_FOUND, DR_RATE_LIMIT, DR_INVALIDO, DR_VAZIO, DR_SERVIDOR,
  DR_INCOMPATIVEL
} DiagResultado;

// O que a aplicacao automatica fez, para a tela e para o relatorio.
typedef enum {
  DA_NENHUM = 0,
  DA_MANTIDO,          // candidato aplicado, reteste passou na margem (ptv_decidir)
  DA_RESTAURADO_AUTO,  // reteste piorou: o anterior voltou sozinho
  DA_IGUAL,            // o candidato e o que ja vale
  DA_SEM_AMOSTRA,      // nenhuma arte para comparar
  DA_SEM_CHECKPOINT,   // nao deu para gravar o checkpoint: nada aplicado
  DA_DESLIGADO,        // build com NV_DIAG_AUTO_OPT=0
  DA_CANCELADO,        // Voltar no meio: o anterior voltou
  DA_RESTAURADO_MANUAL, // a pessoa pediu o anterior
  DA_RUIDO,            // nao piorou, mas nao ganhou alem da margem: o anterior voltou
  DA_SEM_PERFIL,       // perfil aprovado nao gravou: o anterior voltou
  DA_LIMITADO,         // o cache recusou todas as mudancas solicitadas
  DA_ALTERADO,         // escolha local mudou durante a amostra: nao aprovar
  DA_RESTAURADO_SESSAO // runtime restaurado, persistencia recusou a volta
} DiagAplicacao;

// O botao "Aplicar sugestao" da arte do destaque.
typedef enum { DS_NENHUMA = 0, DS_PROPOSTA, DS_TESTANDO, DS_MANTIDA, DS_DESFEITA } DiagSugEstado;

typedef struct {
  char nome[64];
  char host[160];
  char resultado[32];
  int ativo;
  int http;
  int bytes;
  int manifest_ms;
  int catalog_http;
  int catalog_ms;
  int catalog_ok;
  int stream_ms;
  int asset_ms;
  int asset_bytes;
  int catalogo;
  int stream;
  int legenda;
} DiagAddon;

typedef struct {
  char url[512];
  int heroi;
  int feito, ok, ms;
} DiagArte;

typedef struct {
  _Atomic int estado; // 0 parado, 1 rodando, 2 pronto, 3 cancelado, 4 falhou
  _Atomic int fase;   // 1 addons, 2 fontes de arte, 3 frio, 4 antes, 5 depois, 6 relatorio
  _Atomic int total;
  _Atomic int feitos;
  _Atomic int cancelado;
  _Atomic int sondasProntas;   // fio -> desenho: fases 1 e 2 acabaram
  _Atomic int passesProntos;   // desenho -> fio: comparacao decidida
  _Atomic int experimento;     // 0 nenhum, 1 teste, 2 dono desenho, -1 timeout
  _Atomic int sugPronta;       // fio da sugestao terminou a medida
  SDL_Thread *fio, *fioSug;
  DiagnosticoModo modo;
  char id[40];
  DiagAddon addon[DIAG_MAX_ADDONS];
  int nAddon;
  int nAssets;
  int imagensOk;
  int imagensFalhas;
  int assetsMs;
  int assetsBytes;
  char assetUrl[DIAG_MAX_ASSETS][512];
  int manifestMs;
  int catalogMs;
  int streamMs;
  int manifestOk;
  int manifestFalhas;
  int catalogOk;
  int catalogFalhas;
  int streamOk;
  int streamFalhas;
  // Amostra de titulos, COPIADA no fio de desenho: artehero devolve buffer
  // estatico e cat_item muda quando o catalogo recarrega.
  CatItem titulo[DIAG_MAX_TITULOS];
  int nTitulo;
  char fonteUrl[DIAG_MAX_TITULOS][PTV_N_FONTES][512];
  PtvFonte fonte[PTV_N_FONTES];
  // O CARD de cada titulo com os ajustes em vigor, e a assinatura do que cada
  // download devolveu (url real + FNV dos bytes): e o que decide
  // `igual_ao_card` por fonte (medirFontesDeArte).
  char cardUrl[DIAG_MAX_TITULOS][512];
  char realUrl[DIAG_MAX_TITULOS][PTV_N_FONTES][600];
  unsigned long long hashArte[DIAG_MAX_TITULOS][PTV_N_FONTES];
  long bytesArte[DIAG_MAX_TITULOS][PTV_N_FONTES];
  int fontesMs;
  // Passes pelo cache de texturas.
  DiagArte arte[DIAG_MAX_ARTES];
  int nArte;
  int passe;              // 0 nenhum, 1 frio, 2 antes, 3 depois
  Uint32 passeIni;
  int passePior;
  long passeDesp0;
  // Arte VISIVEL despejada desde o arranque ate o passe frio: o sinal de falta
  // de memoria que justifica subir o orcamento (ptv_decidir).
  long despSessao;
  PtvMedida medFrio, medAntes, medDepois;
  PtvPerfil perfAntes, perfCand, perfTeste;
  int travadoTeste;
  int autoAntes, autoTeste;   // Automatico anterior e temporario, fora do manual
  int travadoMb;
  char *cfgAntes;         // o perfil aprovado que valia antes (ou NULL)
  DiagAplicacao aplicacao;
  const char *motivo;
  // Sugestao de arte do destaque.
  PtvSugestao sug;
  DiagSugEstado sugEstado;
  int sugCalculada;
  int sugFonteAntes, sugDifAntes;
  char sugUrlA[DIAG_MAX_TITULOS][512], sugUrlB[DIAG_MAX_TITULOS][512];
  PtvMedida sugA, sugB;
  const char *sugMotivo;
  int intro;
  int botao;
  Uint32 inicioMs;
  int coberturaParcial;
  char erro[128];
  char relatorio[20000];
} Diagnostico;

static Diagnostico d;
static int focoModo;
static int sairTela;
static int introGlobal;
static int introDecidido;

static const char *gargaloPrincipal(void);

static int apresentacaoVista(void) {
  char *marca = dados_ler("diagnostico-otimizacao-intro.cfg");
  int vista = marca != NULL;
  free(marca);
  return vista;
}

static int sessaoExpirada(void) {
  return d.inicioMs && SDL_GetTicks() - d.inicioMs >= DIAG_SESSAO_MS;
}

static RedeControle controleDiagnostico(long maxBytes) {
  RedeControle c;
  c.max_bytes = maxBytes;
  c.cancelado = (volatile int *)&d.cancelado;
  return c;
}

// SEM dados_fs_travar EM VOLTA de dados_gravar/ler/apagar: cada um ja trava
// por dentro, e a trava do Tizen nao e recursiva. As duas juntas no fio de
// desenho congelavam a Samsung no OK da apresentacao (issue #113, 1.4.2); na
// LG a trava e vazia e nada aparecia. tests/diagnostico.sh liga a trava real.
static void marcarApresentacaoVista(void) {
  dados_gravar("diagnostico-otimizacao-intro.cfg", "versao=1\n");
}

static void campoSeguro(char *dst, size_t cap, const char *src) {
  size_t n = 0;
  if (!dst || !cap) return;
  if (!src) src = "";
  while (*src && n + 1 < cap) {
    unsigned char c = (unsigned char)*src++;
    dst[n++] = (c < 0x20 || c == '|' || c == '=' || c == '\n' || c == '\r') ? '_' : (char)c;
  }
  dst[n] = 0;
}

static const char *resultadoNome(DiagResultado r) {
  switch (r) {
    case DR_OK: return "ok";
    case DR_DESATIVADO: return "desativado";
    case DR_OFFLINE: return "sem_resposta";
    case DR_AUTH: return "autenticacao";
    case DR_NOT_FOUND: return "nao_encontrado";
    case DR_RATE_LIMIT: return "limite";
    case DR_INVALIDO: return "invalido";
    case DR_VAZIO: return "vazio";
    case DR_SERVIDOR: return "erro_servidor";
    case DR_INCOMPATIVEL: return "incompativel";
    default: return "desconhecido";
  }
}

static const char *aplicacaoNome(DiagAplicacao a) {
  switch (a) {
    case DA_MANTIDO: return "aplicada";
    case DA_RESTAURADO_AUTO: return "restaurada_auto";
    case DA_IGUAL: return "ja_no_perfil";
    case DA_SEM_AMOSTRA: return "sem_amostra";
    case DA_SEM_CHECKPOINT: return "sem_checkpoint";
    case DA_DESLIGADO: return "padrao_mantido";
    case DA_CANCELADO: return "cancelada";
    case DA_RESTAURADO_MANUAL: return "restaurada_manual";
    case DA_RUIDO: return "mantido_ruido";
    case DA_SEM_PERFIL: return "sem_perfil";
    case DA_LIMITADO: return "limitada";
    case DA_ALTERADO: return "alterada_durante_teste";
    case DA_RESTAURADO_SESSAO: return "restaurada_sessao";
    default: return "sem_acao";
  }
}

static int jsonValido(const char *corpo) {
  const char *fim;
  if (!corpo || (corpo[0] != '{' && corpo[0] != '[')) return 0;
  fim = js_fim(corpo);
  if (!fim || fim == corpo) return 0;
  while (*fim && (unsigned char)*fim <= ' ') fim++;
  return *fim == 0;
}

static DiagResultado classificar(int status, const char *corpo) {
  if (status == 401 || status == 403) return DR_AUTH;
  if (status == 404) return DR_NOT_FOUND;
  if (status == 429) return DR_RATE_LIMIT;
  if (status >= 500) return DR_SERVIDOR;
  if (!corpo) return DR_OFFLINE;
  if (!corpo[0]) return DR_VAZIO;
  if (!jsonValido(corpo)) return DR_INVALIDO;
  return DR_OK;
}

// Id do titulo da amostra `ordem`. Le a COPIA feita no fio de desenho: o
// catalogo pode recarregar enquanto o fio do diagnostico roda.
static const char *amostraTitulo(int ordem) {
  if (d.nTitulo > 0) return d.titulo[ordem % d.nTitulo].imdb;
  return "tt0111161";
}

// O ENDPOINT DE FONTES do addon `i` para o filme `id`, medido. E o MESMO
// pedido nos dois testes: o diagnostico so conta tempo e status (e joga o
// corpo fora).
static char *baixarFontesAddon(int i, const char *id, const RedeControle *controle,
                               RedeMedida *medida) {
  char url[NV_ADDON_PEDIDO_MAX];
  // Pedido cortado nao sai (addonurl.h): mediria outra URL como se fosse o addon.
  if (!nv_addon_pedido_coube(addons_nome(i), nv_addon_url(url, sizeof url, addons_base(i),
                                                      "/stream/movie/%s.json", id), sizeof url)) {
    if (medida) memset(medida, 0, sizeof *medida);
    return NULL;
  }
  return rede_baixar_medido_controle(url, DIAG_TIMEOUT_S, NULL, controle, medida);
}

static int fontesRespondeu(const char *corpo, const RedeMedida *m) {
  return corpo && m->status >= 200 && m->status < 300 && !m->limitado && jsonValido(corpo);
}

static int extrairUrl(const char *json, const char *campo, char *dst, size_t cap) {
  const char *p, *q;
  size_t n;
  if (!json || !campo || !dst || cap < 2) return 0;
  dst[0] = 0;
  p = strstr(json, campo);
  if (!p) return 0;
  p = strchr(p, ':');
  if (!p) return 0;
  p++;
  while (*p == ' ' || *p == '\t') p++;
  if (*p != '"') return 0;
  p++;
  q = p;
  while (*q && *q != '"') {
    if (*q == '\\' && q[1]) q += 2; else q++;
  }
  n = (size_t)(q - p);
  if (!n || n >= cap) return 0;
  memcpy(dst, p, n);
  dst[n] = 0;
  return !strncmp(dst, "http://", 7) || !strncmp(dst, "https://", 8);
}

static void medirAsset(const char *url) {
  Uint32 inicio;
  long n = 0;
  char *corpo;
  RedeMedida medida;
  RedeControle controle = controleDiagnostico(DIAG_ASSET_MAX);
  if (!url || !*url || d.nAssets >= DIAG_MAX_ASSETS || atomic_load(&d.cancelado)) return;
  if (sessaoExpirada()) { d.coberturaParcial = 1; return; }
  snprintf(d.assetUrl[d.nAssets], sizeof d.assetUrl[d.nAssets], "%s", url);
  inicio = SDL_GetTicks();
  corpo = rede_baixar_bin_medido_controle(url, DIAG_TIMEOUT_S, NULL, &controle, &n, &medida);
  d.assetsMs += (int)(SDL_GetTicks() - inicio);
  if (corpo && n > 0) {
    d.imagensOk++;
    d.assetsBytes += (int)(n > 2147483647L ? 2147483647L : n);
  } else if (!medida.cancelado) d.imagensFalhas++;
  d.nAssets++;
  if (medida.cancelado) atomic_store(&d.cancelado, 1);
  free(corpo);
}

// UMA ARTE DE UMA FONTE: resolucao (so url virtual: TMDB /find ou Trakt
// /search/imdb, sem cache — e o custo que o fio de rede do tex_cache paga uma
// vez por titulo) e download, com bytes e o tamanho lido do cabecalho.
// Fora do fio de desenho: so rede e aritmetica.
static int medirUrlArte(const char *url, int *resolveMs, int *downloadMs,
                        long *bytes, int *w, int *h,
                        char *final, size_t nFinal, unsigned long long *hash) {
  char real[600];
  const char *alvo = url;
  Uint32 t0;
  long n = 0;
  char *corpo;
  RedeMedida medida;
  RedeControle controle = controleDiagnostico(DIAG_ASSET_MAX);
  *resolveMs = *downloadMs = 0; *bytes = 0; *w = *h = 0;
  if (!url || !*url) return 0;
  t0 = SDL_GetTicks();
  { int r = arte_fonte_resolver(url, real, sizeof real);
    *resolveMs = (int)(SDL_GetTicks() - t0);
    if (r < 0) return 0;
    if (r > 0) alvo = real; }
  corpo = rede_baixar_bin_medido_controle(alvo, DIAG_TIMEOUT_S, NULL, &controle, &n, &medida);
  *downloadMs = (int)medida.ms;
  if (medida.cancelado) atomic_store(&d.cancelado, 1);
  if (!corpo || n <= 0 || medida.status >= 400) { free(corpo); return 0; }
  *bytes = n;
  ptv_dimensoes((const unsigned char *)corpo, n, w, h);
  if (final && nFinal) snprintf(final, nFinal, "%s", alvo);
  if (hash) *hash = arte_bytes_hash(corpo, n);
  free(corpo);
  return 1;
}

// A MESMA ARTE DO CARD? Mesma url real (o tamanho do TMDB e o medium/full do
// Trakt nao contam: e a mesma foto) ou mesmos bytes. O catalogo do Cinemeta e
// o metahub pelo id caem aqui pelos bytes (1763947 nos dois no relatorio
// 1669). A mesma foto REENCODADA (metahub x backdrop do TMDB) nao: isso so
// comparando pixels, e o relatorio diz que a comparacao e por arquivo.
static void chaveArte(const char *u, char *k, size_t n) {
  const char *p = strstr(u, "/t/p/");
  if (p && (p = strchr(p + 5, '/')) != NULL) { snprintf(k, n, "tmdb%s", p); return; }
  if (strstr(u, "media.trakt.tv/") && ((p = strstr(u, "/medium/")) || (p = strstr(u, "/full/")))) {
    snprintf(k, n, "trakt%s", strchr(p + 1, '/')); return;
  }
  snprintf(k, n, "%s", u);
}
static int mesmaArte(int t, int a, int b) {
  char ka[640], kb[640];
  if (!d.realUrl[t][a][0] || !d.realUrl[t][b][0]) return 0;
  chaveArte(d.realUrl[t][a], ka, sizeof ka);
  chaveArte(d.realUrl[t][b], kb, sizeof kb);
  if (!strcmp(ka, kb)) return 1;
  return d.bytesArte[t][a] == d.bytesArte[t][b] && d.hashArte[t][a] == d.hashArte[t][b];
}

// TODAS as fontes de fundo (catalogo, Metahub, TMDB, Trakt, Apple TV,
// fanart.tv, anime e o outro do TMDB) e o logo, por titulo; depois o CARD do
// titulo — que quase sempre e uma das urls ja medidas (a do catalogo) e entao
// nao custa download — e a comparacao de cada fonte com ele.
static void medirFontesDeArte(void) {
  int t, f;
  for (t = 0; t < d.nTitulo; t++) {
    int card = -1;
    for (f = 1; f < PTV_N_FONTES; f++) {
      PtvFonte *s = &d.fonte[f];
      int rMs, dMs, w, h;
      long b;
      if (!d.fonteUrl[t][f][0]) continue;
      if (atomic_load(&d.cancelado)) return;
      if (sessaoExpirada()) { d.coberturaParcial = 1; return; }
      if (medirUrlArte(d.fonteUrl[t][f], &rMs, &dMs, &b, &w, &h,
                       d.realUrl[t][f], sizeof d.realUrl[t][f], &d.hashArte[t][f])) {
        s->ok++;
        s->bytes += b;
        s->downloadOkMs += dMs;
        d.bytesArte[t][f] = b;
        if (w > 0) { s->largura = w; s->altura = h; }
      } else s->falhas++;
      s->resolveMs += rMs;
      s->downloadMs += dMs;
      if (dMs > s->downloadPiorMs) s->downloadPiorMs = dMs;
      d.fontesMs += rMs + dMs;
      atomic_fetch_add(&d.feitos, 1);
    }
    for (f = 1; f <= PTV_FONTE_FUNDO_MAX && card < 0; f++)
      if (d.cardUrl[t][0] && !strcmp(d.cardUrl[t], d.fonteUrl[t][f]) && d.realUrl[t][f][0]) card = f;
    if (card < 0 && d.cardUrl[t][0]) {
      // Card fora das fontes (still, cartaz, url de addon): baixa uma vez,
      // fora dos tempos por fonte, na celula 0 (nenhuma fonte usa o 0).
      int rMs, dMs, w, h;
      long b;
      if (medirUrlArte(d.cardUrl[t], &rMs, &dMs, &b, &w, &h,
                       d.realUrl[t][0], sizeof d.realUrl[t][0], &d.hashArte[t][0])) {
        d.bytesArte[t][0] = b;
        card = 0;
      }
    }
    if (card < 0) continue;
    for (f = 1; f <= PTV_FONTE_FUNDO_MAX; f++)
      if (f != card && d.realUrl[t][f][0] && mesmaArte(t, f, card)) d.fonte[f].iguais++;
    // A fonte que E o card conta como igual a ele, por definicao.
    if (card > 0) d.fonte[card].iguais++;
  }
}

// ---------------------------------------------------------------------------
// PERFIL: aplicar, restaurar, persistir.

static void aplicarPerfilTex(const PtvPerfil *pf, int travado) {
  // O orcamento so muda quando nao ha escolha manual (Ajustes, NV_TEX_MB_FIXO
  // do alto-cache, NUVIO_TEX_MB): o perfil troca o que "Automatico" significa.
  if (!travado) tex_definir_orcamento_auto_mb(pf->texMb);
  tex_definir_fios_rede(pf->fiosRede);
  tex_definir_teto_heroi(pf->heroiLarg);
}

static void perfilAtual(PtvPerfil *pf, int *travado, long *mem) {
  int mb = 0, fixo = 0;
  long m = 0;
  tex_orcamento_info(&mb, &m, &fixo, NULL);
  pf->texMb = mb;
  pf->fiosRede = tex_fios_rede();
  pf->heroiLarg = tex_teto_heroi_perfil();
  if (pf->heroiLarg <= 0) pf->heroiLarg = ptv_heroi_max(ptv_plataforma(), m);
  if (travado) *travado = fixo ? mb : 0;
  if (mem) *mem = m;
}

// Resultado e perfil EM USO, lido do cache. O candidato continua no relatorio
// e na etapa de teste, mas nao pode aparecer como aplicado depois de rollback.
static void perfilDoResultado(PtvPerfil *antes, PtvPerfil *atual) {
  perfilAtual(atual, NULL, NULL);
  *antes = d.aplicacao == DA_MANTIDO ? d.perfAntes : *atual;
}

static int perfilIgual(const PtvPerfil *a, const PtvPerfil *b) {
  return a->texMb == b->texMb && a->fiosRede == b->fiosRede && a->heroiLarg == b->heroiLarg;
}

static const char *modoNome(void) {
  return d.modo == DIAG_DESEMPENHO ? "desempenho" : "qualidade";
}

static void restaurarAutomaticoTeste(void) {
  // Uma escolha automatica nova tambem pode substituir o candidato. So
  // devolva o automatico antigo se o temporario desta rodada ainda vigora.
  if (tex_orcamento_auto_mb() == d.autoTeste)
    tex_definir_orcamento_auto_mb(d.autoAntes);
}

static void restaurarAntes(void) {
  // A escolha manual pode ter chegado DEPOIS de aplicar o candidato. O
  // setter conserva essa escolha ativa e devolve o automatico anterior por
  // baixo dela, para que Automatico nao promova um perfil nunca aprovado.
  restaurarAutomaticoTeste();
  tex_definir_fios_rede(d.perfAntes.fiosRede);
  tex_definir_teto_heroi(d.perfAntes.heroiLarg);
  { PtvPerfil atual;
    perfilAtual(&atual, NULL, NULL);
    printf("[diagnostico] previous image profile restored: active %d MB, %d workers, hero %d px; automatic %d MB\n",
           atual.texMb, atual.fiosRede, atual.heroiLarg, tex_orcamento_auto_mb()); }
  fflush(stdout);
}

// Quem pega o experimento o desfaz. Fio de desenho (Voltar, reteste pior) ou
// fio do diagnostico (tela fora de cena): a troca atomica garante uma vez so.
static int desfazerExperimento(void) {
  int esperado = 1;
  // Estado 2 pertence ao desenho ate gravar ou restaurar. Um timeout do
  // worker nao pode apagar esse estado nem restaurar durante a gravacao.
  if (!atomic_compare_exchange_strong(&d.experimento, &esperado, 0)) return 0;
  restaurarAntes();
  dados_apagar("diagnostico-otimizacao.checkpoint");
  return 1;
}

// O timeout precisa disputar a MESMA reserva que o desenho. Marcar cancelado
// antes de perder para estado 2 esconderia o resultado de um commit valido e
// diria "nada mudou" apesar do novo perfil aprovado no disco.
static int cancelarPorPrazo(void) {
  int estado = atomic_load(&d.experimento);
  if (atomic_load(&d.passesProntos) || (estado != 0 && estado != 1)) return 0;
  if (!atomic_compare_exchange_strong(&d.experimento, &estado, -1)) return 0;
  // Um veredito concluido publica passesProntos ANTES de liberar estado 2.
  // Portanto, se o CAS viu 0 depois dessa liberacao, nao cancela o resultado.
  if (atomic_load(&d.passesProntos)) {
    atomic_store(&d.experimento, 0);
    return 0;
  }
  atomic_store(&d.cancelado, 1);
  if (estado == 1) {
    restaurarAntes();
    dados_apagar("diagnostico-otimizacao.checkpoint");
    d.aplicacao = DA_CANCELADO;
  }
  atomic_store(&d.experimento, 0);
  return 1;
}

static void finalizarVeredito(void) {
  atomic_store(&d.passesProntos, 1);
  atomic_store(&d.experimento, 0);
}

// Candidato no ar. 0 = nada aplicado (d.aplicacao diz por que).
static int aplicarCandidato(void) {
  long mem = 0;
  char ck[256];
  int ok, esperado = 0;
  // Preparar o candidato tambem e uma transacao do desenho: um timeout no
  // passe ANTES nao pode restaurar e depois deixar aparecer um candidato.
  if (!atomic_compare_exchange_strong(&d.experimento, &esperado, 2)) return 0;
  if (atomic_load(&d.cancelado)) {
    d.aplicacao = DA_CANCELADO;
    finalizarVeredito();
    return 0;
  }
  perfilAtual(&d.perfAntes, &d.travadoMb, &mem);
  d.autoAntes = tex_orcamento_auto_mb();
  ptv_candidato(ptv_plataforma(), mem,
                d.modo == DIAG_DESEMPENHO ? PTV_DESEMPENHO : PTV_QUALIDADE,
                d.travadoMb, &d.perfCand);
#if !NV_DIAG_AUTO_OPT
  d.aplicacao = DA_DESLIGADO;
  finalizarVeredito();
  return 0;
#endif
  if (perfilIgual(&d.perfCand, &d.perfAntes)) {
    d.aplicacao = DA_IGUAL;
    finalizarVeredito();
    return 0;
  }
  // CHECKPOINT ANTES DE MEXER: o candidato vive so em memoria ate o veredito,
  // entao um desligamento no meio nao o deixa gravado. O arquivo existe para o
  // arranque seguinte saber que o experimento foi interrompido e apagar o
  // rastro, e para o relatorio contar isso. Sem conseguir grava-lo, nada muda.
  snprintf(ck, sizeof ck,
           "versao=2\nestado=experiment_pending\ntex_mb=%d\nfios_rede=%d\nheroi=%d\ntravado=%d\n",
           d.perfAntes.texMb, d.perfAntes.fiosRede, d.perfAntes.heroiLarg, d.travadoMb);
  ok = dados_gravar("diagnostico-otimizacao.checkpoint", ck);
  free(d.cfgAntes);
  d.cfgAntes = dados_ler("diagnostico-otimizacao.cfg");
  if (!ok) {
    snprintf(d.erro, sizeof d.erro, "%s", "Não foi possível salvar o checkpoint");
    d.aplicacao = DA_SEM_CHECKPOINT;
    finalizarVeredito();
    return 0;
  }
  aplicarPerfilTex(&d.perfCand, d.travadoMb);
  d.autoTeste = tex_orcamento_auto_mb();
  // A API do cache pode limitar ou recusar um pedido. O reteste comprova o
  // perfil REAL desta rodada, nunca o numero pedido pelo candidato.
  perfilAtual(&d.perfTeste, &d.travadoTeste, NULL);
  if (perfilIgual(&d.perfTeste, &d.perfAntes)) {
    restaurarAutomaticoTeste();
    dados_apagar("diagnostico-otimizacao.checkpoint");
    d.aplicacao = DA_LIMITADO;
    printf("[diagnostico] image profile unchanged: requested %d/%d/%d, active %d/%d/%d\n",
           d.perfCand.texMb, d.perfCand.fiosRede, d.perfCand.heroiLarg,
           d.perfTeste.texMb, d.perfTeste.fiosRede, d.perfTeste.heroiLarg);
    finalizarVeredito();
    return 0;
  }
  atomic_store(&d.experimento, 1);
  printf("[diagnostico] testing image profile: %d MB, %d workers, hero %d px (requested %d/%d/%d; previous %d/%d/%d)\n",
         d.perfTeste.texMb, d.perfTeste.fiosRede, d.perfTeste.heroiLarg,
         d.perfCand.texMb, d.perfCand.fiosRede, d.perfCand.heroiLarg,
         d.perfAntes.texMb, d.perfAntes.fiosRede, d.perfAntes.heroiLarg);
  fflush(stdout);
  return 1;
}

// O veredito tem MARGEM (ptv_decidir): pior restaura; dentro do ruido tambem
// volta ao anterior, sem gravar nada, para a TV nao trocar de perfil a cada
// rodada; so um ganho medido (ou o heroi que Qualidade pede, ou memoria com
// arte visivel despejada) fica.
static void concluirComparacao(void) {
  const char *m = NULL;
  PtvDecisao dec;
  PtvPerfil atual;
  int travado, esperado = 1;
  if (atomic_load(&d.experimento) != 1) return;
  if (atomic_load(&d.cancelado)) {
    if (desfazerExperimento()) d.aplicacao = DA_CANCELADO;
    return;
  }
  // Claim the whole decision: rollback can win before this CAS, never while
  // the main-thread owner persists its verdict or restores a failed write.
  if (!atomic_compare_exchange_strong(&d.experimento, &esperado, 2)) return;
  perfilAtual(&atual, &travado, NULL);
  if (!perfilIgual(&atual, &d.perfTeste) || travado != d.travadoTeste) {
    // Nao atribuir a amostra antiga a uma nova escolha do usuario, nem
    // desfazer essa escolha para restaurar o perfil do inicio da rodada.
    restaurarAutomaticoTeste();
    dados_apagar("diagnostico-otimizacao.checkpoint");
    d.aplicacao = DA_ALTERADO;
    printf("[diagnostico] image profile changed during retest: active %d/%d/%d, tested %d/%d/%d; profile not saved\n",
           atual.texMb, atual.fiosRede, atual.heroiLarg,
           d.perfTeste.texMb, d.perfTeste.fiosRede, d.perfTeste.heroiLarg);
    finalizarVeredito();
    return;
  }
  dec = ptv_decidir(&d.perfAntes, &d.perfTeste, &d.medAntes, &d.medDepois, d.despSessao, &m);
  if (dec != PTV_DEC_APLICAR) {
    restaurarAntes();
    dados_apagar("diagnostico-otimizacao.checkpoint");
    d.aplicacao = dec == PTV_DEC_RESTAURAR ? DA_RESTAURADO_AUTO : DA_RUIDO;
    d.motivo = m;
  } else {
    char cfg[256];
    PtvPerfil persistida = d.perfTeste;
    // O teste nao alterou memoria travada. Aprovar fios/heroi nao transforma
    // o valor manual ativo no automatico; este continua sendo o anterior.
    if (d.travadoMb) persistida.texMb = d.autoAntes;
    if (!ptv_serializar(&persistida, modoNome(), cfg, sizeof cfg) ||
        !dados_gravar("diagnostico-otimizacao.cfg", cfg)) {
      // A gravacao atomica falhada conserva o .cfg anterior. Sem confirmar
      // persistencia, a TV nao deve anunciar um perfil aprovado que sumira
      // no proximo arranque.
      restaurarAntes();
      dados_apagar("diagnostico-otimizacao.checkpoint");
      d.aplicacao = DA_SEM_PERFIL;
      printf("[diagnostico] image profile save failed: previous profile restored\n");
    } else {
      dados_apagar("diagnostico-otimizacao.checkpoint");
      d.aplicacao = DA_MANTIDO;
    }
  }
  printf("[diagnostico] retest: before %d ms/%d failures/worst %d ms, after %d ms/%d failures/worst %d ms -> %s%s%s\n",
         d.medAntes.artesMs, d.medAntes.falhas, d.medAntes.piorQuadroMs,
         d.medDepois.artesMs, d.medDepois.falhas, d.medDepois.piorQuadroMs,
         aplicacaoNome(d.aplicacao), m ? ": " : "", m ? m : "");
  { PtvPerfil ativo;
    perfilAtual(&ativo, NULL, NULL);
    printf("[diagnostico] active image profile: %d MB, %d workers, hero %d px\n",
           ativo.texMb, ativo.fiosRede, ativo.heroiLarg); }
  fflush(stdout);
  finalizarVeredito();
}

// "Restaurar anterior", depois de um perfil mantido.
static void restaurarManual(void) {
  int ok;
  if (d.aplicacao != DA_MANTIDO && d.aplicacao != DA_RESTAURADO_SESSAO) return;
  // O botao e uma nova ordem explicita: restaura o automatico anterior
  // mesmo se outro perfil automatico mudou depois de concluir a rodada.
  tex_definir_orcamento_auto_mb(d.autoAntes);
  restaurarAntes();
  if (d.cfgAntes) ok = dados_gravar("diagnostico-otimizacao.cfg", d.cfgAntes);
  else ok = dados_apagar("diagnostico-otimizacao.cfg");
  d.aplicacao = ok ? DA_RESTAURADO_MANUAL : DA_RESTAURADO_SESSAO;
  if (!ok) printf("[diagnostico] previous image profile restored for this session only: persistence failed\n");
}

// ---------------------------------------------------------------------------
// PASSES PELO CACHE DE TEXTURAS (fio de desenho).

static void montarAmostraArtes(void) {
  int i, t, fonte = ajustes_hero_fonte(), dif = ajustes_hero_arte_diferente();
  d.nArte = 0;
  // O FUNDO DO DESTAQUE com os ajustes em vigor: e a arte mais cara que o app
  // pede (1920 na LG) e a que depende do teto do heroi.
  for (t = 0; t < d.nTitulo && d.nArte < DIAG_MAX_ARTES; t++) {
    const char *u = artehero_url_destaque(&d.titulo[t], fonte, dif);
    if (!u || !*u) continue;
    snprintf(d.arte[d.nArte].url, sizeof d.arte[d.nArte].url, "%s", u);
    d.arte[d.nArte++].heroi = 1;
  }
  for (i = 0; i < cat_n() && d.nArte < DIAG_MAX_ARTES; i++) {
    const CatItem *c = cat_item(i);
    int j, repetido = 0;
    if (!c || !c->poster[0]) continue;
    for (j = 0; j < d.nArte; j++) if (!strcmp(d.arte[j].url, c->poster)) repetido = 1;
    if (repetido) continue;
    snprintf(d.arte[d.nArte].url, sizeof d.arte[d.nArte].url, "%s", c->poster);
    d.arte[d.nArte++].heroi = 0;
  }
  // Sem catalogo (primeira abertura, conta vazia): os assets dos manifestos.
  for (i = 0; i < d.nAssets && d.nArte < DIAG_MAX_ARTES; i++) {
    if (!d.assetUrl[i][0]) continue;
    snprintf(d.arte[d.nArte].url, sizeof d.arte[d.nArte].url, "%s", d.assetUrl[i]);
    d.arte[d.nArte++].heroi = 0;
  }
}

static void esquecerAmostra(void) {
  int i;
  for (i = 0; i < d.nArte; i++) tex_esquecer(d.arte[i].url);
}

static void passeIniciar(int qual) {
  int i;
  d.passe = qual;
  d.passeIni = SDL_GetTicks();
  d.passePior = 0;
  d.passeDesp0 = tex_despejos_quentes_total;
  for (i = 0; i < d.nArte; i++) { d.arte[i].feito = 0; d.arte[i].ok = 0; d.arte[i].ms = 0; }
  atomic_store(&d.fase, 2 + qual);
}

// 1 quando o passe terminou, com `m` preenchida.
static int passePasso(PtvMedida *m) {
  Uint32 agora = SDL_GetTicks(), dt = agora - d.passeIni;
  int i, pend = 0, maior = 0;
  for (i = 0; i < d.nArte; i++) {
    DiagArte *a = &d.arte[i];
    GLuint t;
    if (a->feito) continue;
    t = a->heroi ? tex_obter_hero(a->url) : tex_obter_larg(a->url, DIAG_LARG_CARTAZ);
    if (t) { a->feito = 1; a->ok = 1; a->ms = (int)dt; }
    else if (tex_falhou(a->url)) { a->feito = 1; a->ok = 0; }
    else pend++;
  }
  if (pend && dt < DIAG_PASSE_PRAZO_MS) return 0;
  memset(m, 0, sizeof *m);
  for (i = 0; i < d.nArte; i++) {
    if (d.arte[i].ok) { m->prontas++; if (d.arte[i].ms > maior) maior = d.arte[i].ms; }
    else m->falhas++;
  }
  m->artesMs = pend ? (int)dt : maior;
  m->piorQuadroMs = d.passePior;
  m->despejosQuentes = (int)(tex_despejos_quentes_total - d.passeDesp0);
  return 1;
}

static void passesAvancar(void) {
  PtvMedida m;
  if (!d.passe) {
    montarAmostraArtes();
    if (!d.nArte) {
      d.aplicacao = DA_SEM_AMOSTRA;
      atomic_store(&d.passesProntos, 1);
      return;
    }
    d.despSessao = tex_despejos_quentes_total;
    passeIniciar(1);
    return;
  }
  if (!passePasso(&m)) return;
  if (d.passe == 1) {
    d.medFrio = m;
    esquecerAmostra();
    passeIniciar(2);
  } else if (d.passe == 2) {
    d.medAntes = m;
    if (!aplicarCandidato()) { d.passe = 0; atomic_store(&d.passesProntos, 1); return; }
    esquecerAmostra();
    passeIniciar(3);
  } else {
    d.medDepois = m;
    concluirComparacao();
    d.passe = 0;
    atomic_store(&d.passesProntos, 1);
  }
}

// ---------------------------------------------------------------------------
// SUGESTAO PARA A ARTE DO DESTAQUE.

// Qual das fontes medidas e esta url, para o titulo `t`. Casa pela url exata
// que foi medida; sem casamento, pelo host.
static int fonteDaUrl(int t, const char *u) {
  int f;
  if (!u) return 0;
  for (f = 1; f <= PTV_FONTE_FUNDO_MAX; f++)
    if (d.fonteUrl[t][f][0] && !strcmp(d.fonteUrl[t][f], u)) return f;
  return ptv_fonte_da_url(u);
}

static void calcularSugestao(void) {
  int fonte = ajustes_hero_fonte(), dif = ajustes_hero_arte_diferente();
  int hero, card, t;
  d.sugEstado = DS_NENHUMA;
  if (!d.nTitulo) return;
  hero = fonteDaUrl(0, artehero_url_destaque(&d.titulo[0], fonte, dif));
  card = dif ? PTV_FONTE_CATALOGO
             : fonteDaUrl(0, artehero_url_card_fonte(&d.titulo[0], fonte, dif));
  // Com outra arte, o card e o catalogo; o que conta como "igual" ja foi
  // medido por titulo (PtvFonte.iguais), e a fonte do card o e por definicao.
  if (!ptv_sugerir_destaque(d.fonte, hero, card, fonte, dif, &d.sug)) return;
  // A MESMA FOTO DO CARD NAO CONTA COMO OUTRA ARTE (artehero_url_destaque): a
  // fonte proposta pode cair de volta na lenta para algum titulo. Confere na
  // amostra inteira; se cair, a proposta vira desligar a outra arte.
  if (d.sug.diferente)
    for (t = 0; t < d.nTitulo; t++)
      if (fonteDaUrl(t, artehero_url_destaque(&d.titulo[t], d.sug.fonte, 1)) == d.sug.lenta) {
        d.sug.diferente = 0;
        d.sug.fonte = fonte;
        break;
      }
  d.sugEstado = DS_PROPOSTA;
}

static int sugestaoWorker(void *arg) {
  int rep, t;
  (void)arg;
  memset(&d.sugA, 0, sizeof d.sugA);
  memset(&d.sugB, 0, sizeof d.sugB);
  // A e B INTERCALADOS, duas voltas: a rede da TV oscila no tempo, e medir
  // todos os A e depois todos os B atribuiria a oscilacao a fonte.
  for (rep = 0; rep < 2; rep++)
    for (t = 0; t < d.nTitulo; t++) {
      int k;
      for (k = 0; k < 2; k++) {
        const char *u = k ? d.sugUrlB[t] : d.sugUrlA[t];
        PtvMedida *m = k ? &d.sugB : &d.sugA;
        int rMs, dMs, w, h;
        long b;
        if (!u[0] || atomic_load(&d.cancelado)) continue;
        if (medirUrlArte(u, &rMs, &dMs, &b, &w, &h, NULL, 0, NULL)) m->prontas++;
        else m->falhas++;
        m->artesMs += rMs + dMs;
      }
    }
  atomic_store(&d.sugPronta, 1);
  return 0;
}

static void aplicarSugestao(void) {
  int t;
  if (d.sugEstado != DS_PROPOSTA || d.fioSug) return;
  d.sugFonteAntes = ajustes_hero_fonte();
  d.sugDifAntes = ajustes_hero_arte_diferente();
  for (t = 0; t < d.nTitulo; t++) {
    const char *a = artehero_url_destaque(&d.titulo[t], d.sugFonteAntes, d.sugDifAntes);
    snprintf(d.sugUrlA[t], sizeof d.sugUrlA[t], "%s", a ? a : "");
  }
  for (t = 0; t < d.nTitulo; t++) {
    const char *b = artehero_url_destaque(&d.titulo[t], d.sug.fonte, d.sug.diferente);
    snprintf(d.sugUrlB[t], sizeof d.sugUrlB[t], "%s", b ? b : "");
  }
  ajustes_definir_destaque(d.sug.fonte, d.sug.diferente);
  atomic_store(&d.cancelado, 0);
  atomic_store(&d.sugPronta, 0);
  d.sugEstado = DS_TESTANDO;
  d.fioSug = SDL_CreateThread(sugestaoWorker, "nuvio-diag-arte", NULL);
  if (!d.fioSug) {
    ajustes_definir_destaque(d.sugFonteAntes, d.sugDifAntes);
    d.sugEstado = DS_DESFEITA;
    d.sugMotivo = "Não foi possível iniciar o teste";
  }
}

static void concluirSugestao(void) {
  const char *m = NULL;
  if (d.fioSug) { SDL_WaitThread(d.fioSug, NULL); d.fioSug = NULL; }
  if (ptv_depois_pior(&d.sugA, &d.sugB, &m) || atomic_load(&d.cancelado)) {
    ajustes_definir_destaque(d.sugFonteAntes, d.sugDifAntes);
    d.sugEstado = DS_DESFEITA;
    d.sugMotivo = m ? m : "O teste foi cancelado.";
  } else d.sugEstado = DS_MANTIDA;
  printf("[diagnostico] sugestao de destaque: antes %d ms/%d falhas, depois %d ms/%d falhas -> %s\n",
         d.sugA.artesMs, d.sugA.falhas, d.sugB.artesMs, d.sugB.falhas,
         d.sugEstado == DS_MANTIDA ? "mantida" : "desfeita");
  fflush(stdout);
}

// ---------------------------------------------------------------------------
// RELATORIO E FIO DO DIAGNOSTICO.

static void montarRelatorio(void) {
  int texItens = 0, texPend = 0, texQuentes = 0, texSlots = 0;
  int texMb = 0, texFixo = 0, fios = 0, fiosMax = 0, i;
  long texBytes = 0, texLimite = 0, memTotal = 0;
  char *p = d.relatorio;
  size_t left = sizeof d.relatorio;
  int wrote;
  PtvPerfil ativo;
  tex_estatisticas(&texItens, &texPend, &texBytes, &texQuentes, NULL);
  tex_orcamento_info(&texMb, &memTotal, &texFixo, &texSlots);
  texLimite = tex_orcamento_bytes();
  tex_threads_info(&fios, &fiosMax);
  perfilAtual(&ativo, NULL, NULL);
  d.relatorio[0] = 0;
#define ACRESCENTA(...) do { wrote = snprintf(p, left, __VA_ARGS__); \
    if (wrote > 0 && (size_t)wrote < left) { p += wrote; left -= (size_t)wrote; } } while (0)
  ACRESCENTA("diagnostico=v2\nid=%s\nversao=%s\nmodo=%s\naddons=%d\nmanifest_ok=%d\nmanifest_falhas=%d\nmanifest_ms=%d\ncatalog_ok=%d\ncatalog_falhas=%d\ncatalog_ms=%d\nassets=%d\nassets_ok=%d\nassets_falhas=%d\nassets_ms=%d\nassets_bytes=%d\nstreams_ok=%d\nstreams_falhas=%d\nstreams_ms=%d\ntex_itens=%d\ntex_pendentes=%d\ntex_quentes=%d\ntex_bytes=%ld\ntex_limite=%ld\ntex_orcamento_mb=%d\nmem_total_mb=%ld\nthreads_usadas=%d\nthreads_disponiveis=%d\ngargalo=%s\naplicacao=%s\ncobertura=%s\n",
    d.id, NV_VERSAO, modoNome(), d.nAddon, d.manifestOk, d.manifestFalhas, d.manifestMs,
    d.catalogOk, d.catalogFalhas, d.catalogMs, d.nAssets, d.imagensOk,
    d.imagensFalhas, d.assetsMs, d.assetsBytes, d.streamOk, d.streamFalhas,
    d.streamMs, texItens, texPend, texQuentes, texBytes, texLimite, texMb,
    memTotal, fios, fiosMax, gargaloPrincipal(), aplicacaoNome(d.aplicacao),
    d.coberturaParcial ? "parcial" : "completa");
  ACRESCENTA("platform=%s\n", ptv_plataforma_nome(ptv_plataforma()));
  ACRESCENTA("perfil_antes=%d|%d|%d\nperfil_candidato=%d|%d|%d\ntravado_mb=%d\n",
             d.perfAntes.texMb, d.perfAntes.fiosRede, d.perfAntes.heroiLarg,
             d.perfCand.texMb, d.perfCand.fiosRede, d.perfCand.heroiLarg, d.travadoMb);
  ACRESCENTA("perfil_ativo=%d|%d|%d\n", ativo.texMb, ativo.fiosRede, ativo.heroiLarg);
  ACRESCENTA("perfil_testado=%d|%d|%d\ntex_orcamento_origem=%s\ntex_orcamento_auto_mb=%d\ntex_teto_aparelho_mb=%d\n",
             d.perfTeste.texMb, d.perfTeste.fiosRede, d.perfTeste.heroiLarg,
             texFixo == 1 ? "build" : texFixo == 2 ? "environment" : texFixo == 3 ? "manual" : "automatic",
             tex_orcamento_auto_mb(),
             ptv_tex_teto_mb(ptv_plataforma(), memTotal));
  { char *cfg = dados_ler("diagnostico-otimizacao.cfg");
    PtvPerfil aprovado;
    if (cfg && ptv_ler(cfg, &aprovado))
      ACRESCENTA("perfil_aprovado=%d|%d|%d\n", aprovado.texMb, aprovado.fiosRede, aprovado.heroiLarg);
    else ACRESCENTA("perfil_aprovado=none\n");
    free(cfg); }
  ACRESCENTA("amostra_artes=%d\nartes_frio_ms=%d\nartes_antes_ms=%d\nartes_depois_ms=%d\nartes_falhas_antes=%d\nartes_falhas_depois=%d\npior_quadro_antes_ms=%d\npior_quadro_depois_ms=%d\ndespejos_quentes_depois=%d\nmotivo=%s\n",
             d.nArte, d.medFrio.artesMs, d.medAntes.artesMs, d.medDepois.artesMs,
             d.medAntes.falhas, d.medDepois.falhas, d.medAntes.piorQuadroMs,
             d.medDepois.piorQuadroMs, d.medDepois.despejosQuentes, d.motivo ? d.motivo : "");
  // Chaves novas (23/09): o que ptv_decidir usou alem das de cima. Relatorio
  // antigo nao as tem; o agregador le as duas formas.
  ACRESCENTA("despejos_quentes_antes=%d\ndespejos_quentes_sessao=%ld\nmargem_ganho=%d%%|%dms\n",
             d.medAntes.despejosQuentes, d.despSessao, PTV_GANHO_PCT, PTV_GANHO_MIN_MS);
  ACRESCENTA("destaque_fonte=%d\ndestaque_diferente=%d\n", ajustes_hero_fonte(),
             ajustes_hero_arte_diferente());
  for (i = 1; i < PTV_N_FONTES; i++) {
    const PtvFonte *f = &d.fonte[i];
    // `iguais` = em quantos titulos a arte foi a mesma do card; o logo nao e
    // fundo e fica sempre 0. Fonte nao medida (sem chave, nao e anime, sem
    // ano para a Apple) sai com ok=0 e falhas=0.
    // download_ms continua sendo a SOMA (o agregador e os relatorios antigos
    // leem assim); download_medio_ms (so os que deram certo) e
    // download_pior_ms (um pedido) vao no fim, para um prazo estourado nao se
    // esconder na soma. -1 = nenhum download deu certo.
    ACRESCENTA("arte_fonte=%s|ok=%d|falhas=%d|resolve_ms=%d|download_ms=%d|bytes=%ld|largura=%d|altura=%d|iguais=%d|igual_ao_card=%d|download_medio_ms=%d|download_pior_ms=%d\n",
               ptv_fonte_nome(i), f->ok, f->falhas, f->resolveMs, f->downloadMs,
               f->bytes, f->largura, f->altura, f->iguais, f->iguais > 0,
               f->ok > 0 ? f->downloadOkMs / f->ok : -1, f->downloadPiorMs);
  }
  if (d.sugEstado == DS_PROPOSTA)
    ACRESCENTA("sugestao_destaque=alvo:%s|diferente:%d|lenta:%s|ms_lenta=%d|base:%s|ms_base=%d|motivo:%s\n",
               ptv_fonte_nome(d.sug.alvo > 0 ? d.sug.alvo : d.sug.fonte), d.sug.diferente,
               ptv_fonte_nome(d.sug.lenta), d.sug.msLenta, ptv_fonte_nome(d.sug.base), d.sug.msBase,
               d.sug.motivo == PTV_MOTIVO_IGUAL ? "igual_ao_card" : "lenta");
  else ACRESCENTA("sugestao_destaque=-\n");
  for (i = 0; i < d.nAddon && left > 40; i++) {
    DiagAddon *a = &d.addon[i];
    ACRESCENTA("addon=%s|host=%s|active=%d|result=%s|http=%d|bytes=%d|manifest_ms=%d|catalog_http=%d|catalog_ms=%d|catalog_ok=%d|stream_ms=%d|asset_ms=%d|catalog=%d|stream=%d|subtitle=%d\n",
               a->nome, a->host, a->ativo, a->resultado, a->http,
               a->bytes, a->manifest_ms, a->catalog_http, a->catalog_ms,
               a->catalog_ok, a->stream_ms, a->asset_ms,
               a->catalogo, a->stream, a->legenda);
  }
#undef ACRESCENTA
}

static int diagnosticoWorker(void *arg) {
  int i;
  int catalogTestados = 0, streamTestados = 0;
  RedeControle controle;
  (void)arg;
  d.nAddon = addons_n();
  if (d.nAddon > DIAG_MAX_ADDONS) d.nAddon = DIAG_MAX_ADDONS;
  { int urls = 0, t, f;
    for (t = 0; t < d.nTitulo; t++)
      for (f = 1; f < PTV_N_FONTES; f++) if (d.fonteUrl[t][f][0]) urls++;
    atomic_store(&d.total, d.nAddon + urls); }
  atomic_store(&d.fase, 1);
  controle = controleDiagnostico(DIAG_MANIFEST_MAX);
  for (i = 0; i < d.nAddon; i++) {
    DiagAddon *a = &d.addon[i];
    const char *base = addons_base(i);
    char url[NV_ADDON_PEDIDO_MAX], safe[200], *corpo;
    int status = 0;
    RedeMedida medida;
    memset(a, 0, sizeof *a);
    campoSeguro(a->nome, sizeof a->nome, addons_nome(i));
    rede_url_publica(base, safe, sizeof safe);
    campoSeguro(a->host, sizeof a->host, safe);
    a->ativo = addons_ativo(i);
    if (sessaoExpirada()) { d.coberturaParcial = 1; break; }
    if (!a->ativo) {
      snprintf(a->resultado, sizeof a->resultado, "%s", resultadoNome(DR_DESATIVADO));
      atomic_fetch_add(&d.feitos, 1);
      continue;
    }
    nv_addon_url(url, sizeof url, base, "/manifest.json");
    corpo = rede_baixar_medido_controle(url, DIAG_TIMEOUT_S, NULL, &controle, &medida);
    a->manifest_ms = (int)medida.ms;
    d.manifestMs += a->manifest_ms;
    a->http = medida.status;
    status = medida.status;
    if (corpo) a->bytes = (int)medida.bytes;
    { DiagResultado r = classificar(status, corpo);
      if (r == DR_OK) d.manifestOk++;
      else if (r != DR_DESATIVADO) d.manifestFalhas++;
      snprintf(a->resultado, sizeof a->resultado, "%s", resultadoNome(r));
      if (corpo && jsonValido(corpo) && corpo[0] == '{') {
        addons_manifesto_lido(i, corpo);
        a->catalogo = addons_fornece(i, ADD_CATALOGO);
        a->stream = addons_fornece(i, ADD_STREAM);
        a->legenda = addons_fornece(i, ADD_LEGENDA);
        if (r == DR_OK && !a->catalogo && !a->stream && !a->legenda)
          snprintf(a->resultado, sizeof a->resultado, "%s", resultadoNome(DR_INCOMPATIVEL));
      }
    }
    if (medida.cancelado) {
      atomic_store(&d.cancelado, 1);
      free(corpo);
      break;
    }
    if (corpo && jsonValido(corpo) && corpo[0] == '{') {
      if (a->catalogo && catalogTestados < 6 && !sessaoExpirada()) {
        char catalogUrl[NV_ADDON_PEDIDO_MAX];
        char *catalogo;
        int coube = nv_addon_pedido_coube(addons_nome(i),
                      nv_addon_url(catalogUrl, sizeof catalogUrl, base, "/catalog/movie/%s.json",
                                   amostraTitulo(catalogTestados)), sizeof catalogUrl);
        controle = controleDiagnostico(2L * 1024L * 1024L);
        if (!coube) memset(&medida, 0, sizeof medida);
        catalogo = coube ? rede_baixar_medido_controle(catalogUrl, DIAG_TIMEOUT_S, NULL, &controle, &medida)
                         : NULL;
        a->catalog_http = medida.status;
        a->catalog_ms = (int)medida.ms;
        a->catalog_ok = catalogo && !medida.limitado && jsonValido(catalogo);
        d.catalogMs += a->catalog_ms;
        if (a->catalog_ok) d.catalogOk++; else d.catalogFalhas++;
        catalogTestados++;
        if (medida.cancelado) atomic_store(&d.cancelado, 1);
        free(catalogo);
      }
      if (a->stream && streamTestados < 6 && !sessaoExpirada()) {
        char *streams;
        controle = controleDiagnostico(DIAG_STREAM_MAX);
        streams = baixarFontesAddon(i, amostraTitulo(streamTestados), &controle, &medida);
        a->stream_ms = (int)medida.ms;
        d.streamMs += a->stream_ms;
        if (fontesRespondeu(streams, &medida)) d.streamOk++;
        else d.streamFalhas++;
        streamTestados++;
        if (medida.cancelado) atomic_store(&d.cancelado, 1);
        free(streams);
      }
      if (d.nAssets < DIAG_MAX_ASSETS) {
        char asset[800];
        if (extrairUrl(corpo, "logo", asset, sizeof asset)) medirAsset(asset);
        if (extrairUrl(corpo, "poster", asset, sizeof asset)) medirAsset(asset);
        if (extrairUrl(corpo, "background", asset, sizeof asset)) medirAsset(asset);
      }
    }
    free(corpo);
    atomic_fetch_add(&d.feitos, 1);
    if (atomic_load(&d.cancelado)) break;
    if (sessaoExpirada()) { d.coberturaParcial = 1; break; }
  }
  if (!atomic_load(&d.cancelado)) {
    atomic_store(&d.fase, 2);
    medirFontesDeArte();
  }
  // Passa a vez ao fio de desenho (passes pelo cache e comparacao) e espera.
  atomic_store(&d.sondasProntas, 1);
  { Uint32 ini = SDL_GetTicks();
    while (!atomic_load(&d.passesProntos) && !atomic_load(&d.cancelado)) {
      if (SDL_GetTicks() - ini > DIAG_PASSES_MAX_MS) {
        // A tela saiu de cena no meio: sem veredito, o candidato nao fica.
        // Se o desenho ja prepara ou confirma o perfil, espera seu veredito
        // em vez de anunciar cancelamento sobre um commit aprovado.
        if (cancelarPorPrazo()) break;
      }
      SDL_Delay(30);
    } }
  if (!atomic_load(&d.cancelado)) {
    atomic_store(&d.fase, 6);
    montarRelatorio();
    dados_gravar("diagnostico-otimizacao.txt", d.relatorio);
    printf("[diagnostico] relatorio inicio id=%s addons=%d assets=%d streams_ok=%d streams_falhas=%d aplicacao=%s\n",
           d.id, d.nAddon, d.nAssets, d.streamOk, d.streamFalhas, aplicacaoNome(d.aplicacao));
    printf("[diagnostico] relatorio fim\n");
    fflush(stdout);
  }
  if (atomic_load(&d.cancelado)) atomic_store(&d.estado, 3);
  else atomic_store(&d.estado, 2);
  return 0;
}

static void juntarFios(int esperarTodos) {
  if (d.fio && (esperarTodos || atomic_load(&d.estado) != 1)) {
    SDL_WaitThread(d.fio, NULL); d.fio = NULL;
  }
}

void diagnostico_iniciar(void) {
  // VOLTAR A TELA NO MEIO DE UM TESTE nao pode zerar o estado: o fio ainda
  // escreve em `d`. A barra lateral deixa sair durante o teste.
  if (atomic_load(&d.estado) == 1 || atomic_load(&d.experimento) != 0 || d.fioSug) {
    sairTela = 0;
    return;
  }
  juntarFios(1);
  free(d.cfgAntes);
  memset(&d, 0, sizeof d);
  focoModo = 0;
  sairTela = 0;
  d.intro = !apresentacaoVista();
  dados_uuid(d.id, sizeof d.id);
}

// ARRANQUE: o perfil aprovado volta a valer, e um experimento interrompido
// (checkpoint pendente) so e apagado — o candidato nunca foi gravado como
// aprovado, entao o que vale e o .cfg de antes dele.
void diagnostico_recuperar_checkpoint(void) {
  char *ck = dados_ler("diagnostico-otimizacao.checkpoint");
  char *cfg;
  if (ck) {
    printf("[diagnostico] previous image profile test interrupted: candidate discarded\n");
    dados_apagar("diagnostico-otimizacao.checkpoint");
    free(ck);
  }
  cfg = dados_ler("diagnostico-otimizacao.cfg");
  if (cfg) {
    PtvPerfil pf;
    long mem = 0;
    int fixo = 0;
    tex_orcamento_info(NULL, &mem, &fixo, NULL);
    if (ptv_ler(cfg, &pf)) {
      ptv_limitar(ptv_plataforma(), mem, &pf);
      // Manual conserva seu valor ativo, mas Automatico deve continuar
      // significando o perfil aprovado quando a pessoa voltar a ele.
      if (fixo == 3) tex_definir_orcamento_auto_mb(pf.texMb);
      aplicarPerfilTex(&pf, fixo);
      { PtvPerfil atual;
        perfilAtual(&atual, NULL, NULL);
        printf("[diagnostico] approved image profile loaded: requested %d/%d/%d, active %d/%d/%d, budget lock %d\n",
               pf.texMb, pf.fiosRede, pf.heroiLarg,
               atual.texMb, atual.fiosRede, atual.heroiLarg, fixo); }
    }
    free(cfg);
  }
}

static void iniciarTeste(void) {
  int intro = d.intro, i, t, f;
  if (atomic_load(&d.estado) == 1 || atomic_load(&d.experimento) != 0 || d.fioSug) return;
  juntarFios(1);
  free(d.cfgAntes);
  memset(&d, 0, sizeof d);
  d.intro = intro;
  d.inicioMs = SDL_GetTicks();
  dados_uuid(d.id, sizeof d.id);
  d.modo = focoModo ? DIAG_DESEMPENHO : DIAG_QUALIDADE;
  // AMOSTRA COPIADA AQUI, no fio de desenho: os tres primeiros titulos com id
  // do IMDb, e para cada um a url de cada fonte de arte (artehero devolve
  // buffer estatico, e o desenho da home o reutiliza a cada quadro).
  for (i = 0; i < cat_n() && d.nTitulo < DIAG_MAX_TITULOS; i++) {
    const CatItem *c = cat_item(i);
    if (!c || strncmp(c->imdb, "tt", 2)) continue;
    d.titulo[d.nTitulo++] = *c;
  }
  for (t = 0; t < d.nTitulo; t++) {
    const char *c = artehero_url_card_fonte(&d.titulo[t], ajustes_hero_fonte(),
                                            ajustes_hero_arte_diferente());
    snprintf(d.cardUrl[t], sizeof d.cardUrl[t], "%s", c ? c : "");
    for (f = 1; f <= PTV_FONTE_FUNDO_MAX; f++) {
      const char *u = artehero_url_fonte(&d.titulo[t], f);
      snprintf(d.fonteUrl[t][f], sizeof d.fonteUrl[t][f], "%s", u ? u : "");
    }
    if (d.titulo[t].logo[0]) {
      const char *u = artehero_url_logo(d.titulo[t].logo);
      snprintf(d.fonteUrl[t][PTV_FONTE_LOGO], sizeof d.fonteUrl[t][PTV_FONTE_LOGO], "%s", u ? u : "");
    }
  }
  atomic_store(&d.estado, 1);
  d.fio = SDL_CreateThread(diagnosticoWorker, "nuvio-diagnostico", NULL);
  if (!d.fio) {
    snprintf(d.erro, sizeof d.erro, "%s", "Não foi possível iniciar o teste");
    atomic_store(&d.estado, 4);
  }
}

// ---------------------------------------------------------------------------
// BOTOES DA TELA DE RESULTADO. O controle da TV nao tem letra nenhuma, e as
// coloridas ja tem dono (vermelha = painel de registro, verde = painel DOM no
// Tizen, azul = Salvos): a acao vira botao navegavel por esquerda/direita.

enum { B_RETESTAR, B_RESTAURAR, B_SUGESTAO, B_OBJETIVO, B_N };
static const char *const BOTAO_ROTULO[B_N] = {
  "Testar de novo", "Restaurar anterior", "Aplicar sugestão", "Trocar objetivo"
};

static int botaoVisivel(int b) {
  switch (b) {
    case B_RESTAURAR: return d.aplicacao == DA_MANTIDO || d.aplicacao == DA_RESTAURADO_SESSAO;
    case B_SUGESTAO: return d.sugEstado == DS_PROPOSTA;
    default: return 1;
  }
}

static int botoesVisiveis(int *lista) {
  int b, n = 0;
  for (b = 0; b < B_N; b++) if (botaoVisivel(b)) lista[n++] = b;
  return n;
}

static void acionarBotao(int b) {
  switch (b) {
    case B_RETESTAR: iniciarTeste(); break;
    case B_RESTAURAR: restaurarManual(); break;
    case B_SUGESTAO: aplicarSugestao(); break;
    case B_OBJETIVO: atomic_store(&d.estado, 0); break;
  }
  d.botao = 0;
}


void diagnostico_evento(const SDL_Event *e) {
  SDL_Keycode k;
  int estado;
  if (!e || e->type != SDL_KEYDOWN) return;
  k = e->key.keysym.sym;
  estado = atomic_load(&d.estado);
  if (d.intro) {
    if (nv_tecla_voltar(e)) {
      sairTela = 1;
    } else if (k == SDLK_RETURN || k == SDLK_KP_ENTER) {
      marcarApresentacaoVista();
      d.intro = 0;
    }
    return;
  }
  if (nv_tecla_voltar(e)) {
    if (estado == 1 || d.sugEstado == DS_TESTANDO) atomic_store(&d.cancelado, 1);
    else sairTela = 1;
    return;
  }
  if (estado == 1 || d.sugEstado == DS_TESTANDO) return;
  if (estado == 2) {
    int lista[B_N], n = botoesVisiveis(lista);
    if (d.botao >= n) d.botao = n - 1;
    if (k == SDLK_LEFT && d.botao > 0) { d.botao--; return; }
    if (k == SDLK_RIGHT && d.botao < n - 1) { d.botao++; return; }
    if ((k == SDLK_RETURN || k == SDLK_KP_ENTER) && n > 0) acionarBotao(lista[d.botao]);
    return;
  }
  if (k == SDLK_LEFT || k == SDLK_RIGHT) { focoModo = !focoModo; return; }
  if (k == SDLK_RETURN || k == SDLK_KP_ENTER) iniciarTeste();
}

void diagnostico_atualizar(float dt, Uint32 agora) {
  (void)agora;
  juntarFios(0);
  if (d.passe) {
    int ms = (int)(dt * 1000.0f + 0.5f);
    if (ms > d.passePior) d.passePior = ms;
  }
  if (atomic_load(&d.estado) == 1) {
    if (atomic_load(&d.cancelado)) {
      // Voltar no meio: o candidato sai antes de qualquer outra coisa.
      if (desfazerExperimento()) d.aplicacao = DA_CANCELADO;
      d.passe = 0;
      atomic_store(&d.passesProntos, 1);
    } else if (atomic_load(&d.sondasProntas) && !atomic_load(&d.passesProntos)) {
      if (!d.sugCalculada) { d.sugCalculada = 1; calcularSugestao(); }
      passesAvancar();
    }
  }
  if (d.sugEstado == DS_TESTANDO && atomic_load(&d.sugPronta)) concluirSugestao();
}

// ---------------------------------------------------------------------------
// DESENHO.

static void miniCartao(GfxRect r, int tipo, const char *rotulo) {
  TxtLinha t;
  gfx_cor(r, 18.0f / r.h, 0.11f, 0.12f, 0.15f, 1.0f);
  if (tipo == 0) {
    gfx_cor((GfxRect){ r.x + 18, r.y + 18, r.w * 0.34f, r.h - 36 }, 8.0f / r.h, 0.34f, 0.46f, 0.70f, 1.0f);
    gfx_cor((GfxRect){ r.x + r.w * 0.42f, r.y + 28, r.w * 0.48f, 10 }, 0.5f, 0.86f, 0.88f, 0.92f, 0.8f);
    gfx_cor((GfxRect){ r.x + r.w * 0.42f, r.y + 54, r.w * 0.34f, 8 }, 0.5f, 0.45f, 0.55f, 0.68f, 0.8f);
  } else if (tipo == 1) {
    int i;
    for (i = 0; i < 5; i++) {
      float bh = 24.0f + (float)((i * 17) % 54);
      gfx_cor((GfxRect){ r.x + 24.0f + i * 34.0f, r.y + r.h - 34.0f - bh, 20.0f, bh },
              0.25f, 0.30f + i * 0.06f, 0.68f, 0.70f + i * 0.04f, 1.0f);
    }
    gfx_cor((GfxRect){ r.x + 20, r.y + r.h - 30, r.w - 40, 2 }, 0.5f, 0.54f, 0.58f, 0.66f, 0.9f);
  } else {
    int i;
    for (i = 0; i < 7; i++)
      gfx_cor((GfxRect){ r.x + 18.0f + i * (r.w - 36.0f) / 7.0f, r.y + 28,
                         (r.w - 54.0f) / 7.0f, r.h - 56 },
              5.0f / r.h, i == 3 ? 0.75f : 0.28f, i == 3 ? 0.58f : 0.34f,
              i == 3 ? 0.38f : 0.42f, 1.0f);
  }
  t = txt_linha_corta(TXT_CAPTION, i18n(rotulo), 206, 210, 220, 255, r.w);
  txt_desenhar(t, r.x, r.y + r.h + 14.0f);
}

/* A tela usa as mesmas primitivas vetoriais do restante do app. Elas sao
 * equivalentes aos SVGs da versao web, mas nao dependem de imagem ou fonte
 * externa para aparecer no primeiro quadro da TV. */
static void painel(GfxRect r, float ar, float ag, float ab) {
  (void)ar; (void)ag; (void)ab;
  ajustes_ui_ilha(r, 32, 0);
}

static float limitePct(float n) {
  if (n < 0.0f) return 0.0f;
  if (n > 100.0f) return 100.0f;
  return n;
}

static const char *gargaloPrincipal(void) {
  int artes = d.assetsMs + d.fontesMs;
  int maior = artes;
  const char *nome = "Artes, logos e fundos";
  if (d.streamMs > maior) { maior = d.streamMs; nome = "Fontes de vídeo"; }
  if (d.catalogMs > maior) { maior = d.catalogMs; nome = "Catálogos"; }
  if (d.manifestMs > maior) { maior = d.manifestMs; nome = "Manifestos"; }
  return maior > 0 ? nome : "Sem gargalo identificado";
}

static int coberturaPercentual(void) {
  int total = atomic_load(&d.total);
  int feito = atomic_load(&d.feitos);
  if (d.coberturaParcial && total > 0) return (feito * 100) / total;
  return total > 0 ? 100 : 0;
}

// A folha centra na area A DIREITA DA RAIL quando e aberta de dentro da tela
// (a rail fixa e desenhada por cima dela, depois). A da primeira abertura vem
// de diagnostico_intro_desenhar, que cobre tudo inclusive a rail: essa centra
// na tela inteira.
static void desenharApresentacao(int primeiraAbertura) {
  GfxRect tela = { 0, 0, NV_TELA_W, NV_TELA_H };
  float rail = primeiraAbertura ? 0.0f : ajustes_rail_largura_fixa();
  GfxRect cartao = { rail + (NV_TELA_W - rail - 1620.0f) * 0.5f, 136.0f, 1620.0f, 808.0f };
  float ar, ag, ab;
  ajustes_acento(&ar, &ag, &ab);
  gfx_cor(tela, 0.0f, 0, 0, 0, 0.78f);
  gfx_vidro_ou_solido(cartao, 30.0f / cartao.h, GFX_VIDRO_DENS_MODAL, 1.0f, 0.055f, 0.058f, 0.068f, 0.98f);
  gfx_luz_canto(cartao, 30.0f / cartao.h, 160.0f, -80.0f, 620.0f, ar, ag, ab, 0.20f);
  txt_desenhar(txt_linha(TXT_TITULO2, i18n("Antes de começar"), 255, 255, 255, 255),
               cartao.x + 64.0f, cartao.y + 42.0f);
  txt_desenhar(txt_linha(TXT_BODY, i18n("O que será medido"), 178, 182, 190, 255),
               cartao.x + 64.0f, cartao.y + 124.0f);
  miniCartao((GfxRect){ cartao.x + 64.0f, cartao.y + 180.0f, 320.0f, 142.0f }, 0, "Artes, logos e fundos");
  miniCartao((GfxRect){ cartao.x + 412.0f, cartao.y + 180.0f, 320.0f, 142.0f }, 1, "Tempos, bytes e falhas");
  miniCartao((GfxRect){ cartao.x + 760.0f, cartao.y + 180.0f, 320.0f, 142.0f }, 2, "Fontes de vídeo");
  txt_bloco(TXT_BODY, i18n("O app lê manifestos e catálogos, testa artes e fontes de vídeo e compara o caminho de carregamento desta TV."),
            192, 196, 206, cartao.x + 64.0f, cartao.y + 388.0f, cartao.w - 128.0f, 34.0f, 1, 3);
  txt_bloco(TXT_BODY, i18n("Haverá testes de rede e consumo de dados."),
            214, 190, 170, cartao.x + 64.0f, cartao.y + 500.0f, cartao.w - 128.0f, 34.0f, 1, 3);
  txt_desenhar(txt_linha(TXT_CAPTION, i18n("Não altera assistidos, histórico, progresso ou scrobbling."), 164, 168, 178, 255),
               cartao.x + 64.0f, cartao.y + 650.0f);
  txt_desenhar(txt_linha(TXT_CAPTION,
                         i18n(primeiraAbertura ? "OK continua · Voltar fecha" : "OK começa · Voltar cancela"),
                         172, 176, 184, 255),
               cartao.x + 64.0f, cartao.y + cartao.h - 48.0f);
}

void diagnostico_intro_primeira_vez(void) {
  if (introDecidido) return;
  introDecidido = 1;
  introGlobal = !apresentacaoVista();
}

int diagnostico_intro_aberto(void) { return introGlobal; }

void diagnostico_intro_dispensar(int marcarVista) {
  introDecidido = 1;
  introGlobal = 0;
  if (marcarVista) marcarApresentacaoVista();
}

void diagnostico_intro_evento(const SDL_Event *e) {
  SDL_Keycode k;
  if (!introGlobal || !e || e->type != SDL_KEYDOWN) return;
  k = e->key.keysym.sym;
  if (k == SDLK_RETURN || k == SDLK_KP_ENTER || k == SDLK_SPACE) {
    marcarApresentacaoVista();
    introGlobal = 0;
  } else if (k == SDLK_ESCAPE || k == SDLK_AC_BACK || k == SDLK_BACKSPACE ||
             k == SDLK_DELETE || e->key.keysym.scancode == NV_SCANCODE_BACK) {
    introGlobal = 0;
  }
}

void diagnostico_intro_atualizar(float dt, Uint32 agora) {
  (void)dt;
  (void)agora;
}

static void dgApresentacao(int primeiraAbertura);
void diagnostico_intro_desenhar(Uint32 agora) {
  (void)agora;
  if (introGlobal) dgApresentacao(1);
}

// AREA UTIL DA TELA (26/09, "no diagnostico tem varias"). Todos os paineis
// foram medidos na tela inteira, entre as margens de 80 do tvOS; com a rail
// FIXA os 144 da esquerda sao dela, e o painel da esquerda, o titulo e os
// botoes nasciam embaixo. x0/W vem de ajustes_area_conteudo: recolhida e o
// 80..1840 de sempre, fixa e 224..1840 — e as colunas se repartem a partir de
// W em vez de numeros cravados.
static float areaX(void) { float x; ajustes_area_conteudo(NV_MARGEM_X, NV_MARGEM_X, &x, NULL); return x; }
static float areaW(void) { float w; ajustes_area_conteudo(NV_MARGEM_X, NV_MARGEM_X, NULL, &w); return w; }

static const char *textoAplicacao(int *cor) {
  *cor = 0;
  switch (d.aplicacao) {
    case DA_MANTIDO: *cor = 1; return "Perfil aplicado: o reteste não piorou";
    case DA_RESTAURADO_AUTO: *cor = 2; return "Restaurado sozinho: o reteste piorou";
    case DA_IGUAL: *cor = 1; return "Esta TV já está no perfil escolhido";
    case DA_SEM_AMOSTRA: *cor = 2; return "Sem artes para comparar: nada foi aplicado";
    case DA_SEM_CHECKPOINT: *cor = 2; return "Não foi possível salvar o checkpoint";
    case DA_DESLIGADO: return "Aplicação automática desligada neste build";
    case DA_CANCELADO: *cor = 2; return "Cancelado: configuração anterior restaurada";
    case DA_RESTAURADO_MANUAL: *cor = 1; return "Configuração anterior restaurada";
    case DA_RUIDO: *cor = 1; return "Diferença dentro do ruído: o perfil atual foi mantido";
    case DA_SEM_PERFIL: *cor = 2; return "Não foi possível salvar o perfil: configuração anterior restaurada";
    case DA_LIMITADO: *cor = 2; return "Perfil limitado pela configuração: nada foi alterado";
    case DA_ALTERADO: *cor = 2; return "Configuração mudou durante o teste: perfil não salvo";
    case DA_RESTAURADO_SESSAO: *cor = 2; return "Configuração anterior restaurada só nesta sessão: falha ao salvar";
    default: return "Nada foi aplicado";
  }
}

static const char *nomeFonteAjuste(int f) {
  return f <= 0 ? "Automático" : ptv_fonte_rotulo(f);
}

// PONTEIRO (#99). Os alvos das ilhas poem o foco nas MESMAS variaveis das
// setas (focoModo no objetivo, d.botao no resultado); o OK do clique segue o caminho de sempre. So foco:
// nada abre, nada roda, e o que ja esta em foco nao e mexido.
static int dgPonteiroLivre(void) {
  return !d.intro && !introGlobal && !sairTela;
}
// Cartao de objetivo: hover e clique so ESCOLHEM o modo (ativar proprio); o
// OK do teclado nessa fileira inicia o teste, mas um clique no cartao nao
// pode disparar oito minutos de rede.
static void ponteiroModo(int i, int b) {
  (void)b;
  if (!dgPonteiroLivre() || atomic_load(&d.estado) != 0 || i < 0 || i > 1) return;
  focoModo = i;
}
// The start button is the only one: hover has nothing to move, click is OK.
static void ponteiroIniciar(int i, int b) { (void)i; (void)b; }
static void ponteiroBotaoRes(int i, int b) {
  int lista[B_N];
  (void)b;
  if (!dgPonteiroLivre() || atomic_load(&d.estado) != 2 || d.sugEstado == DS_TESTANDO) return;
  if (i < 0 || i >= botoesVisiveis(lista)) return;
  d.botao = i;
}
int diagnostico_teste_foco(int *modo, int *botao) {
  if (modo) *modo = focoModo;
  if (botao) *botao = d.botao;
  return atomic_load(&d.estado);
}

static void diagnosticoAntigo(Uint32 agora);
#include "diagnostico_ilha.inc"

void diagnostico_desenhar(Uint32 agora) {
  // GLASS UI: as ilhas de diagnostico_ilha.inc sobre a arte, como Ajustes.
  { int est = atomic_load(&d.estado);
    ajustes_ui_fundo();
    if (est == 0) {
      if (d.intro) gfx_opacidade_grupo = 0.16f;   // a tela RECUA atras do modal
      dgObjetivo();
      gfx_opacidade_grupo = 1.0f;
      if (d.intro) { ponteiro_camada(); dgApresentacao(0); }
      return;
    }
    if (est == 1) { dgAndamento(agora); return; }
    if (est == 2) {
      if (d.intro) gfx_opacidade_grupo = 0.16f;
      dgResultado();
      gfx_opacidade_grupo = 1.0f;
      if (d.intro) { ponteiro_camada(); dgApresentacao(0); }
      return;
    }
  }
  diagnosticoAntigo(agora);
}

// Cancelled / error states.
static void diagnosticoAntigo(Uint32 agora) {
  float ar, ag, ab, x0 = areaX(), W = areaW(), px = x0 + (W - 1400.0f) * 0.5f;
  int cor;
  (void)agora;
  ajustes_acento(&ar, &ag, &ab);
  txt_desenhar(txt_linha(TXT_TITULO1, i18n("Diagnóstico e otimização"), 255, 255, 255, 255), x0, NV_MARGEM_Y);
  painel((GfxRect){ px, 260.0f, 1400.0f, 360.0f }, ar, ag, ab);
  txt_desenhar(txt_linha(TXT_TITULO2, i18n(d.erro[0] ? d.erro : "O teste foi cancelado."), 240, 190, 180, 255), px + 60.0f, 340.0f);
  txt_desenhar(txt_linha(TXT_BODY, i18n(d.aplicacao == DA_CANCELADO ? textoAplicacao(&cor)
                                        : "Nenhuma configuração foi alterada."), 182, 190, 202, 255), px + 60.0f, 420.0f);
  txt_desenhar(txt_linha(TXT_CAPTION, i18n("OK tenta de novo · Voltar sai"), 172, 176, 184, 255), px + 60.0f, 540.0f);
  if (d.intro) desenharApresentacao(0);
}

int diagnostico_quer_sair(void) { return sairTela; }

void diagnostico_encerrar(void) {
  atomic_store(&d.cancelado, 1);
  if (d.fio) { SDL_WaitThread(d.fio, NULL); d.fio = NULL; }
  if (d.fioSug) {
    SDL_WaitThread(d.fioSug, NULL); d.fioSug = NULL;
    if (d.sugEstado == DS_TESTANDO) ajustes_definir_destaque(d.sugFonteAntes, d.sugDifAntes);
  }
  desfazerExperimento();
}
