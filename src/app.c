// Roteador de telas.
//
// Antes disto o main.c decidia entre home e detalhe com um if. Com menu, busca,
// biblioteca, ajustes e player, esse if viraria um emaranhado onde cada tela
// precisa saber das outras — e a regra de "quem come a tecla" ficaria espalhada
// por seis arquivos. Aqui existe uma tela CORRENTE e uma unica ordem de
// prioridade, escrita num lugar so.
//
// Ordem de quem recebe o D-pad, de cima para baixo:
//   1. player  — cobre a tela inteira
//   2. detalhe — camada sobre a tela corrente
//   3. menu    — camada sobre a tela corrente
//   4. a tela corrente (home, busca, biblioteca ou ajustes)
#include "step.h"
#include "linguas.h"
#include "arranque.h"
#include "celbotao.h"
#include "central.h"
#include "teclado.h"
#include "ponteiro.h"
#include "app.h"
#include "teclavoltar.h"
#include "deeplink.h"
#include "telefoneui.h"
#include "descanso.h"
#include "logoapp.h"
#include "registro.h"
#include "entrada_texto.h"
#include "addonsui.h"
#include "login.h"
#include "sessao.h"
#include "perfis.h"
#include "fontevolta.h"
#include "cacheboost.h"
#include "retomamorna.h"
#include "dados.h"
#include "idiomaorig.h"
#include "fonteescolha.h"
#include "fontesonda.h"
#include "fonteregra.h"
#include "aquecer.h"
#include "addonstats.h"
#include "inicio.h"
#include "perfilsel.h"
#include "perfisessao.h"
#include "sync.h"
#include "listas.h"
#include "text.h"
#include "tex_cache.h"
#include "memlog.h"
#include "mkvass.h"
#include "assrender.h"
#include "artehero.h"
#include "vertudo.h"
#include "webosver.h"
#include "livetv_regras.h"
#include "bufavanco.h"
#include "posplay.h"
#include "ctxmenu.h"
#include "ctxlista.h"
#include "marco.h"
#include <string.h>
#include "home.h"
#include "trailer.h"
#include "detail.h"
#include "menu.h"
#include "busca.h"
#include "spotlight.h"
#include "explorar.h"
#include "salvos.h"
#include "contapend.h"
#include "vistonao.h"
#include "contalib.h"
#include "salvospainel.h"
#include "dicascontrole.h"
#include "avisos.h"
#include "atualizacao.h"
#include "ilha.h"
#include "ilhasalvar.h"
#include "ilhaacao.h"
#include "plrilha.h"
#include "sinopse.h"
#include "ilhacart.h"
#include "cwretido.h"
#include "ilhasinais.h"
#include "ajustes.h"
#include "ajustes_ux.h"
#include "anim.h"
#include "player.h"
#include "dvtela.h"
#include "legsync.h"
#include "badges.h"
#include "streams.h"
#include "bibclean.h"
#include "sizeguide.h"
#include "layoutguide.h"
#include "sourcepick.h"
#include "anos.h"
#include "streamfitdur.h"
#include "streamfitpassiva.h"
#include "vazao.h"
#include "rede.h"
#include <unistd.h>
#include "ondever.h"
#include "fontepref.h"
#include "audiomemoria.h"
#include "fontesmortas.h"
#include "video.h"
#include "addons.h"
#include "legauto.h"
#include "idioma.h"
#include "descoberta.h"
#include "ilha_voo.h"
#include "colecoes.h"
#include "proximo.h"
#include "visto.h"
#include "faixas.h"
#include "legenda2.h"
#include "episodios.h"
#include <pthread.h>
#include <stdatomic.h>
#include <stdlib.h>
#include <time.h>

// Link de debrid expira em minutos; um minuto e folga suficiente para o usuario
// apertar Reproduzir logo depois de abrir o titulo sem pagar uma busca a mais.
#define NV_LINK_VALIDO_MS 60000
// Uma URL pode responder bem a sonda e ainda assim travar quando o player
// abre o conteudo real. Filme nao passa pelo watchdog de canal, entao sem este
// prazo a tela fica em "carregando" para sempre e a pessoa precisa abrir a
// folha para escolher outra fonte na mao.
// (o prazo da abertura mora em inicio.h: 8 s sem sinal, 30 s com dado chegando)
#define VOD_FONTE_BUFFER_MS 30000

// PORTA DE TESTE: "abrir:tt0121955" em /tmp/nuvio-key (main.c) abre o titulo
// pelo mesmo caminho de uma recomendacao ou aviso — sem navegar ate ele por
// setas. Chegar em South Park pela busca com o teclado da tela sao dezenas de
// teclas; aqui e uma linha.
static char abrirTeste[64];
void app_abrir_titulo(const char *imdb) {
  snprintf(abrirTeste, sizeof abrirTeste, "%s", imdb ? imdb : "");
}

static int aguardandoFonte;
// The choice is made while the add-ons are still answering (8 s, see below).
// autoEsperaN > 0: none of the streams in served; try again when the list grows.
static int autoEsperaN;
static void idBaseDoTitulo(char *dst, size_t tam);
static int prefFolhaN = -1;
// Episodio que o card de "Continuar assistindo" ANUNCIAVA quando o OK pediu
// para tocar (issue #93). Armado no ramo home_pediu_tocar e consumido pelo
// ramo de detail_pediu_reproduzir, no lugar do episodioAlvo — que neste
// instante ainda nao tem a lista de episodios nem o "proximo" que
// continuar_desenhar calculou para desenhar o card.
static int cwTocarT, cwTocarE;
// Episode the source sheet was opened FOR (#513). Not cwTocar: that slot is
// rewritten every frame by Continue Watching, the island and the agenda, and
// the sheet stays up across frames (stream_folha_aberta eats the keys). A
// later writer used to replace the latched T/E before the pick, or stamp one
// onto a title-level sheet that had none.
static int folhaTocarT, folhaTocarE;
static void gravarFolhaTocar(int t, int e, int tem) {
  if (tem && t >= 0 && e > 0) { folhaTocarT = t; folhaTocarE = e; }
  else folhaTocarT = folhaTocarE = 0;
}
static int consumirFolhaTocar(int *t, int *e) {
  if (folhaTocarT < 0 || folhaTocarE <= 0) return 0;
  if (t) *t = folhaTocarT; if (e) *e = folhaTocarE;
  folhaTocarT = folhaTocarE = 0;
  return 1;
}
// O MESMO OK num card cujo episodio TERMINOU e cuja lista de episodios ainda
// nao chegou: a pagina abre e o toque fica esperando a lista para achar o
// proximo, em vez de recomecar o terminado. `cwEsperaItem` e uma copia: a
// fileira pode ser refeita enquanto a lista chega.
static int cwEspera;
static CatItem cwEsperaItem;
static Uint32 cwEsperaDesde;
#define CW_ESPERA_MS 15000u
static pthread_t fioFonte;
static int fioFonteVivo;
static _Atomic int fonteEscolhida = -2;   // release/acquire entre verificacao e UI
static _Atomic unsigned stalkerGeracao;
enum { FJOB_IDLE, FJOB_RUNNING, FJOB_DONE };
// The only source job left: renew the expired link of the stream that was playing.
typedef struct {
  _Atomic int estado;
  int resultado, indice;
  Uint32 prazo;
  unsigned geracao, listaGeracao;
  uint64_t sessaoPerfil;
  char id[80];
  AddonsConsulta *consulta;
  Stream renovada;
  char tipoVod[16];
} FonteJob;
static FonteJob fonteJob;
static int renovarIndice;
static unsigned fontePedidoGeracao;
static int fontePendente;   // a renewal waiting for the previous worker
static unsigned fontePendenteGeracao;
static char fontePendenteId[80];
// A folha foi aberta com um player ESPERANDO fonte.
// Serve para uma pergunta so: se ela fechar sem escolha, quem avisa o player?
// Sem isto, sair da folha com Voltar deixaria a tela em "carregando" para
// sempre — o pedido de fonte ja tinha sido consumido e ninguem mais viria.
static int    folhaParaTocar;

// So o automatico usa o fallback. Uma escolha manual e uma decisao explicita
// do dono e nao pode ser trocada por outra fonte por tras da tela.
static int    fonteVODAutomatica;

// O episodio que o Next abriu buscando : a escolha dele pensa
// primeiro no bingeGroup da fonte que tocava (escolhaDoNext).
static char buscaNextAlvo[64];
static Uint32 fonteVODDesde;
static Uint32 fonteManualDesde;   // OK na folha de Fontes: prazo ate o primeiro quadro

static double fonteFalhaPos = -1.0;
static int vodRenovou;
static Uint32 vodRenovandoDesde;
static double vodRenovarPos;
static void limparFonteVOD(void);
// FONTE PROVOU TOCAR: a posicao andou >= 2 s reais nesta candidata, seja qual for
// a duracao da midia e o estado de aguardandoFonte (automatica ou manual). E a UNICA porta da marca de fonte morta: so se grava com
// ela falsa (marcarFonteMorta) e ela verdadeira apaga a marca. Pulos de posicao
// (retomada, seek) nao contam: so passos curtos entre quadros.
static int    provaAtual = -1, provaTocou, provaLimpa;
static unsigned provaGeracao;
static double provaPos = -1, provaSeg;
static void provaZerar(void) {
  provaAtual = -1; provaTocou = provaLimpa = 0; provaPos = -1; provaSeg = 0;
}
static int fonteProvouTocar(void) {
  double p;
  if (provaAtual != stream_atual() || provaGeracao != stream_lista_geracao()) {
    provaZerar();
    provaAtual = stream_atual(); provaGeracao = stream_lista_geracao();
  }
  if (provaTocou || !player_aberto() || !video_pronto()) return provaTocou;
  p = video_pos();
  if (provaPos >= 0 && p > provaPos && p - provaPos <= 5.0) provaSeg += p - provaPos;
  provaPos = p;
  if (provaSeg >= 2.0) provaTocou = 1;
  return provaTocou;
}
static void marcarFonteMorta(int indice) {
  if (fonteProvouTocar()) stream_automatico_excluir(indice);
  else stream_vod_falhou(indice);
}
// A fonte que vai para o player e outra candidata: a prova recomeca.
static void definirFonteVOD(const char *url) {
  vodRenovou = 0;
  provaZerar(); faixas_fonte_trocada(); player_definir_fonte(url);
}
static void invalidarPerfil(void) {
  retomamorna_cancelar(); cacheboost_backend_quadro(0);
  player_descartar_retido();
  cacheboost_backend_descartar();   // #492: o trecho guardado do ultimo titulo era do perfil anterior
  ilhacart_esquecer_vivo();
  home_retomar_esquecer();
}

static int fonteJobCancelado(void *u) {
  FonteJob *job = u;
  if ((Sint32)(SDL_GetTicks() - job->prazo) >= 30000) return 1;
  if (!nv_perfil_sessao_atual(job->sessaoPerfil)) return 1;
  return job->geracao != atomic_load_explicit(&stalkerGeracao, memory_order_acquire);
}
static void *renovarFonteVod(void *u) {
  FonteJob *job = u;
  job->resultado = stream_vod_renovar(job->consulta, job->id, job->tipoVod,
      job->indice, job->listaGeracao, fonteJobCancelado, job, &job->renovada)
      ? job->indice : -1;
  atomic_store_explicit(&job->estado, FJOB_DONE, memory_order_release);
  return NULL;
}
static unsigned novaGeracaoFonte(void) {
  sourcepick_stop();   // a new choice ends the checks of the previous one
  return atomic_fetch_add_explicit(&stalkerGeracao, 1, memory_order_acq_rel) + 1;
}
static void limparFontePendente(void) {
  fontePendente = 0;
  fontePendenteGeracao = 0;
  fontePendenteId[0] = 0;
}
static void limparFonteVOD(void) {
  fonteFalhaPos = -1.0;
  vodRenovou = 0; vodRenovandoDesde = 0;
  fonteVODAutomatica = 0;
  buscaNextAlvo[0] = 0;
  provaZerar();
  fonteVODDesde = 0;
  fonteManualDesde = 0;
}

// One worker at a time: 1 = queued behind the running one, -1 = could not start.
static int iniciarRenovacao(unsigned geracao, const char *id) {
  FonteJob *job = &fonteJob;
  const CatItem *c = cat_item(player_indice());
  if (fioFonteVivo || atomic_load_explicit(&job->estado, memory_order_acquire) != FJOB_IDLE)
    return 1;
  job->resultado = -1;
  job->geracao = geracao;
  job->indice = renovarIndice;
  job->listaGeracao = stream_lista_geracao();
  job->sessaoPerfil = nv_perfil_sessao_ler();
  job->prazo = vodRenovandoDesde;
  snprintf(job->id, sizeof job->id, "%s", id);
  if (!c || !(job->consulta = addons_consulta_capturar())) return -1;
  snprintf(job->tipoVod, sizeof job->tipoVod, "%s", c->tipo);
  atomic_store_explicit(&job->estado, FJOB_RUNNING, memory_order_release);
  if (!nv_perfil_sessao_atual(job->sessaoPerfil) ||
      pthread_create(&fioFonte, NULL, renovarFonteVod, job) != 0) {
    atomic_store_explicit(&job->estado, FJOB_IDLE, memory_order_release);
    addons_consulta_liberar(job->consulta); job->consulta = NULL;
    return -1;
  }
  fioFonteVivo = 1;
  return 0;
}
static int pedirRenovacao(unsigned geracao, const char *id) {
  int r = iniciarRenovacao(geracao, id);
  if (r == 1) {
    fontePendente = 1;
    fontePendenteGeracao = geracao;
    snprintf(fontePendenteId, sizeof fontePendenteId, "%s", id);
  }
  return r;
}
#include "catalogo.h"
#include "gfx.h"
#include "catalogo.h"
#include "layout.h"
#include "segurar.h"
#include "logrede.h"
#include "ajweb.h"
#include <stdio.h>

static Tela tela = TELA_HOME;
#if defined(NV_LINUX_DESKTOP) || defined(NV_WINDOWS)
static int uiPreview;
#endif
static int sair = 0;

// Nome curto da tela em cena, para o log de campo ("[gpu-modos] lento: ...
// tela=episodios"). O que fica POR CIMA vence: painel de Fontes, Episodios e
// Faixas sobre o player, Salvos, menu e detalhe sobre a home. Sem isto a linha
// de FPS baixo nao diz em que tela a TV caiu, e nao ha como separar o custo do
// vidro em Episodios do custo em qualquer outra. So letras minusculas e '-'.
const char *app_tela_nome(void) {
  static const char *const NOMES[] = {
    "login", "escolha-perfil", "home", "explorar", "busca", "perfil",
    "ajustes", "player", "social", "addons", "agenda", "plugins"
  };
  if (stream_folha_aberta()) return "fontes";
  if (episodios_aberto()) return "episodios";
  if (faixas_aberta()) return "faixas";
  if (spainel_aberto()) return "salvos";
  if (menu_aberto()) return "menu";
  if (tela == TELA_HOME && detail_aberto()) return "detalhe";
  if ((unsigned)tela < sizeof NOMES / sizeof *NOMES) return NOMES[tela];
  return "?";
}
static int saiuPorEsquerda, saiuPorCima;   // a ultima tecla foi ESQUERDA ou CIMA (ver app_evento)
// perfis_ativo() no instante em que a tela de escolha abriu. So serve para uma
// pergunta: a pessoa TROCOU de perfil, ou confirmou o mesmo? Agora que a tela
// aparece a cada arranque, confirmar o mesmo perfil e o caso comum — e recarga
// (invalidar o Trakt, reaplicar ajustes, um ciclo de sync inteiro de ~8
// requisicoes) num perfil que nao mudou seria pagar o preco da troca em toda
// abertura do app.
static int perfilAntes = 1;
static uint64_t perfilSessaoAplicada;
static char perfilDirArte[512];
// Quando a troca de perfil comecou a preparar a home nova. Ver o teto abaixo.
static Uint32 trocaPerfilDesde;
// Teto da espera pela home do perfil novo. A rede lenta nunca prende a pessoa
// na tela de escolha mais do que isto; passado ele, a home abre como estiver.
#define TROCA_PERFIL_TETO_MS 6000

// O detalhe precisa do retangulo REAL de onde o card saiu para o voo comecar
// dali. Cada tela que abre um titulo entrega o seu; quando nenhuma entrega
// (caso do menu ou de um indice vindo de fora), cai para a tela inteira.
// `exigeArte` = 0 para o pos-play e a grade (abriam mesmo sem arte);
// `descartarRetido` = 0 so no pos-play (nunca descartou a sessao retida).
static void abrirTitulo(const HomeItem *it, int exigeArte, int descartarRetido) {
  if (!it || (exigeArte && !it->arte)) return;
  // Uma pagina nova pode abrir trailer no mesmo plano. Retomar na ilha ja
  // foi tratado antes deste caminho, sem passar pela pagina nem por fontes.
  if (descartarRetido) player_descartar_retido();
  // Discovery serves native tmdb: ids through Nuvio, including titles with
  // no IMDb mapping. Open the existing card and let its metadata load there.
  detail_abrir(it);
}

static void abrirPorIndice(int i) {
  const CatItem *c = cat_item(i);
  if (!c || (!c->backdrop[0] && !c->poster[0])) return;
  HomeItem it;
  GfxRect tudo = { 0, 0, NV_TELA_W, NV_TELA_H };
  // O `it` e da PILHA e esta funcao preenchia todos os campos MENOS o indice —
  // que ia como lixo. Como a biblioteca e a busca abrem por aqui, qualquer
  // titulo escolhido nelas levava ao mesmo filme. A home nao sofria porque ela
  // entrega o HomeItem inteiro, ja com o indice.
  //
  // O campo existe exatamente por causa deste defeito, e o comentario dele em
  // home.h ja avisava: "faltava, e por isso o detalhe abria sempre o item 0".
  // Zerar a struct antes garante que o proximo campo novo nasca definido em vez
  // de repetir a historia.
  memset(&it, 0, sizeof it);
  it.indice = i;
  it.rect = tudo;
  it.arte = c->backdrop[0] ? c->backdrop : c->poster;
  it.titulo = c->titulo;
  it.genero = c->genero;
  it.meta = c->meta;
  abrirTitulo(&it, 1, 1);
}

// Monta o id que os addons esperam. Para serie e "tt1234567:temporada:episodio";
// sem os dois numeros a resposta volta VAZIA com HTTP 200, e era por isso que o
// addons_buscar cravava ":1:1" — o que fazia toda a serie mostrar as fontes do
// episodio 1, qualquer que fosse o escolhido.
static void idDoAlvo(const CatItem *ci, char *dst, size_t n) {
  int t = 0, e = 0;
  if (!ci) { if (n) dst[0] = 0; return; }
  if (!strcmp(ci->tipo, "series") && detail_ep_foco(&t, &e) && t >= 0 && e > 0)
    // cat_id_stream: "tt:T:E" no IMDb; o id do video do addon nos demais
    // ("kitsu:41370:5"). Os dois callers passam o item do detalhe.
    cat_id_stream(detail_indice(), t, e, dst, (unsigned)n);
  else
    snprintf(dst, n, "%s", ci->imdb);
}


static void trocarTela(Tela nova) {
  if (nova == tela) return;
  if (tela == TELA_AJUSTES) ajustes_encerrar();
  // #318: a tela piscava e congelava logo depois de uma troca de tela
  // (Android). A linha fica para o proximo relato, com teto: as 120 primeiras
  // trocas e depois no maximo uma a cada 10 s.
  { static int nTr; static Uint32 ultTr; Uint32 agTr = SDL_GetTicks();
    if (nTr < 120 || agTr - ultTr >= 10000) {
      nTr++; ultTr = agTr;
      printf("[transicao] tela %d -> %d t=%u\n", (int)tela, (int)nova, (unsigned)agTr);
    } }
  tela = nova;
  // Cada tela zera o proprio estado ao ser aberta: voltar para a busca com o
  // texto de duas navegacoes atras seria lixo, nao memoria util.
  switch (tela) {
    case TELA_EXPLORAR:   explorar_iniciar();   break;
    case TELA_BUSCA:      busca_iniciar();      break;
    case TELA_AJUSTES:    ajustes_iniciar();    break;
    default: break;
  }
}

static void alvoPlayer(char *alvo, size_t tam) {
  const CatItem *c = cat_item(player_indice());
  int t, e;
  player_episodio_atual(&t, &e);
  if (!c) { alvo[0] = 0; return; }
  if (t >= 0 && e > 0) cat_id_stream(player_indice(), t, e, alvo, (unsigned)tam);
  else snprintf(alvo,tam,"%s",c->imdb);
}
// --- StreamFit runtime and passive gate (F03) -------------------------------
// RUNTIME OF THE EXACT TARGET, from metadata the catalog already parsed. Asked
// by the sources sheet when it opens (UI thread) with the id it will classify;
// answers only when that id is the one the player or the detail would request
// (alvoPlayer / idDoAlvo — the same functions that stamp stream_definir_alvo),
// so another title or episode never lends its runtime. Movie: the Cinemeta/addon
// "runtime" kept in CatItem.meta. Episode: that episode's own runtime (the
// /meta video or TMDB season episode), never the show's or a season total.
static double fitRuntimeItem(int indice, int t, int e) {
  const CatItem *c = cat_item(indice);
  if (!c) return 0;
  if (t >= 0 && e > 0) {
    int n = cat_n_episodios(indice);
    for (int k = 0; k < n; k++) {
      const CatEp *ep = cat_episodio(indice, k);
      if (ep && ep->temporada == t && ep->episodio == e) return streamfitdur_texto(ep->duracao);
    }
    return 0;
  }
  return !strcmp(c->tipo, "movie") ? streamfitdur_meta_filme(c->meta) : 0;
}
static double fitRuntimeMeta(const char *alvo) {
  char a[64];
  int t = 0, e = 0;
  if (!alvo || !*alvo) return 0;
  if (player_aberto()) {
    alvoPlayer(a, sizeof a);
    if (!strcmp(a, alvo)) { player_episodio_atual(&t, &e); return fitRuntimeItem(player_indice(), t, e); }
  }
  { const CatItem *ci = cat_item(detail_indice());
    idDoAlvo(ci, a, sizeof a);
    if (ci && !strcmp(a, alvo)) {
      if (!strcmp(ci->tipo, "series") && !(detail_ep_foco(&t, &e) && t >= 0 && e > 0)) return 0;
      return fitRuntimeItem(detail_indice(), t, e);
    }
  }
  return 0;
}
// REAL MEDIA DURATION of the player's own source (player_duracao_midia), for
// the player's exact target. A new file or target clears the previous media
// duration first; metadata of that target stays. Every frame, cheap.
static void fitDuracaoMidia(void) {
  static char ultAlvo[64];
  static unsigned long ultUrl;
  static int enviado;
  char alvo[64];
  unsigned long h = 5381;
  double d;
  if (!player_aberto()) return;
  alvoPlayer(alvo, sizeof alvo);
  for (const char *p = video_url_atual(); p && *p; p++) h = h * 33 + (unsigned char)*p;
  if (strcmp(alvo, ultAlvo) || h != ultUrl) {
    if (ultAlvo[0] && enviado) stream_fit_duracao(ultAlvo, 0, SF_DUR_MEDIA);
    snprintf(ultAlvo, sizeof ultAlvo, "%s", alvo);
    ultUrl = h; enviado = 0;
  }
  if (!enviado && alvo[0] && !vazao_url_aviso(video_url_atual()) && player_duracao_midia(&d)) {
    stream_fit_duracao(alvo, d, SF_DUR_MEDIA);
    enviado = 1;
  }
}
// PASSIVE TELEMETRY GATE: only the Android backend session that is the
// player's real source may feed StreamFit. Trailer, warning clip,
// paused-in-mini or idle pipeline: generation 0, every window is stale.
static void fitPassivaPermitir(void) {
}

static void origemFontes(const CatItem *c) {
  char base[NV_ADDON_URL_MAX] = "";
  if (c && !idbase_e_imdb(c->imdb))
    addons_base_por_id_copiar(c->origem, base, sizeof base);
  addons_definir_origem(base);
}

static void buscarParaPlayerModo(int renovar) {
  char alvo[64]; alvoPlayer(alvo,sizeof alvo);
  // Episodio novo abre um ciclo novo de fontes. A fonte automatica do
  // episodio anterior nao pode contaminar o watchdog nem a lista de exclusao.
  limparFonteVOD();
  autoEsperaN = 0;
  // CARIMBA O ALVO ANTES DE PEDIR (issue #101). A lista que voltar passa a
  // saber de que episodio ela e; sem isto ninguem consegue distinguir "a lista
  // do E6" de "a lista do E5 que ninguem invalidou". Ver streams.h.
  stream_definir_alvo(alvo);
  {
    const CatItem *c = cat_item(player_indice());
    if (c && alvo[0]) {
      origemFontes(c);
      if (renovar) addons_buscar_renovar(alvo,c->tipo); else addons_buscar(alvo,c->tipo);
      addons_buscar_legendas(alvo,c->tipo);
    }
  }
}
static void buscarParaPlayer(void) { buscarParaPlayerModo(0); }

// RENOVA POR IDADE **E POR DONO** (issue #101).
//
// O alvo tambem mudou: era idDoAlvo(), o episodio EM FOCO na pagina, e
// quem toca nem sempre e ele — "Retomar" e o card de Continuar assistindo
// abrem outro episodio (cwTocar/episodioDoDetalhe), e a busca saia para um id
// diferente do que ia reproduzir. alvoPlayer le o episodio ja definitivo,
// depois de player_abrir.
//
// E a condicao deixou de ser so o relogio: a lista podia ter 3 s de vida
// e ser do episodio anterior, e ai nada a refazia. Idade cobre o link
// assinado que expira; o dono cobre o episodio errado. Sao duas coisas.
static void renovarListaDoPlayer(void) {
  const CatItem *ci = cat_item(player_indice());
  char alvoP[64]; alvoPlayer(alvoP, sizeof alvoP);
  if (ci && ci->imdb[0] && alvoP[0] &&
      (stream_idade_ms() > NV_LINK_VALIDO_MS || !stream_lista_do_alvo(alvoP))) {
    printf("fonte: lista com %ums%s, renovando (%s)\n",
           (unsigned)stream_idade_ms(),
           stream_lista_do_alvo(alvoP) ? "" : " e de outro alvo", alvoP);
    stream_definir_alvo(alvoP);
    origemFontes(ci);
    addons_buscar(alvoP, ci->tipo);
  }
}

// Test hooks for tests/detail_ep_fonte_trava.c.
void app_teste_cw_tocar(int t, int e) { cwTocarT = t; cwTocarE = e; }
void app_teste_gravar_folha(int t, int e, int tem) { gravarFolhaTocar(t, e, tem); }
int app_teste_consumir_folha(int *t, int *e) { return consumirFolhaTocar(t, e); }
// ID BASE DO TITULO EM JOGO, sem ":temporada:episodio".
//
// E a chave da preferencia de fonte, e ela e DO TITULO de proposito: o issue
// #56 pede que o episodio seguinte continue na fonte do anterior, entao um
// registro por episodio nao serviria para nada — ele so existiria depois de a
// pessoa ja ter escolhido naquele episodio.
static void idBaseDoTitulo(char *dst, size_t tam) {
  const CatItem *c;
  if (tam) dst[0] = 0;
  c = cat_item(player_aberto() ? player_indice() : detail_indice());
  if (!c || !c->imdb[0]) return;
  fontepref_id_base(c->imdb, dst, (unsigned)tam);
}

// O nome que a folha de Fontes poe no titulo de cada linha: o do item que
// idBaseDoTitulo usa (o player aberto, senao o detalhe).
static void nomeParaFolha(void) {
  const CatItem *c = cat_item(player_aberto() ? player_indice() : detail_indice());
  stream_folha_nome(c ? c->titulo : "");
  stream_folha_item(c ? (player_aberto() ? player_indice() : detail_indice()) : -1);
}

static void episodioDoDetalhe(void) {
  int t=0,e=0;
  detail_ep_foco(&t,&e);
  player_definir_episodio(t,e);
}


// Um unico worker pode existir. O fio de desenho so junta depois de DONE;
// enquanto RUNNING, uma troca invalida por geracao e agenda o pedido seguinte.
static void processarFonteJob(void) {
  FonteJob *job = &fonteJob;
  if (!fioFonteVivo ||
      atomic_load_explicit(&job->estado, memory_order_acquire) != FJOB_DONE)
    return;
  pthread_join(fioFonte, NULL);
  fioFonteVivo = 0;
  atomic_store_explicit(&job->estado, FJOB_IDLE, memory_order_release);
  if (nv_perfil_sessao_atual(job->sessaoPerfil) && job->geracao == fontePedidoGeracao &&
      job->geracao == atomic_load_explicit(&stalkerGeracao, memory_order_acquire) &&
      vodRenovandoDesde && aguardandoFonte == 2 && player_aberto() && !player_quer_sair()) {
    aguardandoFonte = 0; vodRenovandoDesde = 0;
    if (job->resultado >= 0 && addons_consulta_atual(job->consulta) &&
        stream_vod_renovada_aplicar(job->resultado, job->listaGeracao,
                                    &job->renovada, job->sessaoPerfil)) {
      const Stream *s = stream_item(job->resultado);
      stream_definir_atual(job->resultado);
      video_definir_cabecalhos(s->cabecalhos);
      player_definir_retomada_fonte(vodRenovarPos);
      definirFonteVOD(s->url);
      vodRenovou = 1;
      fonteVODDesde = fonteManualDesde = inicio_carimbo(SDL_GetTicks());
    } else player_erro_fonte_motivo(i18n("A fonte não respondeu a tempo."), NULL);
  }
  addons_consulta_liberar(job->consulta); job->consulta = NULL;
  // The slot is free: a renewal queued during the switch may start now.
  if (fontePendente && aguardandoFonte == 2 &&
      fontePendenteGeracao == fontePedidoGeracao &&
      fontePendenteGeracao == atomic_load_explicit(&stalkerGeracao, memory_order_acquire)) {
    unsigned geracao = fontePendenteGeracao;
    char id[80];
    snprintf(id, sizeof id, "%s", fontePendenteId);
    limparFontePendente();
    if (iniciarRenovacao(geracao, id) < 0) fonteEscolhida = -1;
  }
}
static void cancelarFonteSeSaiu(void) {
  if ((fioFonteVivo || fontePendente) && (player_quer_sair() || !player_aberto())) {
    novaGeracaoFonte();
    fonteEscolhida = -1;
    limparFontePendente();
  }
}

// NENHUMA FONTE, COM A CAUSA NO CARTAO (issue #112). Antes daqui saia sempre
// o cartao generico: "Nao foi possivel abrir a fonte / Abra Fontes para
// escolher outra opcao" — numa lista vazia, nada foi aberto e
// a folha de Fontes estaria vazia, entao as duas frases mandavam a pessoa a
// um lugar sem saida. No registro 1647 (Samsung) foram oito canais assim e o
// relato foi "tela preta". A causa ja existia para a folha de fontes
// (addons_motivo_vazio); aqui ela vira o titulo do cartao. Sem causa
// conhecida (lista do cache, ou houve fonte e nenhuma serviu) o canal ainda
// ganha uma frase de canal, e o filme fica com a generica.
static void erroSemFonte(void) {
  char motivo[160];
  if (stream_filtro_bloqueou()) {
    player_erro_fonte_motivo(i18n("Nenhuma fonte passa pelos filtros"),
        i18n("Revise os filtros em Fontes e addons."));
    return;
  }
  if (addons_motivo_vazio(motivo, sizeof motivo))
    player_erro_fonte_motivo(motivo, i18n("Abra Fontes para escolher outra opção ou recarregar."));
  else player_erro_fonte();
}


// 1 quando a escolha em curso e a do Next com uma fonte tocando para seguir
// (bingeGroup).
static int escolhaDoNext(const char *base) {
  char alvo[64];
  if (!buscaNextAlvo[0] || !base[0]) return 0;
  alvoPlayer(alvo, sizeof alvo);
  return !strcmp(alvo, buscaNextAlvo) && fontepref_tocando_de(base, NULL, 0, NULL, 0);
}
static void abrirProximoEpisodio(int t, int e, int apontar) {
  uint64_t sessaoPerfil = nv_perfil_sessao_ler();
  int titulo = player_indice();
  char alvo[64], imdb[64];
  const CatItem *ci = cat_item(titulo);
  snprintf(imdb, sizeof imdb, "%s", ci ? ci->imdb : "");
  // The account can change on a worker: do not hold this lock while closing the player.
  if (!cat_id_stream(titulo, t, e, alvo, sizeof alvo) || !alvo[0] ||
      !nv_perfil_sessao_travar(sessaoPerfil)) {
    player_episodio_pedido_liberar(); return;
  }
  nv_perfil_sessao_destravar();
  player_encerrar();
  limparFonteVOD();
  if (!nv_perfil_sessao_atual(sessaoPerfil)) return;
  player_abrir(cat_indice_vivo(titulo, imdb), NULL);
  player_definir_episodio(t, e);
  if (!nv_perfil_sessao_travar(sessaoPerfil)) { player_encerrar(); return; }
  // Keep the previous episode's progress; the panel must point at the new one.
  if (apontar) cat_apontar_episodio(titulo, t, e);
  nv_perfil_sessao_destravar();
  marco("proximo episodio: buscando fontes");
  snprintf(buscaNextAlvo, sizeof buscaNextAlvo, "%s", alvo);
  buscarParaPlayer();
  aguardandoFonte = 1;
}
// AQUECER CONEXOES (aquecer.h). Sem efeito no .wgt (o navegador cuida das dele).
// Quando a lista de fontes chega ou cresce:
static void aquecerQuandoChegarem(void) {
  static int visto = -1;
  int sn;
  if (!detail_aberto() || player_aberto() || aguardandoFonte) { visto = -1; return; }
  sn = stream_n();
  if (sn == visto) return;
  visto = sn;
  if (sn > 0) {
    char u[6][256];
    const char *p[6];
    int k, q = stream_urls_para_aquecer(u, 6);
    for (k = 0; k < q; k++) p[k] = u[k];
    if (q > 0) aquecer_pedir(p, q);
  }
}
// O titulo tocando desmente a marca, mesmo depois de o vigia vencer.
// A duracao real desta sessao rejeita clipes de aviso e o trailer do detalhe.
// Clipe de aviso (duracao conhecida e curta) tambem anda, mas nao e o titulo.
static void registrarFonteVODTocando(void) {
  double d = video_duracao();
  if (player_quer_sair() || video_falhou() || !fonteProvouTocar() || provaLimpa ||
      (d > 1.0 && d < 120.0)) return;
  provaLimpa = 1;
  stream_vod_tocou(stream_atual());
}

// SONDA DEPOIS DA RECUSA DO PLAYER (#364, fontesonda.h). O player nativo
// recusou a URL no preparo (erro de conexao): repete o pedido pelo nosso
// cliente, FORA do fio de quadro, e escreve uma linha so, sem caminho nem query.
// Uma vez por URL.
typedef struct { char url[4096]; char cab[512]; } SondaRecusa;
static void *sondarRecusaFio(void *u) {
  SondaRecusa *p = u;
  const char *vetor[8];
  char *l, *ctx = NULL, fim[4096], mime[96], linha[400];
  int nc = 0, http = 0, ok;
  long corpo = -1;
  Uint32 t0 = SDL_GetTicks();
  fim[0] = 0; mime[0] = 0;
  for (l = strtok_r(p->cab, "\n", &ctx); l && nc < 7; l = strtok_r(NULL, "\n", &ctx)) vetor[nc++] = l;
  vetor[nc] = NULL;
  ok = rede_url_final_tipo(p->url, 6, nc ? vetor : NULL, fim, sizeof fim, &http,
                           mime, sizeof mime, &corpo);
  // O pedido nao conta os saltos: 1 = "houve ao menos um" quando o destino mudou.
  fontesonda_linha(linha, sizeof linha, ok && fim[0] ? fim : p->url, http,
                   ok && fim[0] && strcmp(fim, p->url) ? 1 : 0, mime,
                   (unsigned)(SDL_GetTicks() - t0));
  printf("%s\n", linha);
  fflush(stdout);
  free(p);
  return NULL;
}
static void sondarAposRecusa(void) {
  static char ultima[4096];
  const char *url = video_url_atual();
  const Stream *s;
  SondaRecusa *p;
  pthread_t t;
  if (!url || !*url || !fontesonda_erro_conexao(video_erro_texto())) return;
  if (!strcmp(url, ultima)) return;
  snprintf(ultima, sizeof ultima, "%s", url);
  s = stream_atual() >= 0 ? stream_item(stream_atual()) : NULL;
  p = calloc(1, sizeof *p);
  if (!p) return;
  snprintf(p->url, sizeof p->url, "%s", url);
  if (s) snprintf(p->cab, sizeof p->cab, "%s", s->cabecalhos);
  if (pthread_create(&t, NULL, sondarRecusaFio, p) == 0) pthread_detach(t);
  else free(p);
}
// ESCOLHA MANUAL QUE NAO ABRE: prazo ate o primeiro quadro (fontevolta.h).
// Vence -> o erro de fonte do player, com "A fonte nao respondeu" e as saidas
// de sempre. O automatico ja tem o proprio prazo (tentarProximaFonteVOD).
static void vigiarAberturaManual(void) {
  FontevoltaSinais g;
  Uint32 desde;
  registrarFonteVODTocando();
  if (!fonteManualDesde) return;
  if (!player_aberto() || player_quer_sair() ||
      fonteVODAutomatica || aguardandoFonte != 0) {
    fonteManualDesde = 0; return;
  }
  // Progresso encerra a abertura mesmo sem duracao.
  if (fonteProvouTocar() || (!video_falhou() && video_pronto() && video_pos() > 0.25)) {
    fonteManualDesde = 0; return;
  }
  desde = SDL_GetTicks() - fonteManualDesde;
  memset(&g, 0, sizeof g);
  g.falhou = video_falhou() || player_fonte_falhou();
  g.pronto = video_pronto() && video_pos() > 0.25;
  g.carregando = player_carregando();
  g.desdeMs = desde;
  // Erro do player no preparo (Media3 2004 etc., video_android.c): sem isto a
  // tela ficava em "Abrindo fonte" ate o prazo, ou para sempre.
  if (g.falhou) {
    fontesonda_recusa(video_url_atual(), video_erro_texto(), 0);
    fflush(stdout);
    sondarAposRecusa();
    fonteManualDesde = 0;
    marcarFonteMorta(stream_atual());
    if (!player_fonte_falhou()) player_erro_fonte();   // the cause comes from the player error
    return;
  }
  if (!fontevolta_abertura_vencida(&g, FONTE_MANUAL_PRAZO_MS) &&
      !(desde > FONTE_MANUAL_PRAZO_MS && !g.pronto)) return;
  printf("[fonte] escolha manual nao abriu em %u ms: erro de fonte\n", (unsigned)desde);
  fflush(stdout);
  fonteManualDesde = 0;
  marcarFonteMorta(stream_atual());
  player_erro_fonte_motivo(i18n("A fonte não respondeu a tempo."), NULL);
}
// PRAZO DE ABERTURA (#202, inicio.h): 15 s sem nenhum sinal de vida, 30 s com
// dado chegando — e o curto so quando a proxima candidata nao e pior que esta
// (nunca baixar a qualidade por pressa; sem proxima, 30 s).
static int aberturaVencida(Uint32 desde) {
  static int chaveAt = -1, chaveN = -1, semPerda;
  InicioAbertura g;
  int at;
  if (!player_carregando() || desde <= INICIO_ABRE_SEM_SINAL_MS || video_fonte_tocou()) return 0;
  // O CAMINHO DO DV ABRINDO nao e fonte muda: o nosso demux abre o arquivo de
  // novo (22,8 s numa fonte lenta da C9, 08/10) e tem o recuo proprio (fonte
  // lenta ou que nao abre volta ao player da TV, video_dv_recuo_consumir).
  if (video_dv_ativo()) return 0;
  at = stream_atual();
  if (at != chaveAt || stream_n() != chaveN) {
    chaveAt = at; chaveN = stream_n();
    semPerda = stream_proxima_sem_perda(at);
  }
  memset(&g, 0, sizeof g);
  g.desdeMs = desde;
  g.proximaSemPerda = semPerda;
  g.dadoChegando = video_pronto() || video_buffer_fim() > 0.5;
  { const Stream *s = stream_item(at);
    g.pesado = s && (s->badges & (badges_bit("r-4k") | badges_bit("v-dv"))); }
  if (!inicio_abre_vencida(&g)) return 0;
  printf("[fonte] sem sinal de abertura em %u ms (prazo %u ms%s)\n", (unsigned)desde,
         inicio_abre_prazo_ms(&g), semPerda ? ", proxima nao e pior" : "");
  fflush(stdout);
  return 1;
}
// A EXPLICACAO DA ESPERA NA ILHA (#202, inicio.h). Por quadro enquanto o cartao
// "Abrindo fonte" esta de pe: o que a abertura esta esperando, em palavras, para
// a pessoa mudar "Espera pelos add-ons" / "Escolha da fonte" se quiser. So
// texto e a dica OK > Ajustes: nunca segura nem decide nada.
// (strcasestr e extensao GNU que a toolchain da webOS nao declara.)
static int contemSemCaixa(const char *h, const char *n) {
  size_t ln = strlen(n);
  for (; *h; h++) if (!strncasecmp(h, n, ln)) return 1;
  return 0;
}
static int fonteViaDebrid(const Stream *s) {
  char u[160];
  if (!s) return 0;
  if (s->infoHash[0]) return 1;
  snprintf(u, sizeof u, "%s", s->url);
  return contemSemCaixa(u, "debrid") || contemSemCaixa(u, "torbox") ||
         contemSemCaixa(u, "premiumize") || contemSemCaixa(u, "/resolve/");
}
static void atualizarMotivoInicio(void) {
  static int ultMotivo = -1;
  static char ultTxt[112];
  InicioSinais sn;
  AddonsInicioInfo ai;
  char txt[112];
  const Stream *st = NULL;
  int m;
  txt[0] = 0;
  if (!player_aberto() || !player_carregando() || player_quer_sair()) {
    if (ultTxt[0]) { ultTxt[0] = 0; ultMotivo = -1; player_definir_motivo_inicio(""); }
    return;
  }
  memset(&sn, 0, sizeof sn);
  memset(&ai, 0, sizeof ai);
  sn.fase = aguardandoFonte == 1 ? INI_FASE_BUSCA
          : aguardandoFonte == 2 ? INI_FASE_VERIFICA : INI_FASE_ABRE;
  sn.desdeMs = sn.fase == INI_FASE_ABRE && fonteVODDesde ? SDL_GetTicks() - fonteVODDesde
                                                          : player_aberto_ha_ms();
  sn.tentativa = fonteVODAutomatica ? 0 : 1;
  if (sn.fase == INI_FASE_BUSCA) {
    addons_inicio_info(&ai);
    sn.pendentes = ai.pendentes; sn.pendenteMudo = ai.pendenteMudo; sn.semResposta = ai.semResposta;
    sn.fontesChegaram = stream_n() > 0;
  } else if (sn.fase == INI_FASE_ABRE) {
    st = stream_item(stream_atual());
    sn.viaDebrid = fonteViaDebrid(st);
  }
  m = inicio_motivo(&sn);
  switch (m) {
    case INI_ESPERA_UM:
      snprintf(txt, sizeof txt, i18n("Esperando %s (lento)"), ai.pendente); break;
    case INI_ESPERA_MUDO:
      snprintf(txt, sizeof txt, i18n("%s não respondeu da última vez"), ai.pendente); break;
    case INI_ESPERA_VARIOS:
      snprintf(txt, sizeof txt, i18n("Esperando %d add-ons"), sn.pendentes); break;
    case INI_NAO_RESPONDEU:
      snprintf(txt, sizeof txt, i18n("%s não respondeu"), ai.semRespostaNome); break;
    case INI_VERIFICANDO:
      snprintf(txt, sizeof txt, "%s", i18n("Verificando a fonte…")); break;
    case INI_FALLBACK:
      snprintf(txt, sizeof txt, "%s", i18n("Fonte falhou, tentando a próxima")); break;
    case INI_ABRINDO_DEBRID: {
      char q[16];
      if (st && st->altura >= 2160) snprintf(q, sizeof q, "4K");
      else if (st && st->altura > 0) snprintf(q, sizeof q, "%dp", st->altura);
      else q[0] = 0;
      if (q[0]) snprintf(txt, sizeof txt, i18n("Abrindo %s pelo debrid…"), q);
      else snprintf(txt, sizeof txt, "%s", i18n("Abrindo pelo debrid…"));
      break; }
    default: break;
  }
  player_definir_motivo_inicio(txt);
  // O que a ilha disse vai para o log uma vez por mudanca: e como se prova, num
  // registro, o que a pessoa viu esperando.
  if (m != ultMotivo || strcmp(txt, ultTxt)) {
    ultMotivo = m;
    snprintf(ultTxt, sizeof ultTxt, "%s", txt);
    if (txt[0]) { printf("[fonte] ilha: %s (%u ms)\n", txt, (unsigned)sn.desdeMs); fflush(stdout); }
  }
}
// A FONTE DO AUTOMATICO TOCOU: vira a preferencia do titulo quando nao ha
// escolha a mao em vigor (fontepref.h, a memoria do automatico). So depois de
// o video estar pronto e andando — uma fonte que foi escolhida e falhou na
// conferencia, ou que o player nao abriu, nunca chega aqui. Serie apenas
// (filme: "Reusar o ultimo link"). Uma vez por fonte/lista.
static void lembrarAutomatica(void) {
  static int ultAtual = -1;
  static unsigned ultGer;
  int at;
  const CatItem *ci = cat_item(player_indice());
  if (!fonteVODAutomatica || !player_aberto() || player_quer_sair() ||
      aguardandoFonte != 0 || !video_pronto() || video_pos() < 3.0 ||
      video_falhou() || player_fonte_falhou()) return;
  at = stream_atual();
  if (at < 0 || (at == ultAtual && stream_lista_geracao() == ultGer)) return;
  if (ci && (!strcmp(ci->tipo, "channel") || !strcmp(ci->tipo, "tv"))) return;
  ultAtual = at; ultGer = stream_lista_geracao();
  { char base[24];
    idBaseDoTitulo(base, sizeof base);
    if (base[0]) fontepref_auto_guardar(base, stream_item(at)); }
}
// O BINGEGROUP DA FONTE QUE TOCA, para a faixa de audio exata (audiomemoria.h):
// copiado aqui, no fio do app, a cada troca de fonte ou de lista. A escolha do
// audio no Android roda no fio do Kotlin e nao pode ler a lista de fontes.
static void bingeDaFonteAtual(void) {
  static int ultAtual = -2;
  static unsigned ultGer;
  int at = stream_atual();
  const Stream *s;
  if (at == ultAtual && stream_lista_geracao() == ultGer) return;
  ultAtual = at; ultGer = stream_lista_geracao();
  s = at >= 0 ? stream_item(at) : NULL;
  audioesc_fonte_binge(s ? s->bingeGroup : "");
}

// A FONTE QUE ESTA TOCANDO, para o Next (fontepref.h, dono 16/10, como o
// Nuvio): qualquer fonte de episodio — do automatico, a mao, ou o link
// reusado — depois de pronta e andando 3 s. So na RAM.
static void lembrarTocando(void) {
  static const Stream *ultS;
  static unsigned ultGer;
  static char ultAlvo[64];
  char alvo[64], base[24];
  const Stream *s;
  int t = 0, e = 0;
  if (!player_aberto() || player_quer_sair() || aguardandoFonte != 0 ||
      !video_pronto() || video_pos() < 3.0 || video_falhou() || player_fonte_falhou()) return;
  s = stream_item(stream_atual());
  if (!s) return;
  alvoPlayer(alvo, sizeof alvo);
  if (s == ultS && stream_lista_geracao() == ultGer && !strcmp(alvo, ultAlvo)) return;
  player_episodio_atual(&t, &e);
  if (t < 0 || e <= 0) return;
  ultS = s; ultGer = stream_lista_geracao();
  snprintf(ultAlvo, sizeof ultAlvo, "%s", alvo);
  idBaseDoTitulo(base, sizeof base);
  if (base[0]) fontepref_tocando(base, s);
}
static void guardarPosicaoFonteFalha(void) {
  // Keep the last valid position for both manual and automatic VOD. A
  // reopening backend may temporarily report zero, so skip recovery frames.
  if (player_aberto() && !player_quer_sair() &&
      aguardandoFonte == 0 && video_pronto() && !video_reconectando() &&
      !video_falhou() && !player_fonte_falhou()) {
    double pos = video_pos();
    if (pos >= 0.0 && isfinite(pos)) fonteFalhaPos = pos;
  }
}
// One fresh addon query per interrupted VOD; silent workers have a deadline.
static void renovarVodInterrompido(void) {
  if (vodRenovandoDesde) {
    if ((Sint32)(SDL_GetTicks() - vodRenovandoDesde) >= 30000) {
      novaGeracaoFonte(); limparFontePendente();
      vodRenovandoDesde = 0; aguardandoFonte = 0;
      player_erro_fonte_motivo(i18n("A fonte não respondeu a tempo."), NULL);
    }
    return;
  }
  if (vodRenovou && video_pronto() && !video_falhou() &&
      video_pos() >= vodRenovarPos + 10.0) vodRenovou = 0;
  if (vodRenovou || fonteFalhaPos <= 0.0 || !video_falhou() ||
      !player_aberto() || player_quer_sair() ||
      aguardandoFonte || player_fonte_falhou()) return;
  int causa = fontesonda_causa(video_erro_texto(), NULL);
  if (causa != FS_CAUSA_REDE && causa != FS_CAUSA_HTTP) return;
  char alvo[64]; alvoPlayer(alvo, sizeof alvo);
  renovarIndice = stream_atual();
  if (renovarIndice < 0 || !alvo[0]) return;
  vodRenovou = 1; vodRenovarPos = fonteFalhaPos;
  unsigned geracao = novaGeracaoFonte();
  vodRenovandoDesde = inicio_carimbo(SDL_GetTicks());
  aguardandoFonte = 2; fontePedidoGeracao = geracao; fonteEscolhida = -2;
  limparFontePendente();
  player_voltar_a_esperar();
  player_toast(i18n("Conexão caiu, reconectando…"), 3000);
  if (pedirRenovacao(geracao, alvo) < 0) {
    vodRenovandoDesde = 0; aguardandoFonte = 0;
    player_erro_fonte();
  }
}
static void recarregarFonteVOD(void) {
  uint64_t sessaoPerfil = nv_perfil_sessao_ler();
  if (!player_aberto() || player_quer_sair() ||
      aguardandoFonte != 0 || !nv_perfil_sessao_atual(sessaoPerfil)) return;
  // Reabrir o pipeline pode chamar firmware; nao segurar a trava do perfil.
  int aceita = video_recarregar();
  if (!nv_perfil_sessao_atual(sessaoPerfil)) return;
  if (!aceita) { player_toast(i18n("Indisponível agora"), 2000); return; }
  // A mesma fonte ganha prazo para reabrir, sem recomecar seu orcamento,
  // refazer a escolha ou marcar o episodio como concluido.
  Uint32 agora = inicio_carimbo(SDL_GetTicks());
  if (fonteVODAutomatica) fonteVODDesde = agora;
  else fonteManualDesde = agora;
}
// #415: ao lado das texturas saem tambem os buffers que tex_aliviar nao ve —
// colheita/legenda do mkvass (parar grava o sidecar parcial e nao bloqueia) e
// a grade de linhas rasterizadas. O texto se refaz sob demanda no quadro.
static void aliviarMemoria(void) {
  tex_aliviar();
  mkvass_low_memory();
  txt_aliviar();
  assrender_aliviar();
  memlog_devolver();
}
static SelSourceOut selAgora;
static double selPos;
static int selVista = -1;   // stream whose length was already noted
// Checks only for films and series: a live channel may allow one connection.
static int selVigiando;
static int heldPick;        // the source playing was reached by holding OK (nextSourceByHold)
static void selConferir(const SelSourceOut *o) {
  const CatItem *c = cat_item(player_indice());
  if (c && (!strcmp(c->tipo, "channel") || !strcmp(c->tipo, "tv"))) return;
  sourcepick_check(o->check, o->nCheck);
  selVigiando = 1;
}

static void sourcepickStart(int remembered, int preferred) {
  char target[64];
  const CatItem *c = cat_item(player_indice());
  TitleWanted want = { 0 };
  alvoPlayer(target, sizeof target);
  if (c) {
    player_episodio_atual(&want.season, &want.episode);
    want.name = c->titulo;
    if (!strcmp(c->tipo, "movie")) { want.episode = 0; want.year = nv_ano_meta(c->meta); }
  }
  sourcepick_about(target, &want);
  sourcepick_begin(remembered, preferred);
  if (remembered >= 0 && !want.episode && c && fontepref_same_file(c->imdb, stream_item(remembered)))
    sourcepick_trust(remembered);
}

static void abrirFonteManualDireta(const Stream *s, int i) {
  novaGeracaoFonte(); limparFontePendente();
  aguardandoFonte = 0;

  limparFonteVOD();
  video_definir_dv(s->dolbyVision);
  video_definir_cabecalhos(s->cabecalhos);
  video_definir_mp4(stream_e_mp4(s));
  definirFonteVOD(s->url);
  // R5: from here on it follows the rules, going down from this one.
  printf("[fonte] hand pick: %d\n", i);
  fflush(stdout);
  sourcepickStart(-1, -1);
  sourcepick_manual(i);
  heldPick = 0;
  fonteVODAutomatica = 1;
  fonteVODDesde = inicio_carimbo(SDL_GetTicks());
  selPos = 0;
  selVista = -1;
  selAgora.nCheck = 0;
  sourcepick_decide(i, (int)player_duracao_catalogo(), &selAgora);
  selConferir(&selAgora);
}
// Open stream i where the playing one stands (switch or next after a failure).
static void abrirNaPosicao(int i, int parcial) {
  const Stream *s = stream_item(i);
  double pos = video_pos();
  if (!s || !s->url[0]) return;
  if (parcial || !(pos > 0.0 && isfinite(pos))) pos = selPos;   // dead pipeline, or a short clip
  if (pos > 0.0) player_definir_retomada_fonte(pos);
  player_voltar_a_esperar();
  stream_definir_atual(i);
  video_definir_dv(s->dolbyVision);
  video_definir_cabecalhos(s->cabecalhos);
  video_definir_mp4(stream_e_mp4(s));
  definirFonteVOD(s->url);
  fonteVODDesde = inicio_carimbo(SDL_GetTicks());
}

static void selSemOriginal(void) {
  player_erro_fonte_motivo(i18n("No stream with original language audio found"),
                           i18n("Volte à página do título e escolha uma fonte à mão."));
}

// The playing stream's place in the list, found by its link when the list was replaced. -1 = not there.
static int playingStream(void) {
  const char *url = video_url_atual();
  int at = stream_atual();
  for (int i = 0; url && *url && i < stream_n() && at < 0; i++)
    if (!strcmp(stream_item(i)->url, url)) { stream_definir_atual(i); at = i; }
  return at;
}

// OK held while playing (R25): on to the next best source, at the same place. It counts as a pick by hand: once it
// plays it is the one remembered for the title (rememberHeld).
static void nextSourceByHold(void) {
  SelSourceOut o;
  const Stream *s;
  char text[200], name[120];
  int at;
  if (!player_wants_next_source()) return;
  if (!player_aberto() || player_quer_sair() || aguardandoFonte != 0 || video_reconectando()) return;
  at = playingStream();
  if (at < 0) { player_toast(i18n("Nenhuma outra fonte para tentar"), 4000); return; }
  sourcepick_next(at, (int)player_duracao_catalogo(), &o);
  s = o.action == SEL_PLAY ? stream_item(o.index) : NULL;
  if (!s || !s->url[0]) {
    printf("[fonte] hold: no other source (%d in the list)\n", stream_n());
    fflush(stdout);
    player_toast(i18n("Nenhuma outra fonte para tentar"), 4000);
    return;
  }
  if (!memlog_pode_reabrir(memlog_livre_mb, aliviarMemoria)) { player_toast(i18n("Indisponível agora"), 3000); return; }
  printf("[fonte] hold: %d -> %d, level %d, file %s\n", at, o.index, o.level, s->arquivo);
  fflush(stdout);
  if (video_fonte_tocou() && video_pos() > 0.0) selPos = video_pos();
  sourcepick_left(at);
  abrirNaPosicao(o.index, 0);
  fonteVODAutomatica = 1;
  fonteManualDesde = 0;
  heldPick = 1;
  selVista = -1;
  selAgora = o;
  sourcepick_applied(&o);
  selConferir(&o);
  // the label may span lines ("Add-on\n1080p"): one line here
  snprintf(name, sizeof name, "%s", s->rotulo[0] ? s->rotulo : s->provedor);
  { size_t n = strlen(name);
    if (n == sizeof name - 1) {   // cut: drop the last character, which may be half of one
      while (n > 1 && ((unsigned char)name[n - 1] & 0xC0) == 0x80) n--;
      name[n - 1] = 0;
    } }
  for (char *p = name; *p; p++) if (*p == '\n' || *p == '\r') *p = ' ';
  snprintf(text, sizeof text, i18n("Próxima fonte: %s"), name);
  player_toast_ex(text, 5000, "pl_layers", 0);
}
static void rememberHeld(void) {
  char base[24];
  const Stream *s = stream_item(stream_atual());
  if (!player_aberto() || player_quer_sair()) { heldPick = 0; return; }
  if (!heldPick || !s || aguardandoFonte != 0 || !video_fonte_tocou() || !video_pronto() || video_falhou() ||
      SDL_GetTicks() - fonteVODDesde < 20000u) return;   // long enough to see that it is the right film
  heldPick = 0;
  idBaseDoTitulo(base, sizeof base);
  if (base[0]) fontepref_guardar(base, s);
}

// Every frame while playing: tell the source selector what happened and do what it says.
static void vigiarSelecao(void) {
  int atual = stream_atual(), falhou = 0, motivo = 0, parcial = 0;
  static double vistaDur, seenRuntime;
  SelSourceOut o;
  if (!player_aberto() || player_quer_sair()) {
    if (selVigiando) sourcepick_stop();
    selVigiando = 0;
    return;
  }
  if (atual < 0 && fonteVODAutomatica && fonteVODDesde) atual = playingStream();
  if (!fonteVODAutomatica || !player_aberto() || player_quer_sair() || aguardandoFonte != 0 ||
      !fonteVODDesde || atual < 0) return;
  // The same source is being reloaded after a network drop (video_reconexao.h).
  if (video_reconectando()) return;
  if (video_falhou() || player_fonte_falhou()) {
    fontesonda_recusa(video_url_atual(), video_erro_texto(), 0);
    motivo = 1;
    sondarAposRecusa();
  } else if (aberturaVencida(SDL_GetTicks() - fonteVODDesde)) motivo = 2;
  else if (video_bufferando_ms() > VOD_FONTE_BUFFER_MS) motivo = 3;
  falhou = motivo != 0;
  if (!falhou && video_fonte_tocou()) {
    double pos = video_pos(), dur = video_duracao(), esperada = player_duracao_catalogo();
    // once per stream, length (0 = a live stream) and running time (it can arrive after the video)
    if (selVista != atual || vistaDur != dur || seenRuntime != esperada) {
      selVista = atual;
      vistaDur = dur;
      seenRuntime = esperada;
      if (dur > 0.0) sourcepick_duration(atual, (long)(dur * 1000.0));
      parcial = dur > 0.0 && esperada > 0 && dur < esperada / 3;   // R3: partial video
      falhou = parcial;
      if (parcial) { printf("[fonte] stream %d is %.0f s long, the title %.0f s: not this one\n", atual, dur, esperada); fflush(stdout); }
      if (!parcial) sourcepick_playing(atual);   // a partial video never counted as played
    }
    if (!parcial && pos > 0.0 && dur > 0.0) selPos = pos;
  } else if (falhou) {
    // #415 (LG G4): reopening at once with little memory got the app closed.
    if (motivo == 1 && !memlog_pode_reabrir(memlog_livre_mb, aliviarMemoria)) {
      printf("[mem] fonte falhou com %ld MB livres: sem nova tentativa\n", memlog_livre_mb());
      fflush(stdout);
      fonteVODAutomatica = 0;
      player_erro_fonte();
      return;
    }
    if (!video_fonte_tocou()) marcarFonteMorta(atual);
    sourcepick_failed(atual);
  }
  if (!falhou && !sourcepick_changed()) return;
  sourcepick_decide(atual, (int)player_duracao_catalogo(), &o);
  selAgora = o;
  if (o.action == SEL_RETRY) {
    abrirNaPosicao(o.index, parcial);
  } else if ((o.action == SEL_PLAY || o.action == SEL_SWITCH) && o.index >= 0 && o.index != atual) {
    printf("[fonte] selector: %d -> %d, level %d%s\n", atual, o.index, o.level,
           falhou ? " (failed)" : "");
    fflush(stdout);
    abrirNaPosicao(o.index, parcial);
    player_toast(falhou ? i18n("Fonte falhou, tentando a próxima") : i18n("Fonte trocada"), 4000);
  } else if (o.action == SEL_GIVE_UP && falhou) {
    fonteVODAutomatica = 0;
    player_erro_fonte();
  } else if (o.action == SEL_NO_ORIGINAL) {
    fonteVODAutomatica = 0;
    video_parar();
    selSemOriginal();
  }
  sourcepick_applied(&o);
  selConferir(&o);
}

// R6: the selector needs the original language; wait for it, up to 10 s.
static int originalPendente(void) {
  const CatItem *c = cat_item(player_indice());
  char lang[8];
  int estado;
  if (!c || !c->imdb[0] || player_aberto_ha_ms() >= 10000u) return 0;
  estado = idiomaorig_de(c->imdb, !strcmp(c->tipo, "series"), desc_chave_tmdb_reserva(), lang);
  return estado != IDIOMA_ACHADO && estado != IDIOMA_SEM;
}

// TOCAR UM CANAL, direto — o "OK assiste" do guia e o zap do CH+/-.
//
// O guia entrega um CatItem pronto (id completo do addon, tipo "channel"):
// canal que ja passou pelo catalogo ganha o indice dele, os demais entram por
// cat_acrescentar — o player le tudo de cat_item. Reusa o mesmo encerramento
// do episodio seguinte: o fluxo antigo para antes de o novo pedir fonte, e
// aguardandoFonte=1 manda a escolha para o seletor de fontes, como o
// Reproduzir do detalhe — sem folha de fontes no meio, que para um canal ao
// vivo so atrapalharia o zapear.
// UM TITULO, UM LUGAR (cwretido.h). Quem segura o titulo que acabou de sair
// do player: o cartao da ilha (relogio ligado) ou a faixa "Retomar agora"
// (desligado). Uma comparacao de string por quadro. O titulo SOLTO (cartao
// dispensado, vencido, trocado por outro titulo, relogio trocado) volta a
// valer em "Continuar assistindo" e vai para a FRENTE dela, no mesmo quadro e
// sem rede (cwfrente.h) — a home so remonta a fileira, sem refazer o resto.
static void cwRetidoSincronizar(void) {
  char antes[64];
  cw_retido_tambem_definir(ajustes_cw_retido_tambem());
  snprintf(antes, sizeof antes, "%s", cw_retido());
  if (!cw_retido_definir(cw_retido_escolher(ajustes_relogio_ligado(), ilhacart_vivo_imdb(),
                                            home_retomar_imdb())))
    return;
  if (antes[0] && !cw_retido_exclui(antes)) {
    int i = cat_indice_por_imdb(antes);
    if (i >= 0) desc_continuar_otimista(i);
  }
}


// A home carregou? Sem arte no pacote ela nao carrega, e ate agora isso
// DERRUBAVA o app: app_iniciar devolvia 0 e o main saia com codigo 1. Num
// pacote de dono isso nunca acontecia porque a arte ia junto; num pacote
// distribuivel, que nao pode levar arte nem credencial de ninguem, esse era o
// comportamento da PRIMEIRA execucao de todo mundo — o app abria e fechava,
// antes mesmo da tela de login.
static int homePronta;

static void trocarSalvosDePerfil(void) {
  int i, n = salvos_n();
  char (*antes)[24] = n > 0 ? malloc(sizeof *antes * (size_t)n) : NULL;
  for (i = 0; antes && i < n; i++)
    snprintf(antes[i], sizeof antes[i], "%s", salvos_item(i)->id);
  salvos_perfil(perfis_ativo());
  for (i = 0; antes && i < n; i++)
    if (!salvos_tem(antes[i])) cat_definir_na_lista_imdb(antes[i], 0);
  free(antes);
  salvos_aplicar_catalogo();
}

// Cada "+"/tirar (salvos_definir, de qualquer tela) entra no jornal da conta e
// sai num fio. Sem conta, contapend nao registra nada.
static void salvoParaConta(const CatItem *ci, int salvo) {
  if (!ci || !sessao_logada()) return;
  if (contapend_lista(ci->imdb, ci->tipo, ci->titulo, ci->poster, salvo))
    contapend_chutar();
}

// Finish under the outgoing identity. Selection advances the session epoch
// immediately afterwards; old jobs may finish but cannot update the new UI.
static void perfilEncerrarSessao(void) {
  // End input capture before resetting the Home it belongs to. Hit targets
  // from the outgoing frame cannot activate under the destination profile.
  ponteiro_abrir_sessao();
  ctx_abrir_sessao();
  celb_fechar();
  if (player_aberto() || player_retido()) player_encerrar();
  player_descartar_retido();
  fontevolta_esquecer("nova sessao de perfil");
  trailer_fechar();
  novaGeracaoFonte();
  limparFontePendente();
  limparFonteVOD();
  aguardandoFonte = autoEsperaN = 0;
  fonteEscolhida = -1;
  abrirTeste[0] = 0;
  cwTocarT = cwTocarE = cwEspera = 0;
  cwEsperaDesde = 0;
  memset(&cwEsperaItem, 0, sizeof cwEsperaItem);
  prefFolhaN = -1;
  if (detail_aberto()) detail_fechar_seco();
  stream_definir_lista(NULL, 0);
  if (vertudo_aberta()) vertudo_fechar_seco();
  spot_fechar();
  spainel_fechar();
  central_fechar();
  ilha_modal_fechar(1);
  invalidarPerfil();
  ilhaacao_abrir_sessao();
  ilha_abrir_sessao();
}

static void perfilAbrirSessao(int antes) {
  uint64_t sessao = perfis_sessao_geracao();
  // All hooks reset live state or reload profile-owned files. They neither
  // reload artwork nor wait for the old profile's network requests.
  addons_abrir_sessao();
  col_esquecer_perfil();
  // #488: a troca espera o ciclo da conta antes de montar a Home nova.
  if (antes > 0 && antes != perfis_ativo()) desc_esperar_conta();
  sync_abrir_sessao(antes);
  cat_cache_substituido();
  cat_ler_cache(perfilDirArte);
  ajustes_provedores_abrir_sessao();
  trocarSalvosDePerfil();
  lst_abrir_sessao();
  avisos_abrir_sessao();
  home_abrir_sessao();
  menu_definir_destino(MENU_INICIO);
  saiuPorEsquerda = 0;
  ilhasinais_perfil_trocado();
  perfilSessaoAplicada = sessao;
}

int app_iniciar(const char *dirArte) {
  // #415: MemAvailable abaixo do piso -> despeja texturas, mkvass, texto,
  // libass e heap; sem isto o aviso so rodava malloc_trim.
  memlog_quando_aviso(aliviarMemoria);
  legenda2_vincular_atraso(ajustes_leg2_atraso(), ajustes_leg2_definir_atraso);
  // A faixa de audio escolhida a mao fica gravada por perfil (audiomemoria.h).
  audioesc_definir_memoria(audiomem_ler, audiomem_gravar);
  perfis_ao_abrir_sessao(perfilEncerrarSessao);
  cat_cache_perfis(1);
  snprintf(perfilDirArte, sizeof perfilDirArte, "%s", dirArte ? dirArte : "");
#if defined(NV_LINUX_DESKTOP) || defined(NV_WINDOWS)
  const char *preview = getenv("NUVIO_UI_PREVIEW");
  uiPreview = preview && !strcmp(preview, "1");
#endif
  arranque_etapa("app_iniciar/ajustes_recursos");
  ajustes_recursos(dirArte);
  arranque_etapa("app_iniciar/login_recursos");
  login_recursos(dirArte);
  arranque_etapa("app_iniciar/stream_fit_fonte_metadados");
  stream_fit_fonte_metadados(fitRuntimeMeta);
  arranque_etapa("app_iniciar/home_iniciar");
  homePronta = home_iniciar(dirArte);
  if (!homePronta)
    printf("[app] sem arte no pacote: a home so aparece depois do primeiro sync\n");
  arranque_etapa("app_iniciar/menu_iniciar");
  menu_iniciar();
  // ANTES do primeiro sync e da primeira descoberta: salvos_aplicar_catalogo
  // marca `naLista` no catalogo do cache, entao o painel e a Biblioteca ja
  // abrem certos no primeiro quadro. Ler depois faria a lista local piscar.
  // A LISTA E DO PERFIL (salvos-p<N>.txt); perfis_carregar_ativo ja rodou.
  salvos_perfil(perfis_ativo());
  arranque_etapa("app_iniciar/salvos_iniciar");
  salvos_iniciar();
  // O JORNAL DA CONTA (contapend.h): todo "+"/tirar vira entrada por perfil, e
  // o pull da biblioteca e dos vistos respeita o que a pessoa mudou aqui.
  salvos_ao_definir(salvoParaConta);
  contalib_filtros(contapend_lista_oculta, contapend_visto_oculto);
  // DESMARCAR GANHA (vistonao.h): o que a pessoa desmarcou nesta TV fica
  // guardado por perfil e barra o "visto" de qualquer fonte (Trakt, conta,
  // jornal) que nao seja mais novo que o gesto. Antes da primeira leitura.
  vistoep_lapides(vistonao_barra, vistonao_gesto);
  // E o "a seguir" do Continuar assistindo recua para o primeiro desmarcado.
  desc_lapides_primeira(vistonao_primeira);
  // AS LISTAS FIXADAS, PELO MESMO MOTIVO E ANTES DA PRIMEIRA HOME. Uma lista do
  // Trakt que a Biblioteca levou para a Home so vira fileira quando lst_iniciar
  // reinjeta a pasta dela em colecoes.c; chamando isto so ao ABRIR a Biblioteca,
  // a fileira sumiria da home a cada reinicio ate a pessoa passar por la.
  arranque_etapa("app_iniciar/lst_iniciar");
  lst_iniciar();
  // A FONTE LEMBRADA, do mesmo jeito e pelo mesmo motivo: ela e lida antes do
  // primeiro Reproduzir, que pode acontecer segundos depois do arranque quando
  // a pessoa abre direto no "Continuar assistindo".
  arranque_etapa("app_iniciar/ondever_iniciar");
  ondever_iniciar();
  arranque_etapa("app_iniciar/fontepref_iniciar");
  fontepref_iniciar();
  dados_apagar("fontevolta.txt");   // saved links of the removed "reuse last link"
  fontesmortas_iniciar();
  arranque_etapa("app_iniciar/addonstats_ler");
  addonstats_ler();   // #202: latencia de cada add-on NESTA TV (addonstats.h)
  { char arq[600];   // as respostas do idioma original ficam no aparelho: a segunda vez e instantanea
    // -2: o idioma-original.txt da 2.0.22 tem respostas sem TMDB (Poderoso Chefao -> it); vale refazer uma vez.
    idiomaorig_iniciar(dados_caminho(arq, sizeof arq, "idioma-original-2.txt") ? arq : ""); }
  // MESMA RAZAO, OUTRA LISTA: o cache de recomendacoes guarda titulo e poster,
  arranque_etapa("app_iniciar/ilhasinais_iniciar");
  ilhasinais_iniciar();  // a saude da rede passa a ouvir os pedidos (ilha, 02/10)
  // Sem conta, o app abre no login. Com sessao gravada ele nem passa por ela —
  // pedir o codigo de novo a cada arranque seria o mesmo que nao ter gravado.
#if defined(NV_LINUX_DESKTOP) || defined(NV_WINDOWS)
  if (uiPreview) {
    tela = TELA_HOME;
    printf("[linux] UI preview: no account sync\n");
  } else
#endif
  if (sessao_logada()) {
    tela = TELA_HOME;
    // Com sessao gravada o ciclo comeca no arranque: e ele que traz os addons
    // e o Trakt da pessoa, sem os quais a home mostra so o que veio no pacote.
    perfilAntes = perfis_ativo();
    perfilAbrirSessao(perfilAntes);
    arranque_etapa("app_iniciar/sync_iniciar");
    sync_iniciar();
    // A ESCOLHA DE PERFIL ABRE AQUI, e nao daqui a alguns segundos.
    //
    // Ela ja aparecia em conta com mais de um perfil, mas so quando o sync
    // respondia: a home aparecia primeiro e era COBERTA depois — o pior dos
    // dois mundos, porque a pessoa via a lista de outro perfil por um instante.
    // Com o cache de perfis lido em perfis_carregar_ativo() a pergunta ja pode
    // ser feita no primeiro quadro.
    //
    // Isto NAO custa nada ao arranque medido: home_iniciar() ali em cima ja
    // montou a home do cache ("catalogo do cache na tela", 844 ms na TV) antes
    // desta linha, e o laco de atualizacao continua alimentando a home por tras
    // da tela de escolha. A tela e uma CAMADA na frente de uma home pronta, nao
    // uma etapa antes dela.
    if (perfis_precisa_escolher()) {
      tela = TELA_ESCOLHA_PERFIL;
      perfilAntes = perfis_ativo();
      arranque_etapa("app_iniciar/perfilsel_iniciar");
      perfilsel_iniciar();
    } else {
      // NO CHOOSER = THE CHOICE IS ALREADY MADE (#228). A restored session
      // with one profile never passed through perfilsel, so its `concluido`
      // stayed 0 for the whole session, and home_trailer_passo (which requires
      // perfilsel_concluido) logged "autoplay gate=top-overlay" forever: the
      // hero and focused-poster trailers never started, while the title page
      // (no such guard) played. Registros 23154 (Q80A) and 41271 (S90C): one
      // profile, gate stuck on top-overlay. If the sync later finds a second
      // profile, the chooser opens via perfilsel_iniciar, which resets this.
      arranque_etapa("app_iniciar/perfilsel_continuar_ativo");
      perfilsel_continuar_ativo();
    }
  } else {
    tela = TELA_LOGIN;
    arranque_etapa("app_iniciar/login_iniciar");
    login_iniciar();
  }
  arranque_etapa("app_iniciar/fim");
  return 1;
}

// SEARCH FROM ANY SCREEN: CH-, yellow (or F5) and the voice key (F6) open the Search tab. Not over the player, nor
// over the Saved panel or the long-press menu.
static int searchKey(const SDL_Event *e) {
  SDL_Keycode k;
  if (e->type != SDL_KEYDOWN) return 0;
  k = e->key.keysym.sym;
  return k == SPOT_TECLA_VOZ || k == SPOT_TECLA_ABRIR || e->key.keysym.scancode == NV_SCANCODE_YELLOW ||
         e->key.keysym.scancode == NV_SCANCODE_CH_DOWN;
}
static int searchAllowed(void) {
  return tela != TELA_LOGIN && tela != TELA_ESCOLHA_PERFIL && !player_aberto() && !spainel_aberto() && !ctx_aberto();
}
static void openSearch(void) {
  if (menu_aberto()) menu_fechar();
  if (detail_aberto()) detail_fechar_seco();
  if (vertudo_aberta()) vertudo_fechar_seco();
  trocarTela(TELA_BUSCA);
  menu_definir_destino(MENU_BUSCAR);
}
// LINK EXTERNO (deeplink.h, docs/deeplink.md): o titulo/busca/reproducao que
// outro app, o launcher ou o adb pediu. Fora do player e do detalhe de antes,
// como um clique num resultado da Busca. Titulo fora do catalogo so abre (a descoberta o
// busca num fio); o episodio pedido so toca se ele ja esta no catalogo.
static void deeplinkAbrir(const DeepLink *d) {
  int k = -1, i;
  // Invalidate outgoing source work before a new title can request Play.
  novaGeracaoFonte();
  limparFontePendente();
  limparFonteVOD();
  aguardandoFonte = autoEsperaN = 0;
  fonteEscolhida = -1;
  if (player_aberto() || player_retido()) player_encerrar();
  if (detail_aberto()) detail_fechar_seco();
  if (spainel_aberto()) spainel_fechar();
  if (d->tipo == DL_BUSCA) {
    trocarTela(TELA_BUSCA); menu_definir_destino(MENU_BUSCAR);
    busca_definir_consulta(d->consulta);
    return;
  }
  if (d->imdb[0]) k = cat_indice_por_imdb(d->imdb);
  else for (i = 0; i < cat_n() && k < 0; i++) {
    const CatItem *ci = cat_item(i);
    if (ci && ci->tmdb == d->tmdb && !strcmp(ci->tipo, d->serie ? "series" : "movie")) k = i;
  }
  cwTocarT = cwTocarE = 0; cwEspera = 0;
  if (k >= 0) {
    if (d->tipo == DL_TOCAR && d->episodio > 0) { cwTocarT = d->temporada; cwTocarE = d->episodio; }
    abrirPorIndice(k);
    if (d->tipo == DL_TOCAR && detail_aberto()) detail_pedir_reproduzir();
  } else if (d->imdb[0]) desc_pedir_titulo(d->imdb);
  else desc_pedir_titulo_tmdb(d->tmdb, d->serie ? "tv" : "movie");
}

// Pessoa do TMDB esperando a pagina do titulo dela chegar (ver SPOT_PESSOA).
// Vale SPOT_PESSOA_PRAZO_MS: um titulo que chegue depois disso e outro pedido.
#define SPOT_PESSOA_PRAZO_MS 20000u
static SpotPedido spotPessoaDepois;
static Uint32 spotPessoaDesde;
// Abre a filmografia da pessoa da Busca (busca_pediu_pessoa).
static void abrirPessoa(const SpotPedido *pp) {
  SpotPedido p = *pp;
  // A pagina do titulo de onde a pessoa veio, com a filmografia por cima.
  if (p.indice >= 0) {
    abrirPorIndice(p.indice);
    detail_mostrar_pessoa(p.tmdb, p.nome, p.arte);
    detail_pessoa_de_fora();
    return;
  }
  // Pessoa do TMDB (spotpessoa.h): a filmografia mora na pagina de um
  // titulo, entao abre a do primeiro titulo pelo qual ela e conhecida.
  // No catalogo ja abre agora; fora dele a descoberta busca o meta e
  // trocaDeTituloSeSolicitada mostra a pessoa quando a pagina abrir.
  { int i, idx = -1;
    for (i = 0; i < cat_n() && idx < 0; i++) {
      const CatItem *ci = cat_item(i);
      if (ci && ci->tmdb == p.tituloTmdb && strcmp(ci->tipo, "channel")) idx = i;
    }
    if (idx >= 0) { abrirPorIndice(idx); detail_mostrar_pessoa(p.tmdb, p.nome, p.arte); detail_pessoa_de_fora(); }
    else if (p.tituloTmdb > 0) {
      spotPessoaDepois = p;
      spotPessoaDesde = SDL_GetTicks();
      desc_pedir_titulo_tmdb(p.tituloTmdb, p.tituloTipo);
    } }
}
// What was chosen in the Settings search or the guide search, its box already closed.
static void spotAtender(void) {
  SpotPedido p;
  if (!spot_pediu(&p)) return;
  switch (p.tipo) {
    case SPOT_GUIA:
      if (tela != TELA_AJUSTES) { ajustes_abrir_no_guia(); trocarTela(TELA_AJUSTES); menu_definir_destino(MENU_AJUSTES); }
      ajustes_guia_ir(p.indice);
      break;
    case SPOT_AJUSTE:
      detail_fechar();
      ajustes_abrir_opcao(p.indice);
      if (tela == TELA_AJUSTES) ajustes_iniciar();
      else trocarTela(TELA_AJUSTES);
      menu_definir_destino(MENU_AJUSTES);
      break;
    default: break;
  }
  printf("[spotlight] escolheu tipo=%d\n", p.tipo);
  fflush(stdout);
}

int app_no_login(void) { return tela == TELA_LOGIN; }

int app_na_home(void) {
  return tela == TELA_HOME && homePronta && !player_aberto() && !detail_aberto() &&
         !dicascontrole_ocupado();
}

// ONDE A AZUL/CH+ ABRE O PAINEL DE SALVOS/AVISOS (dono, 04/10: "tem que dar
// para abrir as notificacoes e a sidebar social da parte de titulos tambem e em
// outros lugares"). Antes so na Home. Agora tambem na pagina do titulo (e a
// ficha da pessoa, que vive nela), "Ver tudo"/colecao e nas telas de menu
// (Explorar, Busca, Biblioteca, Perfil, Social, Add-ons, Plugins, Agenda).
// Nunca sobre o player, o guia, Ajustes ou diagnosticos, e nunca com uma
// folha/menu do cartaz por cima: elas tem a tecla. A tecla "S" de teclado de
// Mac nao vale com um campo de texto ativo (e a letra, nao a AZUL).
static int azulPodeAbrirSalvos(const SDL_Event *e) {
  if (player_aberto() || menu_aberto() || ctx_aberto() ||
      faixas_aberta() || episodios_aberto() || stream_folha_aberta())
    return 0;
  // So no teclado de verdade (Mac/desktop). No Android a AZUL, o CH+ e o
  // MENU/BOOKMARK CHEGAM como "s" (NuvioActivity/main.c) e o SDL pode deixar o
  // text input ligado: a regra recusava o atalho e o CH+ parou de abrir a ilha.
  if (e->key.keysym.sym == SDLK_s && e->key.keysym.scancode != NV_SCANCODE_BLUE &&
      SDL_IsTextInputActive()) return 0;
  switch (tela) {
    case TELA_HOME: case TELA_EXPLORAR: case TELA_BUSCA:
    case TELA_ADDONS: return 1;
    default: return 0;
  }
}

// Abre/fecha o painel de Salvos+Avisos pelo caminho da AZUL. `comModal` 0 e o
// "Cima na pagina do titulo": abre direto, sem o modal de cartao da ilha.
static void alternarSalvos(int comModal) {
  static Uint32 ultimoToque;
  Uint32 agoraTecla = SDL_GetTicks();
  float ix, iy, iw, ih;
  if (agoraTecla - ultimoToque < 400) return;   // repeticao do firmware
  ultimoToque = agoraTecla;
  if (spainel_aberto()) spainel_fechar();
  else if (comModal && (ilha_cartao_na_tela() || ilha_atividade_expansivel()) && ilha_modal_abrir()) {}
  else if (ajustes_relogio_ligado() && ilha_rect(&ix, &iy, &iw, &ih)) spainel_abrir_de(ix, iy, iw, ih);
  else spainel_abrir();
}
// SMOOTHNESS TEST (bench.c): what CH+ does on the Home: the pill's card grows into its modal, or the Saved panel
// grows from the pill; a second call closes the panel.
void app_bench_ch_mais(void) { alternarSalvos(1); }

// O circular "Explorar" da pagina do titulo: a pagina fecha e a toca do coelho
// comeca nele. Voltar no primeiro degrau da toca pede a pagina de volta
// (explorar_pediu_abrir), com a grade de climas por baixo.
static void abrirExplorarNoTitulo(void) {
  MapaObra o;
  if (!mapa_obra_do_catalogo(detail_indice(), &o)) return;
  detail_fechar_seco();
  trocarTela(TELA_EXPLORAR);
  menu_definir_destino(MENU_EXPLORAR);
  explorar_abrir_titulo(&o);
}

// Foco por controle na ilha: cada pagina pede somente ao ultrapassar seu
// proprio topo. A geometria do ultimo desenho nao decide quem possui a tecla.
static int relogioCabe(void);
// Trailer da home tocando: barra lateral e relogio somem (dono, 18/12); a barra
// volta se a pessoa a abrir.
static int trailerEscondeBarras(void) {
  return tela == TELA_HOME && !detail_aberto() && !menu_aberto() && trailer_tocando();
}

static int relogioCamadaAberta(void);
static struct {
  int ativo, okArmado, detalhe, colecao, mobile;
  SDL_Keycode devolverTecla;
  Tela tela;
  NvPerfilSessao sessao;
  char imdb[160], tipo[32];
} relogioFoco;

static int relogioFocoMobile(void) {
  return 0;
}
static int relogioFocoPermitido(void) {
  if (!ajustes_relogio_ligado() || !relogioCabe() ||
      !login_concluido() || !perfilsel_concluido() ||
      tela == TELA_LOGIN || tela == TELA_ESCOLHA_PERFIL ||
      player_aberto() || menu_aberto() ||
      spainel_aberto() || central_aberta() || ilha_modal_aberto() ||
      registro_aberto() ||
      spot_aberto() || teclado_aberto() || celb_aberto() || avisos_aberto() ||
      ctx_aberto() || faixas_aberta() || episodios_aberto() ||
      stream_folha_aberta() || relogioCamadaAberta()) return 0;
  if (detail_aberto()) return detail_relogio_navegavel();
  if (tela == TELA_AJUSTES) return ajustes_relogio_navegavel();
  if (tela == TELA_BUSCA) return busca_relogio_navegavel();
  return 1;
}
static void relogioFocoLimpar(void) {
  relogioFoco.ativo = 0;
  ilha_relogio_focar(0);
  // Um OK ja pressionado continua nosso ate soltar, mesmo se outra camada
  // aparecer: a soltura nao pode confirmar uma escolha nessa nova camada.
}
static int relogioFocoMesmoContexto(void) {
  const CatItem *c = detail_aberto() ? cat_item(detail_indice()) : NULL;
  return relogioFoco.tela == tela &&
      relogioFoco.sessao == nv_perfil_sessao_ler() &&
      relogioFoco.detalhe == detail_aberto() &&
      relogioFoco.colecao == vertudo_aberta() &&
      relogioFoco.mobile == relogioFocoMobile() &&
      !strcmp(relogioFoco.imdb, c ? c->imdb : "") &&
      !strcmp(relogioFoco.tipo, c ? c->tipo : "");
}
static void relogioFocoValidar(void) {
  if (relogioFoco.ativo && (!relogioFocoMesmoContexto() || !relogioFocoPermitido()))
    relogioFocoLimpar();
}
static int relogioFocoPedir(int pedido) {
  const CatItem *c;
  if (!pedido || !relogioFocoPermitido()) return 0;
  c = detail_aberto() ? cat_item(detail_indice()) : NULL;
  relogioFoco.ativo = 1;
  relogioFoco.tela = tela;
  relogioFoco.sessao = nv_perfil_sessao_ler();
  relogioFoco.detalhe = detail_aberto();
  relogioFoco.colecao = vertudo_aberta();
  relogioFoco.mobile = relogioFocoMobile();
  snprintf(relogioFoco.imdb, sizeof relogioFoco.imdb, "%s", c ? c->imdb : "");
  snprintf(relogioFoco.tipo, sizeof relogioFoco.tipo, "%s", c ? c->tipo : "");
  ilha_relogio_focar(1);
  return 1;
}
static void relogioFocoAcionar(void) {
  SDL_Event atalho;
  SDL_zero(atalho);
  atalho.type = SDL_KEYDOWN;
  atalho.key.keysym.sym = SDLK_s;
  atalho.key.keysym.scancode = NV_SCANCODE_BLUE;
  // O mesmo toque curto de CH+/AZUL: aviso/enquete tem prioridade sobre o
  // cartao de atividade, que por sua vez tem prioridade sobre Salvos.
  if (!ilha_evento(&atalho) && !avisos_evento(&atalho)) alternarSalvos(1);
}
static int relogioFocoEvento(const SDL_Event *e) {
  SDL_Keycode k;
  int ok;
  relogioFocoValidar();
  if ((e->type == SDL_WINDOWEVENT &&
       (e->window.event == SDL_WINDOWEVENT_FOCUS_LOST || e->window.event == SDL_WINDOWEVENT_HIDDEN)) ||
      e->type == SDL_APP_WILLENTERBACKGROUND) {
    relogioFoco.devolverTecla = 0;
    relogioFocoLimpar();
    return 1;
  }
  if (e->type == SDL_MOUSEBUTTONDOWN || e->type == SDL_MOUSEWHEEL ||
      e->type == SDL_FINGERDOWN) {
    relogioFocoLimpar();
    return 0;
  }
  if (e->type != SDL_KEYDOWN && e->type != SDL_KEYUP) return 0;
  k = e->key.keysym.sym;
  if (e->key.keysym.scancode == NV_SCANCODE_BACK || k == SDLK_DELETE ||
      k == SDLK_AC_BACK || k == SDLK_BACKSPACE) k = SDLK_ESCAPE;
  ok = k == SDLK_RETURN || k == SDLK_KP_ENTER || k == SDLK_SPACE;
  if (ok && relogioFoco.okArmado) {
    if (e->type == SDL_KEYUP && k == relogioFoco.okArmado) {
      int acionar = relogioFoco.ativo && relogioFocoPermitido();
      relogioFoco.okArmado = 0;
      relogioFocoLimpar();
      if (acionar) relogioFocoAcionar();
    }
    return 1;
  }
  if (k == relogioFoco.devolverTecla && relogioFoco.devolverTecla) {
    if (e->type == SDL_KEYUP) relogioFoco.devolverTecla = 0;
    return 1;
  }
  if (!relogioFoco.ativo) return 0;
  if (ok) {
    if (e->type == SDL_KEYDOWN && !e->key.repeat) relogioFoco.okArmado = k;
    return 1;
  }
  if (k == SDLK_UP) return 1;
  if (k == SDLK_DOWN || k == SDLK_LEFT || k == SDLK_RIGHT ||
      k == SDLK_ESCAPE || k == SDLK_AC_BACK || k == SDLK_BACKSPACE) {
    if (e->type == SDL_KEYDOWN) {
      relogioFoco.devolverTecla = k;
      relogioFocoLimpar();
    }
    return 1;
  }
  relogioFocoLimpar();
  return 0; // Os atalhos existentes continuam com seus donos.
}
static int relogioPedidoPagina(void) {
  switch (tela) {
    case TELA_EXPLORAR: return explorar_pediu_relogio();
    case TELA_BUSCA: return busca_pediu_relogio();
    case TELA_ADDONS: return addonsui_pediu_relogio();
    case TELA_AJUSTES: return ajustes_pediu_relogio();
    case TELA_HOME: return home_pediu_relogio();
    default: return 0;
  }
}

void app_evento(const SDL_Event *e) {
  static int backRetido;
  static Uint32 backUltimo;
  // Guard before any sheet/panel consumes Back. Flagged repeats are always held;
  // only a non-repeat after 1.5 s of silence recovers from a lost keyup.
  if ((e->type == SDL_KEYDOWN || e->type == SDL_KEYUP) && nv_tecla_voltar(e)) {
    Uint32 agora = SDL_GetTicks();
    if (e->type == SDL_KEYUP || !player_aberto()) backRetido = 0;
    else {
      int retido = e->key.repeat || (backRetido && agora - backUltimo < 1500u);
      backRetido = 1;
      backUltimo = agora;
      if (retido) return;
    }
  }
  // Measurement anchors: only with perf enabled and an authenticated profile.
  // D-pad scrolling still follows the real screen handlers.
  if (perftv_enabled && e->type == SDL_KEYDOWN && !e->key.repeat &&
      login_concluido() && perfilsel_concluido()) {
    SDL_Keycode k = e->key.keysym.sym;
    if (k == SDLK_F1 && !player_aberto()) {
      menu_fechar(); ctx_abrir_sessao();
      detail_fechar_seco(); vertudo_fechar_seco();
      trocarTela(TELA_HOME); home_ir_topo(); return;
    }
    if (k == SDLK_F2 && !player_aberto()) {
      detail_fechar_seco(); vertudo_perf_cycle(); return;
    }
    if (k == SDLK_F3 && !player_aberto() && detail_aberto()) {
      // Waiting overlay only: never selects a source or starts playback.
      int i = detail_indice();
      if (i >= 0) { player_abrir(i, NULL); trocarTela(TELA_PLAYER); }
      return;
    }
    if (k == SDLK_F4 && app_na_home()) { home_perf_style_menu(); return; }
    if (k == SDLK_F11 && !player_aberto()) {
      menu_fechar(); detail_fechar_seco(); vertudo_fechar_seco();
      trocarTela(TELA_AJUSTES); return;
    }
  }
  if (e->type == SDL_QUIT) { retomamorna_cancelar(); sair = 1; return; }
  if (dicascontrole_ocupado()) { dicascontrole_evento(e); return; }
  ilhacart_validar_identidade();
  // Qualquer gesto da pessoa: a atividade ao vivo da ilha conta 30 min daqui.
  if (e->type == SDL_KEYDOWN || e->type == SDL_MOUSEBUTTONDOWN || e->type == SDL_MOUSEWHEEL)
    ilhacart_tecla(SDL_GetTicks());
  if (relogioFocoEvento(e)) return;

  // O PAINEL DE LOG VEM ANTES DE TUDO, inclusive do login.
  //
  // Ele e uma ferramenta de diagnostico, e o momento em que mais se precisa
  // dela e justamente aquele em que o app esta preso numa tela — o travamento
  // que motivou o painel DOM do Tizen aconteceu NO LOGIN. Roteado depois do
  // login, a tecla vermelha nao chegaria ali e o painel seria inutil onde ele
  // mais importa. Enquanto aberto ele engole todo o teclado, incluindo o KEYUP
  // do toque que o abriu ou fechou (ver a nota da armadilha em registro.c).
  if (registro_evento(e)) return;
  if (atualizacao_aberta()) { atualizacao_evento(e); return; }
  // The size guide takes every key, so nothing under it acts.
  if (bibclean_open_now()) { bibclean_event(e); return; }
  if (sizeguide_open_now()) { sizeguide_event(e); return; }
  if (layoutguide_open_now()) { layoutguide_event(e); return; }
  // O painel de envio do registro (Ajustes > Enviar registro, ou o "Enviar
  // agora" do painel): modal, come o teclado enquanto aberto.
  // A CENTRAL DE CONTROLE (central.h, CH+ segurado) e uma camada: aberta, come
  // o teclado todo, por cima do player, das folhas e das ilhas.
  if (central_aberta()) { central_evento(e); return; }
  // Statistics owns input while focused. UP enters a pinned panel; Back/DOWN
  // return to the player. OK resizes, LEFT/RIGHT move it, UP unpins.
  // Com uma folha/aviso/overlay de pe ou foco no player que usa CIMA (barra,
  // "Pular abertura"), so o painel ABERTO come o teclado: o CIMA que o
  // focaria fica de quem esta na frente (a folha mora mais abaixo nesta fila).
  // O MODAL DA ILHA (ilha.h) e uma camada: aberto, come o teclado todo.
  if (ilha_evento(e)) return;
  // A CENTRAL DE AVISOS vem logo depois do painel de log: com o toast na tela
  // AZUL/CH+ abrem a lista, e com a lista aberta ela come o teclado. Fora
  // desses dois estados ela nao toca em nada (ver avisos.h).
  if (avisos_evento(e)) return;
  // O CARTAO DO CELULAR (celbotao.h), aberto de qualquer campo de texto: come
  // o teclado todo ate fechar.
  if (celb_evento(e)) return;

  // O login vem antes de tudo, inclusive do player: enquanto nao ha conta o
  // resto do app nao tem dado nenhum para operar. A escolha de perfil vem logo
  // depois, porque e ela que define para QUEM o resto do app vai sincronizar.
  if (tela == TELA_LOGIN)          { login_evento(e);     return; }
  if (tela == TELA_ESCOLHA_PERFIL) { perfilsel_evento(e); return; }

  // O SPOTLIGHT ABERTO e dono de todo o teclado: e uma caixa modal por cima da
  // tela, e o que ele escolhe so e feito depois de ele fechar.
  if (spot_aberto()) { spot_evento(e); spotAtender(); return; }

  // ALTERNA O PAINEL DE SALVOS, COM REPOUSO — e o repouso e o conserto.
  //
  // A TECLA AZUL MUDOU DE DONO. Ate esta versao ela abria o painel "Sua
  // atividade" (perfil_abrir_lateral), um resumo de minutos assistidos. Agora
  // abre "Salvos". A troca foi pedida assim: o atalho mais rapido do controle
  // deve responder "o que eu guardei para ver?", que leva a uma acao, e nao
  // "quantos minutos assisti?", que e relatorio — e relatorio ganhou tela
  // inteira (MENU_PERFIL abre TELA_PERFIL direto). Quem apertava a AZUL por
  // habito e avisado uma vez pelo explicador de salvosintro.c.
  //
  // `!e->key.repeat` sozinho nao segura uma tecla SEGURADA num controle de TV.
  // A bandeira `repeat` do SDL vale para a repeticao que o PROPRIO SDL gera a
  // partir de um teclado; o firmware da TV manda a tecla segurada como uma
  // sequencia de KEYDOWNs SEPARADOS, cada um com repeat=0. Este bloco entao
  // alternava abre/fecha/abre/fecha varias vezes por segundo, e o que a pessoa
  // ve e o painel do nome dela "aparecendo e sumindo rapido demais para
  // escolher alguma coisa" — o relato do issue #11.
  //
  // 400 ms: acima do intervalo de repeticao de qualquer controle e bem abaixo
  // de dois toques deliberados. Vale para os dois sentidos (abrir e fechar),
  // porque o defeito nao distingue: o segundo evento e que sobra.
  //
  // CH+ NA LG (dono, 07/10: "junta o CH+ e o AZUL"): nas outras plataformas o
  // CH+ chega aqui como AZUL/"s" (main.c, remapCanal) e o toque curto sempre
  // abriu este painel; segurado abre a central. Na LG o CH+ curto so valia com
  // um cartao na ilha — e a AZUL era a unica porta. Agora o CH+ curto e o
  // mesmo toque, e segurado segue para a central (central.h). Com canal na
  // tela (zap, PiP) ele nao chega aqui: azulPodeAbrirSalvos recusa.
  //
  // COM O RELOGIO NA TELA a mesma tecla passa pela ilha (ilha.h, pedido do
  // dono de 01/10): com um cartao na pilula (atividade ao vivo, estreia) ela
  // abre o MODAL — e ai o CH+ tambem, como no toast da central —; sem cartao
  // o painel NASCE da pilula (spainel_abrir_de) em vez de entrar pela borda.
  // Relogio desligado: o de sempre.
  if(e->type==SDL_KEYDOWN && !e->key.repeat &&
     (e->key.keysym.sym==SDLK_s || e->key.keysym.scancode==NV_SCANCODE_BLUE ||
      e->key.keysym.scancode==NV_SCANCODE_CH_UP || e->key.keysym.sym==SDLK_PAGEUP) &&
     azulPodeAbrirSalvos(e)) {
    alternarSalvos(1);
    return;
  }

  // A folha de fontes fica acima de tudo: ela e uma pergunta, e enquanto ela
  // esta em pe nada mais deve responder ao D-pad.
  if (faixas_pilula_tecla(e)) return;
  if (faixas_aberta()) { faixas_evento(e); return; }
  if (episodios_aberto()) { episodios_evento(e); return; }
  if (stream_folha_aberta()) { stream_folha_evento(e); return; }
  // A BARRA LATERAL VEM DE QUALQUER TELA (dono, 21/09/2026: "hoje ela so
  // funciona na home"), menos do guia e com o PiP aberto. Cada tela sai com
  // ESQUERDA quando nao ha mais para onde ir a esquerda; aqui, se a saida foi
  // por essa tecla, a home volta JA com a barra aberta em vez de exigir um
  // segundo ESQUERDA. `saiuPorEsquerda` e o que o bloco de sair le.
  if (e->type == SDL_KEYDOWN) {
    saiuPorEsquerda = (e->key.keysym.sym == SDLK_LEFT);
    saiuPorCima = (e->key.keysym.sym == SDLK_UP);
  }
  if (searchKey(e) && searchAllowed()) { openSearch(); return; }
  if (player_aberto()) { player_evento(e); return; }
  // A BARRA LATERAL POR CIMA DA PAGINA DO TITULO (dono, 03/10: "pode abrir por
  // cima"): ESQUERDA no comeco de uma fileira pede a barra e a pagina fica
  // viva embaixo. Aberta, a tecla e dela; recolhendo, ja volta para a pagina.
  // O PAINEL DE SALVOS/AVISOS POR CIMA DA PAGINA DO TITULO: aberto, a tecla e
  // dele; Voltar fecha e o foco da pagina fica onde estava (ela nao ve nada).
  if (detail_aberto() && spainel_aberto()) {
    if (ctx_aberto()) ctx_evento(e); else spainel_evento(e);
    return;
  }
  // O MENU DO CARTAZ ABERTO DE DENTRO DA PAGINA DO TITULO (segurar OK nas
  // Recomendacoes, na filmografia ou na lista da saga): modal, por cima dela.
  if (detail_aberto() && ctx_aberto()) { ctx_evento(e); return; }
  if (detail_aberto() && menu_aberto()) { menu_evento(e); return; }
  if (detail_aberto()) {
    detail_evento(e);
    // CIMA no alto da pagina (controle sem tecla colorida): o mesmo painel.
    relogioFocoPedir(detail_pediu_relogio());
    // No MESMO evento, como a home: diferido um quadro, as teclas seguintes
    // do controle ainda cairiam na pagina.
    if (detail_aberto() && detail_pediu_menu()) {
      menu_abrir_sobre(1);
      saiuPorEsquerda = saiuPorCima = 0;
    }
    if (detail_aberto() && detail_pediu_explorar()) abrirExplorarNoTitulo();
    return;
  }
  // O MENU DO CARTAZ ABERTO PELO PAINEL (segurar OK numa linha de Salvos)
  // fica por cima dele: com os dois no ar, a tecla e do menu.
  if (spainel_aberto()) {
    if (ctx_aberto()) ctx_evento(e); else spainel_evento(e);
    return;
  }
  if (menu_aberto())   { menu_evento(e);   return; }
  // "Ver tudo" fica ENTRE a home e o detalhe: ela cobre a home e o detalhe
  // cobre ela. Por isso vem depois do detalhe e antes do roteamento por tela.
  // O menu do cartaz fica ACIMA de tudo que a home mostra: ele e modal.
  if (ctx_aberto())     { ctx_evento(e);     return; }
  if (vertudo_aberta()) {
    vertudo_evento(e);
    relogioFocoPedir(vertudo_pediu_relogio());
    // ESQUERDA na coluna 0 de "Ver tudo"/colecao: a barra por cima dela.
    // Por cima: DIREITA/Voltar voltam para a lista, um destino a fecha.
    if (vertudo_aberta() && vertudo_pediu_menu()) {
      menu_abrir_sobre(0);
      saiuPorEsquerda = saiuPorCima = 0;
    }
    return;
  }

  switch (tela) {
    case TELA_EXPLORAR:   explorar_evento(e);   break;
    case TELA_BUSCA:      busca_evento(e);      break;
    case TELA_ADDONS:     addonsui_evento(e);   break;
    case TELA_AJUSTES:    ajustes_evento(e);    break;
    default:              home_evento(e);       break;
  }

  // Consome inclusive um pedido negado por teclado/modal: nunca o reproduz
  // depois que a camada fechar. A selecao da pagina permanece intacta.
  relogioFocoPedir(relogioPedidoPagina());

  // O menu abre AQUI, no mesmo evento que o pediu, e nao no proximo
  // app_atualizar. Diferido por um quadro, as teclas que vierem logo depois do
  // ESQUERDA — e num controle elas vem — sao entregues a tela de tras, que
  // ainda acha que e a dona do foco.
  if (tela == TELA_HOME && home_pediu_menu()) {
    menu_abrir();
    saiuPorEsquerda = saiuPorCima = 0;
  }
}

// A tela de detalhe pode pedir para abrir OUTRO titulo (um credito da
// filmografia de um ator, um item de "Mais como este"). Quem troca e aqui, e
// nao ela: reabrir a si mesma no meio do proprio desenho e o tipo de coisa que
// quebra em silencio, e o roteador ja e o unico lugar que sabe abrir titulo.
// O botao do olho: marcar como ASSISTIDO. Grava progresso cheio no arquivo do
// app e avisa o Trakt, que e a fonte que o dono usa nos outros aparelhos. Fica
// no roteador pelo mesmo motivo de tudo mais: e ele que conhece catalogo e
// Trakt, e a tela de detalhe nao precisa conhecer nenhum dos dois.
extern void cat_historico_definir_id(const char *imdb, const char *tipo, int visto);
static void marcarAssistidoSeSolicitado(void) {
  const CatItem *c;
  int i;
  if (!detail_pediu_assistido()) return;
  i = detail_indice();
  c = cat_item(i);
  if (!c) return;
  // ALTERNA, e manda para o HISTORICO do Trakt.
  //
  // Estava chamando trakt_marcar (que e /scrobble/pause) com duracao 1.0 — e
  // aquela funcao comeca com `durSeg <= 1.0 -> return`. O botao mudava so o
  // espelho local e o Trakt NUNCA era informado: parecia funcionar e nao
  // funcionava. Agora vai por /sync/history, que e o endpoint de "assisti".
  //
  // E alterna em vez de so marcar: o icone ja mostra os dois estados, entao um
  // botao que so soma nao teria como desfazer um toque errado.
  // Antes: cat_salvar_progresso(i, ..., 1.0). A guarda `durSeg <= 1.0` daquela
  // funcao devolvia antes de gravar — o espelho local nunca mudava, so o Trakt.
  // Sem duracao conhecida do item, usa-se uma hora inteira como sentinela: o
  // que importa e a porcentagem (100% ou 0%), e e isso que sync e fileira leem.
  // O ESTADO DE PARTIDA e o mesmo que o olho desenha (cat_visto, #212). Era
  // `progresso >= 90`: filme visto no Trakt mas sem progresso local mostrava o
  // olho aberto e o toque "marcava" de novo em vez de desmarcar.
  { int visto = cat_visto(c);
    const double dur = 3600.0;
    if (!visto) {
      printf("[visto] marcado por detalhe-manual pos=3600 dur=3600 assistido=0s id=%s\n", c->imdb);
      fflush(stdout);
    }
    cat_salvar_progresso(i, visto ? 0.0 : dur, dur);
    if (c->imdb[0]) {
      // SIMKL E CONTA NUVIO tambem (visto.c), cada um se vinculado. O Trakt
      // segue pela linha acima, que nao mudou; sem ele a unica marca era o
      // progresso de 100% (que a conta ja entende como concluido), e o
      // historico do titulo — o que o menu do cartaz le para dizer "Desmarcar"
      // — nunca era escrito. Com Trakt quem escreve o historico e o 2xx dele.
      visto_titulo(c->imdb, c->tipo, c->temporadas, c->nTemporadas, !visto,
                   visto_destinos());
      // NA HORA, com ou sem Trakt (#212): o olho e o selo leem o historico, e
      // esperar o 2xx deixava o olho no estado velho por um ou dois segundos
      // — ou para sempre, se o historico conhecido dizia o contrario do
      // progresso. O 2xx do Trakt (trakt.c) reescreve o mesmo valor.
      cat_historico_definir_id(c->imdb, c->tipo, !visto);
    }
    printf("[app] assistido %s: %s\n", visto ? "desmarcado" : "marcado",
           c->titulo); fflush(stdout); }
}

static void trocaDeTituloSeSolicitada(void) {
  int alvo = detail_pediu_abrir();
  if (alvo >= 0) { detail_volta_notar(alvo); abrirPorIndice(alvo); return; }
  // Titulo que veio de FORA do catalogo: a descoberta buscou o meta num fio e
  // avisa aqui quando ele entrou. Abrir no fio da rede seria mexer na tela de
  // outro fio; este e o unico lugar que abre titulo.
  { int novo = desc_titulo_pronto();
    // Pedido de dentro do PLAYER (relacionado que nao esta no catalogo): o
    // detalhe abria por baixo do video e ninguem via — "clico e nao faz nada".
    // O caminho do titulo que JA esta no catalogo (posplay_pediu_titulo)
    // encerra o player antes; este faz o mesmo.
    // Pedido de um MENU (segurar OK numa lista): o titulo chegou, abre o menu.
    if (novo >= 0 && ctxlista_tomar(novo)) novo = -1;
    if (novo >= 0) {
      if (player_aberto() || player_retido()) player_encerrar();
      detail_volta_notar(novo);
      abrirPorIndice(novo);
      if (spotPessoaDepois.tmdb > 0) {
        if (SDL_GetTicks() - spotPessoaDesde < SPOT_PESSOA_PRAZO_MS) {
          detail_mostrar_pessoa(spotPessoaDepois.tmdb, spotPessoaDepois.nome, spotPessoaDepois.arte);
          detail_pessoa_de_fora();
        }
        spotPessoaDepois.tmdb = 0;
      }
    } }
}

// EXTRAS DE LEGENDA DA FONTE QUE TOCA (#201). Quando o video de uma fonte de
// addon de fato comeca, a busca de legendas do titulo e refeita com o nome, o
// tamanho e o hash do arquivo (addons_legendas_fonte). Um ponto so, olhando o
// que toca, em vez de um aviso em cada caminho que escolhe fonte (automatica,
// manual, guardada, torrent resolvido): esquecer um deles seria o mesmo
// defeito de antes so naquele caminho. Esperar o video (player_com_video)
// tambem poupa a busca das candidatas que o automatico testa e descarta.
static void legendasDaFonte(void) {
  static char ultimo[4096 + 64];
  char chave[sizeof ultimo], alvo[64];
  const Stream *s;
  const CatItem *c;
  // A legenda automatica compara o release com este nome, entao ele vale desde
  // que o player abre (antes do primeiro quadro), nao so com video.
  s = stream_item(stream_atual());
  legauto_fonte(player_aberto() && s ? s->arquivo : NULL);
  if (!player_aberto() || !player_com_video()) return;
  c = cat_item(player_indice());
  if (!s || !c || !c->imdb[0]) return;
  alvoPlayer(alvo, sizeof alvo);
  if (!alvo[0]) return;
  snprintf(chave, sizeof chave, "%s|%s", alvo, s->url[0] ? s->url : s->infoHash);
  if (!strcmp(chave, ultimo)) return;
  snprintf(ultimo, sizeof ultimo, "%s", chave);
  addons_legendas_fonte(alvo, c->tipo, s->arquivo, (unsigned long long)s->tamanhoBytes,
                        s->videoHash, s->url, s->cabecalhos[0] != 0);
}

// TRAILER NO DESTAQUE: so com a home na frente de tudo. A lista e a mesma
// ordem de app_evento — o que come tecla antes da home tambem esta na frente
// dela na tela. Devolve NULL com a home no topo, ou o NOME do primeiro
// bloqueio: o registro dizia so "top-overlay" e escondeu por semanas que era a
// escolha de perfil que nunca concluia (#228).
static const char *homeTrailerBloqueio(void) {
  if (tela != TELA_HOME) return "screen";
  if (!homePronta) return "home-not-ready";
  if (!login_concluido()) return "login";
  if (!perfilsel_concluido()) return "profile-choice";
  if (player_aberto() || player_retido()) return "player";
  if (detail_aberto()) return "detail";
  if (spainel_aberto()) return "saved-panel";
  if (menu_aberto() || ctx_aberto()) return "menu";
  if (vertudo_aberta()) return "see-all";
  if (avisos_aberto()) return "notices";
  if (atualizacao_aberta()) return "update-notice";
  if (dicascontrole_ocupado()) return "whats-new";
  if (faixas_aberta() || episodios_aberto() || stream_folha_aberta()) return "sheet";
  if (registro_aberto()) return "log";
  return NULL;
}

static void atualizarFolha(float dt, Uint32 agora) {
  stream_folha_atualizar(dt, agora);
  // Picks consume the latch before this step; every other close discards it.
  if (!stream_folha_aberta()) gravarFolhaTocar(0, 0, 0);
}

static void recuperarErroFonte(void) {
  if (player_aberto() && player_fonte_falhou() &&
      player_tem_video() && !video_falhou() &&
      video_buffer_fim() > 0.5 &&
      video_pronto()) {
    printf("[player] a fonte voltou a entregar (buffer %.1fs): tirando o erro da tela\n",
           video_buffer_fim());
    fflush(stdout);
    player_limpar_erro_fonte();
  }
}

void app_atualizar(float dt, Uint32 agora) {
  relogioFocoValidar();
  if (bibclean_open_now()) bibclean_update(dt, agora);
  else if (sizeguide_open_now()) sizeguide_update(dt, agora);
  else if (layoutguide_open_now()) layoutguide_update(dt, agora);
  ajustes_fontes_atualizar();
  { static int morno = -1; int ligado = ajustes_retomada_morna();
    if (morno != ligado) { morno = ligado; cacheboost_backend_morno(ligado); }
  }
  // Login e escolha de perfil retornam cedo; a atividade da conta anterior
  // precisa sair antes deles, junto de qualquer modal/pedido ja enfileirado.
  ilhacart_validar_identidade();
  // Animacoes reduzidas valem para TODA mola e rampa do app (anim.h), nao so
  // para as telas que lembravam de perguntar. Uma leitura por quadro.
  anim_politica_reduzida = ajustes_animacoes_reduzidas();
  // Os quatro ajustes da memoria de fonte (Reproducao > Escolha da fonte),
  // tambem uma leitura por quadro: fontepref.h.
  // "Preferir o mesmo grupo de fonte" governa as duas memorias: a escolha a
  // mao (o titulo inteiro, 180 dias) e a do automatico.
  // Pagina de registro na rede local (logrede.h): Ajustes > Sobre e ajuda > Registro.
  logrede_configurar(ajustes_log_rede(), registro_arquivo());
  // Ajustes pelo navegador (ajweb.h): Ajustes > Sobre e ajuda. Atende tambem o pedido da pagina.
  ajweb_configurar(ajustes_web_ajustes());
  // Pausa entre quadros medida uma vez, antes de qualquer tela perguntar se o
  // OK segurado venceu (segurar.h, #387).
  segurar_quadro(agora);
  step("settings");
  central_atualizar(dt, agora);
  // OK na vitrine da tela de descanso (descanso.h): abre o titulo, so com a
  // Home na frente. Em outra tela o OK so acordou.
  { int k = descanso_pedido_abrir();
    if (k >= 0 && app_na_home()) abrirPorIndice(k); }
  spot_atualizar(dt, agora);
  step("panels");
  celb_atualizar(dt);
  if (spot_aberto() && !searchAllowed()) spot_fechar();
  cancelarFonteSeSaiu();
  processarFonteJob();
  // A QUALIDADE DA IMAGEM CHEGA AOS DOIS MODULOS QUE A CONSOMEM, e so quando
  // muda. tex_cache e artehero nao incluem ajustes.h de proposito: o cache de
  // texturas e a politica de url nao tem por que saber que existe uma tela de
  // Ajustes — quem sabe as duas coisas e o roteador.
  { static int qualAplicada = -1;
    int q = ajustes_qualidade_imagem();
    if (q != qualAplicada) {
      qualAplicada = q;
      tex_qualidade(q);
      artehero_qualidade(q);
    } }
  // ARTE DO ADDON (Ajustes > Layout > Arte do addon): o mesmo roteamento, pelo
  // mesmo motivo — artehero e colecoes nao incluem ajustes.h. O
  // logo e lido direto por descoberta.c, que ja depende dos Ajustes.
  artehero_fundo_addon(ajustes_fundo_addon());
  col_arte_conta(ajustes_col_arte_conta());
  // O backend precisa progredir mesmo no login, perfis e transicoes que
  // retornam cedo: seek pendente no Tizen e prazo de recuo DV no webOS.
  video_bombear();
  // Dolby Vision in MKV handed playback back to the TV player (HDR10).
  { int dvr = video_dv_recuo_consumir();
    if (dvr) {
      const char *t = dvr == 1
        ? i18n("A conexão não acompanhou o Dolby Vision. Continuando em HDR10.")
        : i18n("Dolby Vision não abriu nesta fonte. Continuando em HDR10.");
      // The island is hidden while a film plays: the player's own toast is
      // what the person sees there (the island alone showed it after exit).
      if (player_aberto()) player_toast(t, 6000u);
      else ilha_avisar("dv-mkv", ILHA_INFO, NULL, t, 6000u, 0);
    } }
  player_validar_retido(agora);
  if (tela == TELA_LOGIN) {
    login_atualizar(dt, agora);
    // A troca so acontece AQUI, quando a sessao existe de verdade — nao no
    // instante em que o servidor respondeu. Assim a home nunca abre com uma
    // sessao pela metade.
    if (login_concluido()) {
      // Logo apos entrar, o primeiro ciclo de sync: e ele que descobre quantos
      // perfis a conta tem, e sem isso a tela de escolha nao teria o que
      // mostrar.
      perfis_invalidar_sessao();
      perfilAntes = perfis_ativo();
      perfilAbrirSessao(perfilAntes);
      sync_reaplicar_ajustes();
      sync_iniciar();
      tela = TELA_ESCOLHA_PERFIL;
      perfilAntes = perfis_ativo();
      perfilsel_iniciar();
      menu_definir_destino(MENU_INICIO);
    }
    return;
  }

  // Sessao perdida no meio do uso (renovacao recusada): voltar ao login e a
  // unica saida honesta. Continuar na home mostraria o catalogo de exemplo do
  // pacote como se fosse o da pessoa.
  if (!sessao_logada()
#if defined(NV_LINUX_DESKTOP) || defined(NV_WINDOWS)
      && !uiPreview
#endif
     ) {
    perfilEncerrarSessao();
    perfis_invalidar_sessao();
    perfilSessaoAplicada = 0;
    tela = TELA_LOGIN;
    login_iniciar();
    return;
  }

  // Recover every logged-in screen, including same-profile HTTP 401 renewal.
  // Only the drawing thread may install the profile's live state and sources.
  if (sessao_logada() &&
      (perfis_sessao_geracao() != perfilSessaoAplicada || !desc_sessao_aberta())) {
    printf("[app] retry profile session opening: %s\n",
           perfis_sessao_geracao() != perfilSessaoAplicada
             ? "profile generation changed" : "discovery session unopened");
    fflush(stdout);
    perfilAbrirSessao(perfilAntes);
    perfilAntes = perfis_ativo();
    sync_iniciar();
    if (tela == TELA_ESCOLHA_PERFIL && perfilsel_concluido()) {
      trocaPerfilDesde = agora;
      perfilsel_preparar(1, agora);
    }
    return;
  }

  // PERSONAL SERVERS (servidores.h: Jellyfin, Emby, Plex): the modules fetches on its own workers; the

  if (tela == TELA_ESCOLHA_PERFIL) {
    sync_passo((unsigned)agora);
    // A HOME CONTINUA SE MONTANDO POR TRAS DA PERGUNTA.
    //
    // home_atualizar() comeca com sincronizarFileiras(), que e quem transforma
    // o catalogo em fileiras. Sem esta linha, o catalogo que chega do cache e
    // da rede enquanto a tela de escolha esta em pe ficaria parado, e a home so
    // comecaria a montar DEPOIS da escolha — a pergunta cobraria do arranque os
    // segundos que o cache de 844 ms existe para economizar. Custa uma
    // atualizacao sem desenho: a tela de escolha e opaca e a home nao e pintada
    // aqui (ver desenharTelas).
    home_oculta(1);          // montada, nao pintada: o destaque nao gira
    home_atualizar(dt, agora);
    home_oculta(0);
    perfilsel_atualizar(dt, agora);
    if (perfilsel_pediu_repetir()) { sync_iniciar(); return; }
    if (perfilsel_quer_sair()) {
      // Voltar = "segue com quem ja estava". So vale quando ha uma escolha
      // gravada e ela nao esta atras de um PIN — senao o Voltar entraria no
      // perfil 1 por acidente, ou seria a chave da fechadura.
      if (perfis_pode_dispensar()) {
        perfis_manter_ativo();
        perfilsel_continuar_ativo();
        // A tela de escolha pode ter parado o primeiro ciclo enquanto ainda
        // aguardava uma resposta. Idempotente quando ele ja esta rodando.
        sync_iniciar();
        tela = TELA_HOME;
        menu_definir_destino(MENU_INICIO);
      }
      return;
    }
    if (perfilsel_concluido() && perfilsel_preparando()) {
      // A HOME DO PERFIL NOVO SE MONTA AQUI ATRAS, e so aparece pronta. Antes a
      // home abria no instante da escolha e se reconstruia duas ou tres vezes
      // na frente da pessoa: a do perfil anterior, depois a dos addons novos,
      // depois a do Continuar e das colecoes do perfil. Pronta = o ciclo de
      // sync DESTE perfil aplicado e nenhuma montagem no ar (catalogos ou
      // Continuar). O teto existe para uma rede lenta nunca prender a pessoa
      // na tela de escolha: passado ele, a home abre como estiver e termina de
      // se montar ali, como antes.
      if ((cat_do_cache() && home_tem_fileiras()) ||
          (sync_perfil_pronto() && !desc_montando()) ||
          agora - trocaPerfilDesde >= TROCA_PERFIL_TETO_MS) {
        printf("[perfis] home do perfil %d %s em %u ms\n", perfis_ativo(),
               (sync_perfil_pronto() && !desc_montando()) ? "pronta" : "aberta pelo teto",
               (unsigned)(agora - trocaPerfilDesde));
        fflush(stdout);
        perfilsel_preparar(0, agora);
        home_ir_topo();
        tela = TELA_HOME;
      }
      return;
    }
    // #551: a PIN confirmed inside perfilsel_atualizar changed the session
    // after the check above ran. Stay one frame so that check opens it;
    // otherwise discovery refuses every round of the unopened session.
    if (perfilsel_concluido() && perfis_sessao_geracao() == perfilSessaoAplicada) {
      sync_iniciar();
      tela = TELA_HOME;
    }
    return;
  }

  // O fundo das listras (login e escolha de perfil) sai da memoria quando a
  // pessoa passa das duas telas. Sem textura carregada, e um teste e nada mais.
  login_soltar();

  // Um ciclo por vez, e so quando a conta existe. O passo e barato: sem fio
  // terminado ele nao faz nada.
  sync_passo((unsigned)agora);
  // SERVIDOR DA CONTA FORA DO AR (#215): um aviso discreto na ilha, uma vez
  // por queda, e retirado quando ele volta. Sem isto a pessoa via a home sem
  // addons (ou com os de ontem) e concluia que o app quebrou — e saia da conta
  // para "consertar", que e a unica coisa que piora o caso.
  { static int avisado;
    int fora = sync_addons_fora();
    if (fora && !avisado) {
      ilha_avisar("conta-fora", ILHA_INFO, NULL,
                  fora == 1
                    ? i18n("Servidor da conta Nuvio fora do ar — usando seus addons salvos")
                    : i18n("Servidor da conta Nuvio fora do ar — seus addons voltam quando ele responder"),
                  9000u, 0);
      avisado = 1;
    } else if (!fora && avisado) {
      // A CONTA VOLTOU (02/10, mockup): antes so retirava o aviso. Agora diz,
      // com a MESMA chave — se o "fora" ainda estiver na pilula, troca no lugar.
      ilha_avisar("conta-fora", ILHA_OK, "aj_cloud", i18n("A conta voltou. Addons atualizados."), 4000u, 0);
      avisado = 0;
    } }

  // A REDE DESCOBRIU PERFIS QUE O CACHE NAO TINHA: perguntar mesmo assim.
  //
  // app_iniciar ja faz esta pergunta com o cache em disco, e e por ali que ela
  // passa em toda abertura depois da primeira. Esta segunda porta cobre o caso
  // que o cache nao cobre: a PRIMEIRA vez que a conta e usada neste aparelho
  // (ou a primeira depois de um "sair"), quando quem descobre que existem dois
  // perfis e o sync, segundos depois. Sem ela o app assumiria o perfil 1 para
  // sempre nessa primeira sessao.
  if (tela == TELA_HOME && !player_aberto() && !detail_aberto() &&
      perfis_precisa_escolher()) {
    player_descartar_retido();
    tela = TELA_ESCOLHA_PERFIL;
    perfilAntes = perfis_ativo();
    perfilsel_iniciar();
    return;
  }
  // E o ciclo automatico — nunca com o player aberto: rajada de HTTP no meio
  // do video disputa CPU e rede com o decodificador.
#ifndef NV_LEVE
  step("video");
  if (!player_aberto()) sync_periodico((unsigned)agora);
  step("sync");
#endif
  // "CONTINUAR ASSISTINDO" ENVELHECE (issue #66, "it's not updating"). A
  // fileira so era refeita no arranque, ao sair do player e na troca de
  // perfil; quem assiste no celular via a TV parada no que tinha de manha. A
  // cada 10 min na home, sem player e sem detalhe, so ESSA fileira e refeita
  // (desc_refazer_continuar: playback + historico do Trakt e progresso da
  // conta, num fio; cat_trocar_continuar so mexe nela). Nao e o ciclo inteiro
  // de descoberta.
  { static Uint32 ultContinuar;
    if (!ultContinuar) ultContinuar = agora;
    if (tela == TELA_HOME && homePronta && !player_aberto() &&
        !detail_aberto() && agora - ultContinuar >= 10u * 60u * 1000u) {
      ultContinuar = agora;
      printf("[home] 10 min na home: refazendo Continuar assistindo\n"); fflush(stdout);
      desc_refazer_continuar();
    } }

  // A LISTA LOCAL TEM DE SOBREVIVER A REPUBLICACAO DO CATALOGO.
  //
  // cat_definir_tudo apaga `naLista` de todo item, e a descoberta o chama
  // varias vezes por ciclo. Sem esta linha o titulo salvo aparecia por alguns
  // segundos e sumia sozinho — exatamente o defeito que contalib_reconciliar ja
  // tinha resolvido para a biblioteca da conta (a chamada dele vive em sync.c,
  // no fim do ciclo; esta precisa ser por quadro porque a lista local tambem
  // muda por acao do dono, e nao so quando o sync termina).
  salvos_reconciliar();
  step("saved");

  // Durante a verificacao nao substituir a lista que os workers consultam.
  // ACRESCENTAR pode (#221): os indices de quem ja estava nao mudam.
  addons_drenar();
  step("sources");
  if (aguardandoFonte != 2) addons_estado();
  // A marca "Sua escolha anterior" na folha que abriu antes de o addon da
  // lembrada responder: confere de novo quando a lista cresce.
  if (stream_folha_aberta() && stream_preferida() < 0 && stream_n() != prefFolhaN) {
    char base[24];
    prefFolhaN = stream_n();
    idBaseDoTitulo(base, sizeof base);
    if (base[0] && fontepref_tem(base)) stream_preferir(fontepref_escolher_manual(base));
  } else if (!stream_folha_aberta()) prefFolhaN = -1;
  trocaDeTituloSeSolicitada();
  marcarAssistidoSeSolicitado();
  // Titulo escolhido no painel de Salvos. Ele entrega o IMDb e nao um indice:
  // a lista dele inclui titulos que NAO estao no catalogo (vieram do arquivo
  // local, ver salvospainel.c), e um indice para esses nao existe. Sem item no
  // catalogo, pede o titulo a descoberta — o mesmo caminho que perfil.c e
  // social.c ja usam para um id que so eles conhecem.
  // A ILHA: cartoes (ilhacart.c) e o que o modal pediu.
  { IlhaCartao ic;
    int qual = 0, o;
    ilhacart_atualizar(agora);
    ilhasinais_passo(agora);
    { static char focoChave[80]; IlhaCartao foco; Stream s; char alvo[64];
      if (ajustes_retomada_morna() && !player_retido() && !player_aberto() &&
          ilha_retomar_focado(&foco) && ilhacart_vivo_vale(&foco)) {
        if (strcmp(focoChave, foco.chave)) {
          snprintf(focoChave, sizeof focoChave, "%s", foco.chave);
          int idxFoco = cat_indice_por_imdb(foco.imdb);
          cat_id_stream(idxFoco, foco.serie ? foco.t : 0, foco.serie ? foco.e : 0, alvo, sizeof alvo);
          if (fontevolta_pegar(alvo, sessao_usuario(), perfis_ativo(), agora, &s)) retomamorna_foco(s.url);
          else retomamorna_cancelar();
        }
      } else { focoChave[0] = 0; retomamorna_cancelar(); }
    }
    o = ilha_pediu(&ic, &qual);
    if (o) retomamorna_cancelar();
    if (o && qual == ILHA_VIVO && !ilhacart_vivo_vale(&ic)) o = ILHA_PEDIU_NADA;
    if (o == ILHA_PEDIU_SALVOS) {
      // O PAINEL NASCE DO MODAL: o retangulo de agora e o do modal, que some
      // seco no mesmo quadro — o painel toma a forma dele e cresce.
      float ix, iy, iw, ih;
      if (!spainel_aberto()) {
        if (ilha_rect(&ix, &iy, &iw, &ih)) spainel_abrir_de(ix, iy, iw, ih);
        else spainel_abrir();
      }
      ilha_modal_fechar(1);
    } else if ((o == ILHA_PEDIU_TOCAR || o == ILHA_PEDIU_DETALHES) && !player_aberto()) {
      int idx = cat_indice_por_imdb(ic.imdb);
      if (o == ILHA_PEDIU_TOCAR && qual == ILHA_VIVO &&
          player_retomar_retido(ic.imdb, ic.serie ? ic.t : 0, ic.serie ? ic.e : 0)) {
        if (detail_aberto()) detail_fechar_seco();
        if (menu_aberto()) menu_fechar();
        ilha_modal_fechar(1);
      } else if (idx >= 0) {
        if (o == ILHA_PEDIU_TOCAR && qual == ILHA_VIVO && ajustes_retomada_morna()) cacheboost_backend_quadro(2);
        // O mesmo caminho do OK no card de "Continuar assistindo" com "OK no
        // card" = Retomar: a pagina abre e a reproducao e pedida junto, no
        // episodio que o cartao mostrava (cwTocarT/E, issue #93).
        cwTocarT = cwTocarE = 0; cwEspera = 0;
        if (o == ILHA_PEDIU_TOCAR && ic.serie && ic.t >= 0 && ic.e > 0) { cwTocarT = ic.t; cwTocarE = ic.e; }
        abrirPorIndice(idx);
        if (o == ILHA_PEDIU_TOCAR) detail_pedir_reproduzir();
      } else desc_pedir_titulo(ic.imdb);
    } else if (o == ILHA_PEDIU_DISPENSAR) {
      if (qual == ILHA_VIVO) player_descartar_retido();
      ilhacart_dispensar();
    }
  }
  { DeepLink dl;
    if (tela != TELA_LOGIN && tela != TELA_ESCOLHA_PERFIL &&
        !desc_titulo_buscando() && deeplink_pegar(&dl)) deeplinkAbrir(&dl); }
  // Da pagina do titulo, um titulo escolhido no painel de Salvos/avisos TROCA a
  // pagina (a de baixo fecha seca). So esse pedido: os demais seguem de fora.
  if (detail_aberto() && !player_aberto()) {
    const char *alvo = spainel_pediu_abrir();
    if (alvo && alvo[0]) {
      int k = cat_indice_por_imdb(alvo);
      detail_fechar_seco();
      if (k >= 0) abrirPorIndice(k); else desc_pedir_titulo(alvo);
    }
  }
  if (!detail_aberto() && !player_aberto()) {
    const char *alvo = spainel_pediu_abrir();
    // COPIA antes de esvaziar: `alvo = abrirTeste; abrirTeste[0] = 0` deixava
    // `alvo` apontando para a string que acabara de virar "" — a porta de
    // teste "abrir:<tt>" (main.c) nao abria nada.
    { static char abrirAgora[sizeof abrirTeste];
      if (!alvo && abrirTeste[0]) {
        snprintf(abrirAgora, sizeof abrirAgora, "%s", abrirTeste);
        abrirTeste[0] = 0;
        alvo = abrirAgora;
      } }
    if (alvo && alvo[0]) {
      int k = cat_indice_por_imdb(alvo);
      if (k >= 0) abrirPorIndice(k); else desc_pedir_titulo(alvo);
    }
  }
  // A lista de addons foi aberta DE Ajustes, entao o Back dela volta para
  // Ajustes. Cair na home aqui faria a pessoa refazer o caminho inteiro so
  // para ligar dois addons seguidos.
  // 2.0.3: Voltar ou Esquerda devolvem a categoria Fontes e addons com o foco
  // na linha "Addons" (antes a Esquerda abria a barra lateral e o Voltar caia
  // no indice dos Ajustes).
  if (tela == TELA_ADDONS && addonsui_quer_sair()) {
    saiuPorEsquerda = saiuPorCima = 0;
    ajustes_voltar_de_lista();
    trocarTela(TELA_AJUSTES); menu_definir_destino(MENU_AJUSTES);
  }
  if (tela == TELA_AJUSTES) {
    int buscaAjustes = ajustes_pediu_busca();
    if (buscaAjustes == 2) spot_reabrir_ajustes();
    else if (buscaAjustes == 1) spot_abrir_ajustes(0);
  }
  if (tela == TELA_AJUSTES && ajustes_pediu_dicascontrole()) dicascontrole_abrir();
  // Os atalhos de tela do Guia de uso: a tela e
  // o item do menu, como se a pessoa tivesse ido pelo menu.
  if (tela == TELA_AJUSTES) {
    switch (ajustes_pediu_tela()) {
      case AJ_TELA_EXPLORAR:   trocarTela(TELA_EXPLORAR);   menu_definir_destino(MENU_EXPLORAR);   break;
      default: break;
    }
  }
  if (tela == TELA_AJUSTES && ajustes_pediu_addons()) {
    addonsui_abrir();
    trocarTela(TELA_ADDONS);
  }
  // Fora da home, o Back tem para onde voltar: a home. So nela ele fecha o app.
  if (tela != TELA_HOME) {
    int fechar = (tela == TELA_EXPLORAR   && explorar_quer_sair())
              || (tela == TELA_BUSCA      && busca_quer_sair())
              || (tela == TELA_AJUSTES    && ajustes_quer_sair());
    if (fechar) {
      // ESQUERDA na borda abre a barra SOBRE a tela atual. Voltar continua
      // sendo a saída normal para a Home; assim o foco da tela não é perdido
      // só para alcançar a navegação principal.
      if ((saiuPorEsquerda || saiuPorCima)) {
        menu_abrir();
      } else {
        trocarTela(TELA_HOME);
        menu_definir_destino(MENU_INICIO);
      }
      saiuPorEsquerda = saiuPorCima = 0;
    }
  } else if (home_quer_sair()) {
    sair = 1;
  }

  // Trocar de usuario, pedido pelo rodape da barra lateral. Vem ANTES do
  // destino: as duas coisas saem do mesmo menu, e quem pediu troca nao quer
  // mudar de aba.
  // UM DESTINO ESCOLHIDO NA BARRA ABERTA POR CIMA DA PAGINA fecha a pagina,
  // como qualquer navegacao (mesmo o destino atual: "Inicio" com a pagina
  // aberta sobre a home e voltar para a home). Voltar/DIREITA nao passam aqui.
  // "Ver tudo" idem: a barra tambem abre por cima dela (coluna 0), e sem isto
  // a lista ficaria cobrindo a tela nova.
  if (menu_escolheu()) {
    if (detail_aberto()) detail_fechar_seco();
    if (vertudo_aberta()) vertudo_fechar_seco();
  }
  if (menu_pediu_trocar()) {
    player_descartar_retido();
    fontevolta_esquecer("troca de usuario");
    invalidarPerfil();
    tela = TELA_ESCOLHA_PERFIL;
    perfilAntes = perfis_ativo();
    perfilsel_iniciar();
    return;
  }

  { int c = menu_pediu_colecao();
    const ColFolder *pf = c >= 0 ? col_folder(c) : NULL;
    if (pf) vertudo_colecao(pf); }
  if (menu_mudou_destino()) {
    switch (menu_destino()) {
      case MENU_GALERIA:    home_definir_vista(1); trocarTela(TELA_HOME); break;
      case MENU_EXPLORAR:   trocarTela(TELA_EXPLORAR);   break;
      case MENU_BUSCAR:     trocarTela(TELA_BUSCA);      break;
      case MENU_AJUSTES:    trocarTela(TELA_AJUSTES);    break;
      default:              home_definir_vista(0); trocarTela(TELA_HOME); break;
    }
  }
  // Pedidos de abrir um titulo, vindos de qualquer tela.
  if (!detail_aberto() && !player_aberto()) {
    int idx = -1;
    HomeItem it;
    SpotPedido pedPessoa;
    if (tela == TELA_HOME && home_pediu_abrir()) {
      if (home_item_focado(&it)) abrirTitulo(&it, 1, 1);
    } else if (tela == TELA_EXPLORAR && explorar_pediu_abrir(&idx)) {
      abrirPorIndice(idx);
    } else if (tela == TELA_HOME && home_pediu_tocar()) {
      // OK no card da retomada com "OK no card" = Retomar (issue #93): abre a
      // pagina do titulo E pede reproducao no mesmo passe. A pagina fica
      // aberta por baixo — Voltar do player cai nela, como o dono espera.
      if (home_item_focado(&it)) {
        // O episodio a tocar e o que o CARD mostrava, nao o que o detalhe
        // adivinharia: para serie o card pode anunciar o PROXIMO episodio
        // (continuar_desenhar troca T/E pelo prox_seguinte quando o semeado
        // ja terminou), e episodioAlvo chegaria a outro numero — ou a nenhum,
        // porque a lista de episodios ainda nao chegou da rede.
        const CatItem *cw = cat_item(it.indice);
        int tocar = 1;
        cwTocarT = cwTocarE = 0;
        cwEspera = 0;
        if (cw && !strcmp(cw->tipo, "series")) {
          cwTocarT = cw->temporada; cwTocarE = cw->episodio;
          if (cw->episodio <= 0) tocar = 0;
          // EPISODIO TERMINADO NUNCA TOCA DE NOVO DO COMECO. O card ja anuncia
          // o proximo quando a lista existe; sem lista (a copia do card nao
          // tem), a pagina abre e o toque espera a lista (cwEsperarProximo).
          // Sem proximo — fim da serie, ou o seguinte ainda nao foi ao ar —,
          // so a pagina abre.
          if (cw->progresso >= ajustes_cw_concluido() && cw->temporada >= 0 &&
              cw->episodio > 0) {
            int k = cat_indice_titulo(cw->imdb, it.indice);
            ProxSugestao prox;
            tocar = 0;
            cwTocarT = cwTocarE = 0;
            if (k >= 0 && cat_n_episodios(k) > 0) {
              if (prox_seguinte(cw, cat_episodio(k, 0), cat_n_episodios(k),
                                ajustes_cw_concluido(),
                                (long long)time(NULL) * 1000LL, &prox)) {
                cwTocarT = prox.temporada; cwTocarE = prox.episodio;
                tocar = 1;
              } else
                printf("[cw] %s terminado e sem proximo: abrindo so a pagina\n", cw->imdb);
            } else {
              cwEsperaItem = *cw;
              cwEsperaDesde = SDL_GetTicks();
              cwEspera = 1;
              printf("[cw] %s terminado, lista a caminho: o toque espera o proximo\n", cw->imdb);
            }
          }
        }
        abrirTitulo(&it, 1, 1);
        if (tocar) detail_pedir_reproduzir();
      }
    } else if (tela == TELA_BUSCA && busca_pediu_pessoa(&pedPessoa)) {
      abrirPessoa(&pedPessoa);
    } else if (tela == TELA_BUSCA && busca_pediu_abrir(&idx)) {
      if (busca_item_focado(&it) && it.indice == idx) abrirTitulo(&it, 1, 1); else abrirPorIndice(idx);
    }
  }

  // A ESPERA DO PROXIMO (cwEspera, acima). Pagina fechada, player aberto ou
  // prazo vencido desistem: a pagina fica aberta e nada toca.
  if (cwEspera) {
    if (!detail_aberto() || player_aberto() ||
        SDL_GetTicks() - cwEsperaDesde > CW_ESPERA_MS) {
      printf("[cw] %s: lista nao chegou a tempo; fica so a pagina\n", cwEsperaItem.imdb);
      cwEspera = 0; cwTocarT = cwTocarE = 0;
    } else {
      int k = cat_indice_titulo(cwEsperaItem.imdb, detail_indice());
      if (k >= 0 && cat_n_episodios(k) > 0) {
        ProxSugestao prox;
        cwEspera = 0; cwTocarT = cwTocarE = 0;
        if (prox_seguinte(&cwEsperaItem, cat_episodio(k, 0), cat_n_episodios(k),
                          ajustes_cw_concluido(),
                          (long long)time(NULL) * 1000LL, &prox)) {
          cwTocarT = prox.temporada; cwTocarE = prox.episodio;
          detail_pedir_reproduzir();
        } else
          printf("[cw] %s terminado e sem proximo: abrindo so a pagina\n", cwEsperaItem.imdb);
      }
    }
  }

  legendasDaFonte();

  // Botoes do detalhe: quem sabe que existe player e biblioteca e o roteador,
  // nao a tela de detalhe.
  if (detail_aberto()) {
    // Reproduzir sem escolher = modo automatico: a regra do stream_automatico
    // (MP4 4K Dolby Vision primeiro, senao o primeiro da lista) decide sozinha.
    // Sem lista, o player abre sem video em vez de nao abrir — a tela dizendo
    // que nao ha fonte e melhor que um botao que parece nao responder.
    // Ao abrir um titulo, perguntar as fontes JA — a busca leva segundos e
    // esperar o usuario apertar Reproduzir para so entao comecar faria a
    // primeira reproducao parecer travada.
    // O gatilho e o ID, nao o indice do titulo. Com o indice, mudar de EPISODIO
    // nao repetia a busca e a lista continuava a do episodio anterior — meia
    // correcao seria pior que nenhuma, porque a tela mostraria fontes de um
    // episodio com o nome de outro.
    // E DE NOVO QUANDO A LISTA DE ADDONS MUDA. Medido na C9 (20/09/2026): o
    // titulo aberto 3 s depois do arranque consultava os 4 addons do pacote
    // ("total 0"), a lista da conta chegava aos 5 s com 12, e ninguem repetia
    // a consulta — a folha de fontes ficava vazia ate trocar de titulo.
    { static char ultimoAlvo[64] = "";
      static unsigned ultimaVersao = 0;
      int i = detail_indice();
      const CatItem *ci = cat_item(i);
      char alvo[64];
      int esperaFoco = 0;
      idDoAlvo(ci, alvo, sizeof alvo);
      // ANDAR PELOS EPISODIOS NAO E PEDIR FONTES (PR #567): trocar so o
      // episodio do mesmo titulo espera o foco parar 1,2 s nele; titulo novo,
      // folha de Fontes aberta ou lista de addons mudada buscam na hora.
      { static char pendAlvo[64];
        static Uint32 pendDesde;
        char b1[24], b2[24];
        fontepref_id_base(alvo, b1, sizeof b1);
        fontepref_id_base(ultimoAlvo, b2, sizeof b2);
        if (ultimoAlvo[0] && strcmp(alvo, ultimoAlvo) && !strcmp(b1, b2) && !stream_folha_aberta()) {
          if (strcmp(pendAlvo, alvo)) { snprintf(pendAlvo, sizeof pendAlvo, "%s", alvo); pendDesde = SDL_GetTicks(); }
          esperaFoco = SDL_GetTicks() - pendDesde < 1200u;
        } }
      if (!player_aberto() && aguardandoFonte != 2 && ci && ci->imdb[0] && !esperaFoco &&
          (strcmp(alvo, ultimoAlvo) || (detail_aberto() && ultimaVersao != addons_versao()))) {
        if (!strcmp(alvo, ultimoAlvo)) printf("[addons] lista mudou: refazendo a busca de fontes de %s\n", alvo);
        snprintf(ultimoAlvo, sizeof ultimoAlvo, "%s", alvo);
        ultimaVersao = addons_versao();
        // A FICHA (meta) SAI ANTES DAS FONTES (R2): a pagina espera a ficha, nao
        // a lista de streams; o pedido de fontes segue logo depois, em paralelo.
        // Episodios do titulo aberto, na temporada onde o dono parou. Sai da
        // rede na hora: guardar a lista de episodios de 40 titulos no pacote
        // envelhecia a cada temporada nova.
        // No FILME o mesmo fio busca o /meta/movie quando o catalogo ainda nao
        // tem elenco: e de la que saem atores, direcao e generos da pagina.
        // Tipo incerto ("anime" do AIOMetadata) tambem: e o /meta que diz se
        // e serie, mesmo quando o catalogo ja trouxe elenco.
        if (!strcmp(ci->tipo, "series") || strcmp(ci->tipo, "movie") ||
            ci->nElenco == 0 || desc_elenco_precisa_pessoas(ci)) desc_episodios(i, 0);
        { stream_definir_alvo(alvo); origemFontes(ci); addons_buscar(alvo, ci->tipo); }
        // Legendas do OpenSubtitles junto: sao dezenas por titulo e a busca
        // leva segundos. Pedir so quando o dono abre a folha de faixas faria
        // ele esperar de olho numa lista vazia.
        addons_buscar_legendas(alvo, ci->tipo);
      } }
    aquecerQuandoChegarem();
    // no prepare-on-open: the selector starts the first stream at once (R2)
    // "Assistir do comeco" (issue #46) segue o MESMO caminho do primario; a
    // unica diferenca e a trava de retomada, armada depois de o episodio ficar
    // definitivo — player_do_inicio sobrevive as re-chamadas tardias de
    // player_definir_episodio.
    int doInicio = detail_pediu_do_inicio();
    if ((detail_pediu_reproduzir() || doInicio) && aguardandoFonte != 2) {
      marco("abrir: reproduzir pedido");
      // A tela abre JA, no estado "abrindo fonte", e a escolha acontece depois.
      // Escolher antes deixaria o botao sem resposta por segundos, e escolher
      // sem verificar entregava o video de aviso do debrid — que toca normal e
      // por isso passa por sucesso.
      const CatItem *ci = cat_item(detail_indice());
      limparFonteVOD();
      player_abrir(detail_indice(), NULL);
      episodioDoDetalhe();
      // CW direto (issue #93): o episodio que o card anunciava vale sobre o
      // que episodioAlvo resolveu — ele e a unica copia fiel do "T/E do card"
      // quando a lista de episodios ainda esta a caminho.
      if (cwTocarT >= 0 && cwTocarE > 0) {
        player_definir_episodio(cwTocarT, cwTocarE);
        cwTocarT = cwTocarE = 0;
      }
      if (doInicio) player_do_inicio();
      // O episodio so fica definitivo DEPOIS de abrir o player. Refaça sempre
      // o pedido de legenda nesse ponto; a busca de prefetch pode ter comecado
      // no episodio anteriormente focado e o worker agora troca para o pedido
      // mais recente sem publicar resultados velhos.
      if (ci && ci->imdb[0]) {
        char alvoLeg[64]; alvoPlayer(alvoLeg, sizeof alvoLeg);
        addons_buscar_legendas(alvoLeg, ci->tipo);
      }
      renovarListaDoPlayer();
      aguardandoFonte = 1;
    }
    if (detail_pediu_marcar()) {
      // Toggles the local list and the catalogue mark.
      int i = detail_indice();
      const CatItem *c = cat_item(i);
      // A INTENCAO E CAPTURADA ANTES DE QUALQUER ESCRITA, e as tres escritas
      // usam o MESMO valor. Antes cada linha relia `c->naLista`, e a segunda
      // ja lia o campo que a primeira tinha mudado — o "+" mandava ao Trakt o
      // oposto do que gravava no espelho local sempre que a ordem mudasse. E a
      // mesma disciplina que ctxmenu.c ja aplica (e que o teste de contrato
      // cobra la).
      int entrar = c ? !salvos_na_biblioteca(i) : 0;
      // LOCAL SEMPRE, e primeiro. E o unico destino que sobrevive ao
      // fechamento do app sem depender de conta nenhuma; ver salvos.h. Sem
      // isto, quem nao tem Trakt vinculado apertava "+" e nao guardava nada.
      if (c) salvos_definir(c, entrar);
      if (c) cat_definir_na_lista(i, entrar);
      if (c) ilhasalvar_aviso(c, entrar);   // o voo da capa e o "Salvo em ..." na ilha
    }
    if (detail_pediu_fontes()) {
      // A lembrada e localizada ANTES de abrir, para a folha ja desenhar a
      // marca no primeiro quadro. E so uma varredura da lista em memoria.
      char base[24];
      int epT, epE;
      // O pedido pode trazer um episodio travado (toque no card com
      // "Escolher a fonte ao reproduzir", ou "Fontes deste episodio" no
      // menu, #513): a folha rouba o foco e detail_ep_foco passa a responder
      // pelo episodio EM ANDAMENTO. O episodio travado vai por folhaTocarT/E,
      // NAO por cwTocar: esse e o slot do Continuar assistindo e os ramos de
      // cima (card, ilha, agenda) o reescrevem no quadro seguinte, com a
      // folha ainda aberta (#513). Sem trava (folha do titulo) zera, senao
      // um "Assistir T2E5" da agenda colaria no pedido.
      int temEp = detail_pediu_fontes_ep(&epT, &epE);
      gravarFolhaTocar(epT, epE, temEp);
      idBaseDoTitulo(base, sizeof base);
      stream_preferir(base[0] ? fontepref_escolher_manual(base) : -1);
      nomeParaFolha(); stream_folha_abrir();
    }
  }
  // Escolher uma fonte na folha inicia a reproducao DELA. Trocar de fonte com o
  // player ja aberto tambem vale: fecha a sessao atual e abre na nova, senao
  // duas ficariam presas no mesmo pipeline.
  // A busca disparada por Reproduzir terminou: agora VERIFICA as fontes, em
  // ordem, ate achar uma que leve ao arquivo — e so entao liga o video.
  if (aguardandoFonte == 1 &&
      (addons_estado() != ADD_BUSCANDO ||
       (addons_busca_ms() >= 8000u && stream_n() > autoEsperaN)) && !originalPendente()) {
    unsigned geracao = novaGeracaoFonte();
    // QUANTO O PLAY ESPEROU PELA DECISAO, e por que ela saiu (#202). Medido no
    // D1 so havia a decisao parcial; a completa nao deixava rastro.
    printf("[fonte] decisao em %u ms (%s)\n", (unsigned)player_aberto_ha_ms(),
           addons_busca_parcial() ? "first streams in" : addons_busca_incompleta() ? "busca encerrada com respostas pendentes" : "todos os add-ons responderam");
    fflush(stdout);
    if (addons_busca_parcial()) {
      char faltam[160];
      int k = addons_faltam(faltam, sizeof faltam);
      printf("[fonte] escolha com %d fontes aos %u ms; faltam %d addon(s): %s\n",
             stream_n(), addons_busca_ms(), k, faltam);
      marco("fonte: escolha antes do ultimo addon");
    }
    autoEsperaN = 0;
    aguardandoFonte = 2;
    fontePedidoGeracao = geracao;
    limparFontePendente();
    fonteEscolhida = -2;
    {
      // R23: the stream used last for this title. R24: a next episode starts on
      // the same add-on and release group.
      char base[24];
      idBaseDoTitulo(base, sizeof base);
      int doNext = escolhaDoNext(base) ? fontepref_binge_tocando(base) : -1;
      heldPick = 0;
      sourcepickStart(doNext < 0 && base[0] ? fontepref_escolher(base) : -1, doNext);
      sourcepick_decide(-1, (int)player_duracao_catalogo(), &selAgora);
      sourcepick_applied(&selAgora);
      fonteEscolhida = selAgora.action == SEL_PLAY ? selAgora.index : -1;
    }
  }
  if (aguardandoFonte == 2 && fonteEscolhida != -2) {
    const Stream *s = fonteEscolhida >= 0 ? stream_item(fonteEscolhida) : NULL;
    aguardandoFonte = 0;
    printf("[fonte] selector: %s, file %s\n", s ? s->rotulo : "(no stream)", s && s->arquivo[0] ? s->arquivo : "-");
    marco(s ? "fonte escolhida" : "nenhuma fonte serve");
    // HDR/DV is stated before the video starts: it is what tv.display is told.
    if (s) video_definir_dv(s->dolbyVision);
    if (s) video_definir_cabecalhos(s->cabecalhos);
    if (s) video_definir_mp4(stream_e_mp4(s));
    if (!s && addons_busca_parcial() && player_aberto() && !player_quer_sair()) {
      autoEsperaN = stream_n();   // none of these: wait for the add-ons still to answer
      aguardandoFonte = 1;
    } else if (player_aberto() && !player_quer_sair()) {
      stream_definir_atual(fonteEscolhida);
      if (s) {
        definirFonteVOD(s->url);
        fonteVODAutomatica = 1;
        fonteVODDesde = inicio_carimbo(SDL_GetTicks());
        selPos = 0;
        selVista = -1;
        selConferir(&selAgora);
        if (selAgora.originalUnknown) player_toast(i18n("Original language unknown"), 4000);   // R8
      } else {
        limparFonteVOD();
        if (selAgora.action == SEL_NO_ORIGINAL) selSemOriginal();
        else erroSemFonte();
      }
    }
  }

  // O CARTAO DE ERRO SAI SE O VIDEO VOLTOU A ANDAR — e isto roda TODO quadro
  // com o player aberto.
  //
  // MEDIDO na C9 em 18/09 com o dono no controle: loadCompleted em
  // 596 s, primeiro buffer em 622 s (26 s depois), "voltou a entregar" = 0
  // vezes no log, cartao na tela com audio e currentTime andando por tras.
  //
  // Agora a condicao e so "o player esta aberto, marcou erro, e o pipeline
  // esta entregando". Quem entrega desmente o cartao, seja canal ou filme.
  //
  // E O VIDEO TEM DE SER DESTA SESSAO. MEDIDO no registro 1518 (webOS 1.4.0):
  // a busca terminou em "nenhuma fonte serve" — nenhum video aberto — e no
  // mesmo quadro o cartao saiu com "buffer 5596.0s". O buffer era do pipeline
  // compartilhado (o trailer HLS do detalhe acabara de tocar), nao de fonte
  // nenhuma do player. Sem player_tem_video() a pessoa ficava numa tela preta
  // sem erro e sem fonte.
  //
  // E O PIPELINE TEM DE TER CARREGADO (#158). No registro 6314 esta linha saiu
  // com "buffer 9.0s" numa fonte que nunca chegou ao loadCompleted: o buffer
  // enchia, o decoder nao comecava, e o cartao era tirado para uma tela
  // preta. O caso que motivou o conserto (18/09) tinha loadCompleted.
  recuperarErroFonte();

  guardarPosicaoFonteFalha();
  registrarFonteVODTocando();
  fitDuracaoMidia();
  fitPassivaPermitir();
  // Failures, a short video, the switch to a better stream: the source selector.
  // The player's own "try the next one" (OK on its warning) opens the sheet.
  if (player_aberto() && !player_quer_sair() && aguardandoFonte == 0 &&
      player_pediu_proxima_fonte() == 1) { nomeParaFolha(); stream_folha_abrir(); }
  renovarVodInterrompido();
  nextSourceByHold();
  vigiarSelecao();
  rememberHeld();
  lembrarAutomatica();
  bingeDaFonteAtual();
  lembrarTocando();
  atualizarMotivoInicio();
  vigiarAberturaManual();

  int fonte;
  if (aguardandoFonte != 2 && stream_folha_escolheu(&fonte)) {
    const Stream *s = stream_item(fonte);
    folhaParaTocar = 0;
    printf("fonte escolhida: %s\n", s ? s->rotulo : "?");
    // GUARDAR A ESCOLHA, e SO a manual. O que o automatico escolhe nao vira
    // preferencia: quem nunca abriu esta folha continua com a regra da
    // pontuacao para sempre, que e a condicao de nao quebrar o app de quem
    // nunca escolheu nada.
    // Explicit picks invalidate every pending automatic selection.
    novaGeracaoFonte(); limparFontePendente();
    if (s) {
      char base[24];
      idBaseDoTitulo(base, sizeof base);
      if (base[0]) fontepref_guardar(base, s);
      // A MARCA DA FOLHA SEGUE A ESCOLHA NOVA. Sem esta linha, reabrir a folha
      // logo depois de trocar de fonte mostraria "Sua escolha anterior" na
      // fonte antiga — a tela contradizendo o que a pessoa acabou de fazer.
      stream_preferir(fonte);
    }
    if (s) video_definir_dv(s->dolbyVision);
    if (s) video_definir_cabecalhos(s->cabecalhos);
    if (s) {
      aguardandoFonte=0;
      limparFonteVOD();
      int titulo=player_aberto()?player_indice():detail_indice(), t=0,e=0;
      char imdb[64];
      const CatItem *ci = cat_item(titulo);
      snprintf(imdb, sizeof imdb, "%s", ci ? ci->imdb : "");
      if (player_aberto()) { player_episodio_atual(&t,&e); player_encerrar_fonte(); }
      else detail_ep_foco(&t,&e);
      // O EPISODIO TRAVADO NO PEDIDO DA FOLHA ganha do foco (#513): com a
      // folha aberta o foco da pagina ja nao diz qual card pediu fontes —
      // sem isto a escolha tocava o episodio em andamento. folhaTocar, nao
      // cwTocar: o Continuar assistindo reescreve o outro no quadro seguinte.
      // Consumida aqui uma unica vez; o titulo continua o da pagina aberta.
      consumirFolhaTocar(&t, &e);
      player_abrir(cat_indice_vivo(titulo, imdb),NULL);
      player_definir_episodio(t,e);
      stream_definir_atual(fonte);
      abrirFonteManualDireta(s, fonte);
      // FONTE QUE O ADDON MARCA COMO FORA DE CACHE ("⏳", "[TB download]"):
      // tocar o link e o que manda o servico baixar, e o que o addon devolve
      // enquanto baixa e um clipe de aviso de ~8 s (registros 1136, 2191,
      // 2501). O clipe fecha o player sem nada na tela; o aviso diz o que
      // esta acontecendo e o que fazer.
      if (s->foraCache)
        player_toast_ex(i18n("Fonte fora do cache: o debrid começa a baixar. Se tocar um aviso curto, tente de novo em alguns minutos."), 9000, "aj_download", 0);
    }
  }
  if (aguardandoFonte != 2 && player_pediu_fontes()) {
    char base[24];
    stream_folha_contexto(player_linha_episodio());
    idBaseDoTitulo(base, sizeof base);
    stream_preferir(base[0] ? fontepref_escolher_manual(base) : -1);
    nomeParaFolha(); stream_folha_abrir();
  }

  // Reopens only the current source pipeline, without asking addons for a new link.
  if (player_pediu_recarregar() && player_aberto() && aguardandoFonte != 2)
    recarregarFonteVOD();

  if (aguardandoFonte != 2 && stream_folha_recarregar()) {
    if (player_aberto()) buscarParaPlayerModo(1);
    else {
      const CatItem *ci=cat_item(detail_indice()); char id[64];
      idDoAlvo(ci,id,sizeof id);
      if (ci) { stream_definir_alvo(id); origemFontes(ci); addons_buscar_renovar(id,ci->tipo); }
    }
  }
  { int t,e;
    if (aguardandoFonte != 2 && episodios_escolheu(&t,&e) && player_aberto()) {
      int titulo=player_indice();
      char imdb[64];
      const CatItem *ci = cat_item(titulo);
      snprintf(imdb, sizeof imdb, "%s", ci ? ci->imdb : "");
      player_encerrar(); player_abrir(cat_indice_vivo(titulo, imdb),NULL);
      player_definir_episodio(t,e);
      buscaNextAlvo[0] = 0;   // episodio escolhido na lista: a memoria do titulo, nao o Next
      marco("buscando fontes"); buscarParaPlayer();
      aguardandoFonte=1;
    }
  }
  { int t,e;
    if (aguardandoFonte != 2 && player_pediu_proximo(&t,&e) && player_aberto())
      abrirProximoEpisodio(t,e,0);
  }
  episodios_atualizar(dt);
  // O player devolve 1 para a coluna de audio e 2 para a de legenda.
  { int q = player_pediu_faixas();
    if (q) faixas_abrir_em(q == 2 ? 1 : 0); }
  if (!player_retido()) faixas_atualizar(dt, agora);
  atualizarFolha(dt, agora);
  // FOLHA FECHADA SEM ESCOLHER, com o player esperando por ela. Voltar na
  // folha e "desisti", nao "tente sozinho": abrir a fonte que a pessoa acabou
  // de recusar seria contradizer o gesto. O player mostra o erro de fonte, que
  // ja tem saida pela mesma tecla.
  if (folhaParaTocar && !stream_folha_aberta()) {
    folhaParaTocar = 0;
    if (player_aberto()) player_erro_fonte();
  }

  // SAIR DO PLAYER COLOCA O TITULO NA FRENTE DE "CONTINUAR ASSISTINDO".
  //
  // Relato antigo: "assisto um filme ou episodio, saio do player, e o titulo so
  // aparece em Continuar assistindo depois de fechar e reabrir o app". A
  // resposta foi desc_repetir() quando o titulo nao estava na fileira — o ciclo
  // inteiro (~20 s nesta TV), que republicava a home e punha "Carregando
  // fileiras…" na ilha bem no voo do player ate a pilula. E o card so entrava
  // depois do pouso (dono, 03/10). Hoje fecharSessao ja refaz so o Continuar
  // num fio (desc_refazer_continuar), e o card entra LOCAL no mesmo quadro
  // (desc_continuar_otimista, logo depois de player_encerrar/suspender, com o
  // progresso ja no item): na frente, onde a refacao tambem o poe.
  //
  if (player_quer_sair() && ajustes_saida_player_home())
    player_preparar_retencao();
  if (player_quer_sair() && !player_aberto()) {
    {
    int idx = player_indice();
    const CatItem *ci = idx >= 0 ? cat_item(idx) : NULL;
    // O fundo do voo, copiado ANTES da saida: desc_continuar_otimista troca o
    // bloco do catalogo e `ci` deixa de valer.
    char fundoVoo[sizeof ci->backdrop], imdbSaiu[sizeof ci->imdb];
    snprintf(fundoVoo, sizeof fundoVoo, "%s", ci ? ci->backdrop : "");
    snprintf(imdbSaiu, sizeof imdbSaiu, "%s", ci ? ci->imdb : "");
    { unsigned vivoAntes = ilhacart_vivo_seq();
      if (!ajustes_saida_player_home() || !player_suspender()) player_encerrar();
      // UM LUGAR SO (cwretido.h): o cartao da ilha / a faixa "Retomar agora"
      // acabaram de pegar o titulo (player_encerrar -> ilhacart_player_saiu,
      // home_registrar_retorno) e ele NAO entra em "Continuar assistindo"
      // agora; entra quando sair de la. Sem cartao nem faixa (sem conta, ou
      // titulo terminado), o de sempre: na frente, local.
      cwRetidoSincronizar();
      // O indice CORRENTE do titulo (o player grava por ele, idxAtual).
      if (imdbSaiu[0] && !cw_retido_exclui(imdbSaiu))
        desc_continuar_otimista(cat_indice_vivo(idx, imdbSaiu));
      // MINIMIZAR NA ILHA (pedido do dono, 02/10): saiu no MEIO (esta saida
      // virou a atividade ao vivo, o criterio de home_retorno_vale) com o
      // relogio ligado e "Ao sair do player" = home. A pagina do titulo e o
      // que mais estiver por cima fecham SECOS — quem anima e o quadro do
      // video encolhendo ate a pilula. Terminou o titulo: o fluxo de sempre.
      if (ajustes_saida_player_home() && ilhacart_vivo_seq() != vivoAntes) {
        if (detail_aberto()) detail_fechar_seco();
        if (vertudo_aberta()) vertudo_fechar_seco();
        if (menu_aberto()) menu_fechar();
        trocarTela(TELA_HOME);
        menu_definir_destino(MENU_INICIO);
        ilha_minimizar(fundoVoo[0] ? fundoVoo : NULL);
      } }
    }
  }

  cwRetidoSincronizar();
  step("routing");
  player_atualizar(dt, agora);
  step("player");
  // A barra por cima da pagina: o trailer do fundo fica mudo enquanto ela
  // esta aberta (detail_sob_menu). O pedido de barra da pagina e lido em
  // app_evento, no mesmo evento da ESQUERDA, e abre por cima dela.
  detail_sob_menu(detail_aberto() && menu_aberto());
  detail_atualizar(dt, agora);
  step("title");
  menu_atualizar(dt, agora);
  step("menu");
  // PÓS-REPRODUÇÃO. O proximo episodio reabre a busca de fonte com o id novo;
  // o titulo relacionado sai do player e abre o detalhe, que e onde o dono
  // escolhe se quer mesmo assistir.
  { int t = 0, e = 0;
    if (aguardandoFonte != 2 && posplay_pediu_episodio(&t, &e) && player_aberto())
      abrirProximoEpisodio(t,e,1);
  }
  { int i = posplay_pediu_titulo();
    if (i >= 0) {
      const CatItem *ci = cat_item(i);
      HomeItem it;
      player_encerrar();
      memset(&it, 0, sizeof it);
      it.indice = i;
      it.rect = (GfxRect){ NV_TELA_W * 0.5f - 124.0f, NV_TELA_H * 0.5f - 186.0f,
                           248.0f, 372.0f };
      it.arte   = ci ? (ci->poster[0] ? ci->poster : ci->backdrop) : NULL;
      it.titulo = ci ? ci->titulo : NULL;
      it.genero = ci ? ci->genero : NULL;
      it.meta   = ci ? ci->meta : NULL;
      // Mesma resolucao de "tmdb:<n>" do funil, sem o descarte da sessao
      // retida (o pos-reproducao nunca fez) nem a exigencia de arte.
      abrirTitulo(&it, 0, 0);
    } }

  vertudo_atualizar(dt, agora);
  step("see-all");
  ctx_atualizar(dt, agora);
  // Titulo escolhido na grade: abre o detalhe, como se tivesse vindo da home.
  { int idx = vertudo_pediu_abrir();
    if (idx >= 0) {
      const CatItem *ci = cat_item(idx);
      // A grade nao tem retangulo de origem para a transicao crescer a partir
      // dele: o card fica na tela que esta saindo. Entra centrado, do tamanho
      // de um cartaz — o detalhe cobre a tela em seguida de qualquer forma.
      HomeItem it;
      memset(&it, 0, sizeof it);
      it.indice = idx;
      it.rect = (GfxRect){ NV_TELA_W * 0.5f - 124.0f, NV_TELA_H * 0.5f - 186.0f,
                           248.0f, 372.0f };
      it.arte   = ci ? (ci->poster[0] ? ci->poster : ci->backdrop) : NULL;
      it.titulo = ci ? ci->titulo : NULL;
      it.genero = ci ? ci->genero : NULL;
      it.meta   = ci ? ci->meta : NULL;
      abrirTitulo(&it, 0, 1);
    } }
  switch (tela) {
    case TELA_EXPLORAR:   explorar_atualizar(dt, agora);   break;
    case TELA_BUSCA:      busca_atualizar(dt, agora);      break;
    case TELA_AJUSTES:    ajustes_atualizar(dt, agora);    break;
    default:              home_painel_aberto(spainel_aberto());
                          home_atualizar(dt, agora);       break;
  }
  // TRAILER NO DESTAQUE: so com a home na frente de tudo. A lista e a mesma
  // ordem de app_evento — o que come tecla antes da home tambem esta na
  // frente dela na tela.
  { const char *porque = homeTrailerBloqueio();
    home_trailer_topo_motivo(porque);
    home_trailer_passo(porque == NULL, dt, agora); }
  trailer_atualizar(agora);
  spainel_atualizar(dt, agora);
  dicascontrole_home_livre(app_home_recebe_teclas(), dt);
  dicascontrole_atualizar(dt, agora);
  avisos_atualizar(dt, agora);
  // Update check: only with the Home on screen; the card waits until nothing else holds the remote.
  if (app_na_home()) atualizacao_verificar();
  if (app_home_recebe_teclas()) atualizacao_mostrar_se_houver();
  atualizacao_atualizar(dt, agora);
  if(tela==TELA_ADDONS) addonsui_atualizar(dt, agora);
}

// O corpo do desenho de TELA. Saiu de app_desenhar para uma funcao propria por
// um motivo unico: os `return` daqui (login, escolha de perfil, estado vazio da
// home) impediam qualquer coisa de ser desenhada DEPOIS deles, e o painel de
// log tem de aparecer tambem nessas telas — que sao exatamente onde o app ja
// travou uma vez.
// CAMADAS DO PONTEIRO (ponteiro.h): cada folha ou modal que tem o teclado
// descarta, antes de se desenhar, os alvos de quem ficou por baixo — o
// ponteiro so pode focar o que as setas focariam. A pergunta e a mesma que o
// roteador de app_evento faz ("esta aberta?"), so que na ordem do desenho.
#define CAMADA_SE(aberta) do { if (aberta) ponteiro_camada(); } while (0)
static void desenharCtxDoPainel(Uint32 agora) {
  CAMADA_SE(ctx_aberto()
  );
  ctx_desenhar(agora);
}

// TUDO QUE FICA ATRAS DO PAINEL DE SALVOS: a tela, "Ver tudo", o cartaz com
// menu, o detalhe e o menu lateral. Funcao propria para spainel_fundo poder
// pinta-la direto ou uma vez so, dentro do FBO do fundo parado.
static void desenharAtrasDoPainel(void *ctx) {
  Uint32 agora = *(const Uint32 *)ctx;
  // "Ver tudo" cobre a tela de tras por completo (fundo opaco), entao a home
  // nao precisa ser desenhada por baixo — a mesma conta do detail_cobre_tela.
  if (!detail_cobre_tela() && !vertudo_aberta()) {
    switch (tela) {
      case TELA_EXPLORAR:   explorar_desenhar(agora);   break;
      case TELA_BUSCA:      busca_desenhar(agora);      break;
      case TELA_ADDONS:     addonsui_desenhar(agora);   break;
      case TELA_AJUSTES:    ajustes_desenhar(agora);    break;
      default:              home_desenhar(agora);       break;
    }
  }
  CAMADA_SE(vertudo_aberta());
  if (!detail_cobre_tela()) vertudo_desenhar(agora);
  // Com o painel de Salvos na tela o menu do cartaz e desenhado DEPOIS dele
  // (desenharTelas): e o painel que o abre, e por baixo ele ficaria sob o veu.
  if (!spainel_visivel() && !detail_aberto()) {
    CAMADA_SE(ctx_aberto());
    ctx_desenhar(agora);
  }
  CAMADA_SE(detail_aberto());
  detail_desenhar(agora);
  // Aberto de dentro da pagina do titulo, o menu vai POR CIMA dela.
  if (!spainel_visivel() && detail_aberto() && ctx_aberto()) {
    CAMADA_SE(1);
    ctx_desenhar(agora);
  }
  // A rail NAO existe na tela de detalhe do app web: ela e full-bleed e a
  // coluna de conteudo comeca em x=72, ou seja, DENTRO do que a rail ocuparia.
  // Com a rail por cima, o logo, o botao "Reproduzir" e a linha de duracao
  // ficavam cortados pela faixa preta de 144px — foi o primeiro defeito que
  // apareceu na captura do aparelho depois do port.
  // A rail some com o detalhe aberto (o web nao a tem nessa tela) e some
  // tambem quando `collapseSidebar` esta ligado, que e o estado do perfil do
  // dono. Recolhida ela nao ocupa largura nenhuma: o conteudo passa a comecar
  // em 104, e quem devolve esse x e ajustes_conteudo_x().
  // A guarda de `collapseSidebar` NAO entra aqui. Ela ja existe DENTRO do
  // menu_desenhar, e la ela pula so a RAIL FIXA — que e o correto: recolhida,
  // a barra nao ocupa largura, mas continua abrindo como CAMADA ao ganhar
  // foco, exatamente como o web faz.
  //
  // Com a guarda tambem neste ponto, o menu_desenhar nunca era chamado no
  // perfil do dono (collapseSidebar ligado): o menu abria, engolia as teclas
  // e nao desenhava nada. Ficava sem menu e sem caminho para os Ajustes — foi
  // o defeito relatado como "nao ta mostrando o menu e nao tem os ajustes".
  // Guarda repetida em dois lugares para a mesma regra: no de dentro ela
  // significa "nao pinte a faixa", no de fora significava "nao exista".
  // Com a pagina do titulo aberta, so a barra aberta POR CIMA dela
  // (menu_sobre), ate recolher; a rail fixa nao aparece na pagina.
  if (menu_visivel() && !trailerEscondeBarras() && (!detail_aberto() || menu_sobre())) {
    // Layout Dinamica: a pilula da barra fica no canto das telas do menu, no
    // lugar do titulo delas (que nao e desenhado: menu_pilula_titulo). Na
    // home some com a pagina rolada. Telas fora do menu (Addons, Social,
    // diagnosticos) tem titulo proprio nesse canto: la ela some na hora, e a
    // barra abre pelo ESQUERDA na borda e pela faixa do ponteiro.
    menu_pilula_mostrar(vertudo_aberta() || detail_aberto() ? -1.0f   // "Ver tudo"/colecao/pagina tem cabecalho proprio
                        : tela == TELA_HOME ? home_topo_fracao()
                        : ajustes_menu_topo() ? (tela == TELA_BUSCA ? 1.0f : -1.0f)   // #461: a barra no topo fechada mora na home e, em cima do campo, na Pesquisar
                        : (tela == TELA_EXPLORAR || tela == TELA_BUSCA ||
                           tela == TELA_AJUSTES) ? 1.0f : -1.0f);
    CAMADA_SE(menu_aberto());
    menu_desenhar(agora);
  }
  // Palco: o holofote escurece a home e a barra, nunca um menu ou a pagina.
  if (tela == TELA_HOME && !detail_aberto() && !vertudo_aberta() && !ctx_aberto() && !menu_aberto())
    home_holofote_desenhar(agora);
}

static void desenharTelas(Uint32 agora) {
  if (tela == TELA_LOGIN)          { login_desenhar(agora);     return; }
  if (tela == TELA_ESCOLHA_PERFIL) { perfilsel_desenhar(agora); return; }

  // A HOME PODE FICAR PRONTA DEPOIS DO ARRANQUE, e ate agora ninguem reparava.
  //
  // homePronta saia de home_iniciar() e nunca mais era reavaliada. Num pacote
  // COM arte prebaked ela nasce 1 e o defeito nao existe — que e o caso de todo
  // pacote que este projeto ja montou. Num pacote SEM arte (o distribuivel, e o
  // do alvo Tizen, onde o .wgt e read-only) ela nasce 0, o catalogo chega pelo
  // sync segundos depois, home_atualizar monta as fileiras — e o app segue
  // desenhando "Preparando seu catalogo..." para sempre, com 32 fileiras
  // prontas atras. MEDIDO no navegador: "[home] 32 fileiras vindas do catalogo"
  // no log, estado vazio na tela.
  if (!homePronta && home_tem_fileiras()) {
    homePronta = 1;
    printf("[app] catalogo chegou depois do arranque: home liberada\n");
    fflush(stdout);
  }

  // Estado vazio de verdade, em vez de uma tela preta que parece travamento.
  if (!homePronta && tela == TELA_HOME && !player_aberto() && !detail_aberto()) {
    GfxRect fundo = { 0, 0, NV_TELA_W, NV_TELA_H };
    TxtLinha t, sb;
    gfx_cor(fundo, 0.0f, NV_COR_FUNDO_R, NV_COR_FUNDO_G, NV_COR_FUNDO_B, 1.0f);
    // Opening screen with the app logo (logoapp.h).
    logoapp_marca((GfxRect){ (NV_TELA_W - 160.0f) * 0.5f, 260.0f, 160.0f, 160.0f }, 1.0f);
    t = txt_linha(TXT_TITULO2, "Preparando seu catálogo…", 255, 255, 255, 255);
    txt_desenhar(t, (NV_TELA_W - t.w) * 0.5f, 460.0f);
    sb = txt_linha(TXT_BODY,
                   sync_estado() == SYNC_RODANDO
                     ? "Buscando seus addons e o que você estava assistindo."
                     : "Se isto não sair daqui, confira seus addons na conta.",
                   160, 162, 170, 255);
    txt_desenhar(sb, (NV_TELA_W - sb.w) * 0.5f, 546.0f);
    if (menu_visivel()) menu_desenhar(agora);
    return;
  }

  // O player cobre tudo; desenhar o que esta atras dele e trabalho jogado fora
  // — a mesma conta que ja valia para o cartao de detalhe esticado.
  if (!player_aberto()) {
    // O FUNDO PARADO DO PAINEL DE SALVOS: com o painel inteiro na tela, tudo
    // que fica atras dele e pintado UMA vez num FBO, ja com o veu, e os quadros
    // seguintes desenham so a copia e o painel. Ver spainel_fundo em
    // salvospainel.c para a medida da C9 que motivou isto.
    //
    // SO NA HOME e so sem outra camada no meio: menu, cartaz com menu, "Ver
    // tudo" e detalhe mudam por baixo do painel ou pedem o proprio desenho. A
    // copia e refeita quando o catalogo troca (fileiras novas por baixo) e cai
    // assim que o painel comeca a fechar.
    { int podeParar = tela == TELA_HOME && !detail_aberto() && !vertudo_aberta() &&
                      (!ctx_aberto() || ctx_do_painel()) && !menu_aberto();
      spainel_fundo(podeParar, cat_revisao(), desenharAtrasDoPainel, &agora); }
    // Depois do menu: as duas camadas de "Salvos" escurecem a tela inteira e
    // tem de ficar por cima de tudo que a home desenhou, inclusive da rail.
    CAMADA_SE(spainel_aberto());
    if (spainel_visivel()) {
      spainel_desenhar(agora);
      desenharCtxDoPainel(agora);
    }
  }
  // BRILHO DA INTERFACE DO PLAYER (esmaecer.h): tudo daqui ate a ilha do player
  // multiplica a cor pelo fator (a legenda se isenta em player.c).
  if (player_aberto()) gfx_osd_mult = player_osd_brilho();
  // UI EM HDR (esmaecer.h): branco a 80% e veus mais densos com o video em
  // HDR/DV, legenda e tela do DV inclusive. Volta a 1 depois da tela do DV.
  if (player_aberto()) gfx_hdr_ui = player_ui_hdr();
  CAMADA_SE(player_aberto());
  player_desenhar(agora);
  CAMADA_SE(episodios_aberto());
  episodios_desenhar();
  CAMADA_SE(stream_folha_aberta());
  stream_folha_desenhar(agora);
  CAMADA_SE(faixas_aberta());
  faixas_desenhar(agora);
  // A ILHA DO RELOGIO DENTRO DO PLAYER (plrilha.h), por cima de todas as
  // camadas dele: a pilula da hora, os avisos e o que nasce dela (Audio,
  // Legendas, estilo, carregando, erro) — e a folha de Fontes, que cresce
  // dela (streams.c) e por isso nao a esconde mais.
  if (player_aberto()) {
    central_desenhar(agora); plrilha_desenhar(agora);
    if (episodios_aberto() && sinopse_aberta()) sinopse_desenhar();
  }
  gfx_osd_mult = 1.0f;
  // A TELA DO DOLBY VISION EM MKV (dvtela.h) por cima de TUDO do player, ilha
  // inclusive: ela cobre a troca do HDR10 pelo caminho do DV e esvai sobre o
  // filme. Sem o brilho do OSD (e tela, nao controle).
  if (player_aberto()) dvtela_desenhar(agora);
  gfx_hdr_ui = 1.0f;
}

// ONDE O RELOGIO DA ILHA CABE (ilha.h). Em toda tela de menu (Home, Explorar,
// Guia, Busca, Biblioteca, Perfil, Social, Add-ons, Agenda), no carrossel
// ampliado ("Ver tudo") e na pagina do titulo — pedido do dono (03/10): antes
// so a Home mostrava. Ele fica sempre na DIREITA. Nunca com uma camada de tela cheia na frente
// (explicadores, cartoes de
// atualizacao/crash/lembrete, menu de contexto, folhas de fontes/episodios/
// faixas): a pilula ficaria boiando sobre o veu de outra coisa. Os AVISOS da
// ilha nao passam por aqui — eles aparecem em qualquer tela fora do player.
static int spotVeuPronto;   // o veu do Spotlight ja esta na copia congelada
static int relogioCamadaAberta(void) {
  return atualizacao_aberta();
}
// FPS scenes need the Home to own the D-pad, not merely be underneath a modal.
int app_home_recebe_teclas(void) {
  return app_na_home() && !relogioCamadaAberta() &&
      !ctx_aberto() && !menu_aberto() && !spainel_aberto() && !vertudo_aberta() &&
      !central_aberta() && !ilha_modal_aberto() && !celb_aberto() && !spot_aberto() &&
      !registro_aberto() &&
      !avisos_aberto() && !teclado_aberto() && !texto_sistema_aberto() &&
      !faixas_aberta() && !episodios_aberto() && !stream_folha_aberta();
}

static int relogioCabe(void) {
  if (trailerEscondeBarras()) return 0;
  // Trailer tocando em QUALQUER tela (pagina do titulo inclusive): sem
  // relogio por cima do video (dono, 22/12). Com o menu aberto ele volta,
  // como na home.
  if (trailer_tocando() && !menu_aberto()) return 0;
  // AJUSTES NO GLASS UI (mockup de 03/10): o relogio fica no canto, em cima da
  // ilha de categorias — a tela nao tem mais titulo ali. Com folha, vinculo ou
  // teclado por cima ele some, como na home com um cartao na frente.
  if (tela == TELA_AJUSTES) return !menu_aberto() && ajustes_relogio_cabe();
  // BARRA DA APPLE TV ABERTA: o cabecalho do painel ja tem relogio; a ilha no
  // canto mostrava a mesma hora duas vezes (captura da TCL, 11:29 + 11:29).
  if (!menu_relogio_cabe()) return 0;
  // CARROSSEL DE TITULOS DA APPLE TV (cartao de vizinhos, sem expandir): sem
  // relogio (dono, 04/10). Ele volta, pela animacao da ilha, quando o cartao
  // estica para a pagina.
  if (detail_aberto() && detail_relogio_oculto()) return 0;
  if (tela == TELA_HOME) { if (!homePronta) return 0; }
  else if (tela != TELA_EXPLORAR && tela != TELA_BUSCA &&
           tela != TELA_ADDONS) return 0;
  // O MENU ABERTO NAO ESCONDE MAIS O RELOGIO (Glass UI, mockup "ilha" tela 1):
  // a ilha do menu nasce logo abaixo da do relogio, na mesma margem
  // (ilha_posicionar), e as duas formam a coluna da esquerda.
  if (ctx_aberto() || stream_folha_aberta() || faixas_aberta() || episodios_aberto()) return 0;
  if (relogioCamadaAberta()) return 0;
  return 1;
}


void app_desenhar(Uint32 agora) {
  relogioFocoValidar();
  if (bibclean_open_now()) { bibclean_draw(agora); return; }
  if (sizeguide_open_now()) { sizeguide_draw(agora); return; }
  if (layoutguide_open_now()) { layoutguide_draw(agora); return; }
  // COM O PAINEL DE LOG ABERTO A INTERFACE NAO E PINTADA.
  //
  // O painel e um cartao de tela quase cheia e opaco (alpha 0.94): pintar a
  // home por baixo dele seria uma SEGUNDA camada de tela cheia, e gfx.c ja
  // mediu que duas dessas derrubam a Mali-G71 da TV para ~40fps. Nada se perde
  // visualmente — nao ha nada visivel por baixo — e o que aparece na moldura de
  // 56px e a cor de limpeza do quadro, que o main.c ja pintou.
  //
  // As animacoes nao param por isso: elas avancam em app_atualizar, que
  // continua rodando. O video tambem continua tocando; o que ele perde e o furo
  // de alpha que o revela, entao o plano de video fica coberto enquanto o
  // painel esta em pe — que e o comportamento desejado para quem parou o app
  // para LER o log.
  // COM O SPOTLIGHT ASSENTADO O FUNDO CONGELA, como o do painel de Salvos
  // (spainel_fundo): a tela de tras e o veu sao pintados UMA vez no FBO do
  // snapshot e os quadros seguintes so copiam — uma camada de tela cheia a
  // menos por quadro (o veu) e a tela de tras inteira a menos. A copia e
  // refeita quando o catalogo muda e em 0,4 / 1,5 / 4 s, para a arte que
  // ainda chegava aparecer. Nada de congelar com video no ar (o PiP pinta o
  // furo) nem com o painel de Salvos, que usa o mesmo FBO.
  { static int pronto, refeitas, regCongelado;
    static unsigned revPronta;
    static Uint32 desde;
    static const Uint32 REFAZ[] = { 400, 1500, 4000 };
    int parar = !registro_aberto() && spot_cheio() && gfx_snap_ok() &&
                !player_aberto() && !spainel_visivel();
    spotVeuPronto = 0;
    if (!parar) { pronto = 0; refeitas = 0; }
    else if (revPronta != cat_revisao()) pronto = 0;
    else if (pronto && refeitas < 3 && SDL_GetTicks() - desde >= REFAZ[refeitas]) {
      pronto = 0; refeitas++;
    }
    if (parar && pronto) { gfx_snap_desenhar(); spotVeuPronto = 1; }
    else if (parar) {
      gfx_snap_comecar();
      gfx_sem_recorte();
      glClearColor(NV_COR_FUNDO_R, NV_COR_FUNDO_G, NV_COR_FUNDO_B, 1.0f);
      glClear(GL_COLOR_BUFFER_BIT);
      desenharTelas(agora);
      spot_veu();
      gfx_sem_recorte();
      gfx_snap_terminar();
      gfx_snap_desenhar();
      if (!refeitas) desde = SDL_GetTicks();
      pronto = 1; revPronta = cat_revisao();
      spotVeuPronto = 1;
    } else if (registro_aberto()) {
      // O PAINEL DE REGISTRO E VIDRO (03/10): a tela de tras e pintada UMA vez
      // no FBO do snapshot ao abrir e os quadros seguintes so copiam. Com o
      // video no ar (o furo do plano de video nao vai para a textura) ou sem
      // FBO, fica a cor de limpeza, como antes.
      if (!regCongelado && gfx_snap_ok() && !player_aberto()) {
        gfx_snap_comecar();
        gfx_sem_recorte();
        glClearColor(NV_COR_FUNDO_R, NV_COR_FUNDO_G, NV_COR_FUNDO_B, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT);
        desenharTelas(agora);
        gfx_sem_recorte();
        gfx_snap_terminar();
        regCongelado = 1;
      }
      if (regCongelado) gfx_snap_desenhar();
    } else desenharTelas(agora);
    if (!registro_aberto()) regCongelado = 0;
  }
  CAMADA_SE(atualizacao_aberta());
  if (!registro_aberto()) atualizacao_desenhar(agora);
  // A central so aparece com a pessoa DENTRO do app: no login e na escolha de
  // perfil nao ha para quem avisar, e o relogio do toast so comeca a contar
  // no primeiro quadro em que ele pode ser visto (ver avisos.c).
  // (perfilsel_concluido NAO serve de guarda: "Voltar: continuar como X" sai
  // da escolha com `sair`, nunca com `concluido`, e a central ficaria muda.)
  if (!registro_aberto() && !player_aberto() && sessao_logada() &&
      tela != TELA_LOGIN && tela != TELA_ESCOLHA_PERFIL)
    avisos_desenhar(agora);
  // A ILHA DO RELOGIO (ilha.h): mesmas guardas da central — com a pessoa
  // dentro do app. Com o player aberto quem fala e a ilha DO PLAYER
  // (plrilha.h, desenhada em desenharTelas): a mesma pilula, no mesmo canto,
  // com a hora e o "termina as" do titulo. No Guia ela vai para o topo direito
  // (o titulo do guia ocupa o esquerdo).
#ifndef HOME_CARGA_AVISO_MAX_MS
#define HOME_CARGA_AVISO_MAX_MS 20000u
#endif
  static int homeCarregando;
  static Uint32 homeConcluida;
  // O VOO DO PLAYER ATE A PILULA NAO DIVIDE A ILHA COM A CARGA DA HOME
  // (ilha_voo_silencio, tests/ilha_voo_cw.sh): calada enquanto voa e logo
  // depois do pouso; a carga que continuar no ar aparece em seguida.
  static IlhaVooSilencio vooSilencio;
  int vooCalado = ilha_voo_silencio(&vooSilencio, ilha_minimizando(), agora);
  if (tela == TELA_HOME && !detail_aberto() && vooCalado) {
    // Sem "Home carregada" atrasado depois do pouso por uma carga que acabou
    // durante o voo: a que ainda estiver no ar volta a contar no quadro seguinte.
    homeCarregando = 0; homeConcluida = 0;
    ilha_atividade_detalhes(NULL, NULL);
  }
  else if (tela == TELA_HOME && !detail_aberto()) {
    DescHomeCarga load; desc_home_carga(&load);
    // TETO DO AVISO: um catalogo que nunca responde (ou voltas que recomecam)
    // mantem `buscando` ligado e a pilula ficava em "Carregando fileiras…" com
    // a Home ja pronta. Passado o teto o aviso se encerra e a ilha volta ao relogio.
    if (load.ativo && load.ms > HOME_CARGA_AVISO_MAX_MS) load.ativo = 0;
    if (load.ativo) { homeCarregando = 1; homeConcluida = 0; }
    else if (homeCarregando) { homeCarregando = 0; homeConcluida = agora; }
    int concluida = homeConcluida && agora - homeConcluida < 1000u;
    if (load.ativo || concluida || ilha_modal_aberto()) {
      const char *stage = !load.ativo ? i18n("Home carregada") :
        load.fase == 2 ? i18n("Carregando fileiras…") : i18n("Sincronizando a Home…");
      IlhaAtvCarga carga = { NULL, load.ms, load.addonsProntos, load.addonsTotal, load.fileiras, load.falhas, load.ativo };
      ilha_atividade_detalhes(i18n("Carregamento da Home"), stage);
      ilha_atividade_carga(&carga);
      if (load.ativo) {
        char shortStatus[160];
        snprintf(shortStatus, sizeof shortStatus, "%s · %s", i18n("Carregando fileiras…"), i18n("Detalhes"));
        ilha_atividade(shortStatus, -1.0f);
      } else if (concluida) ilha_atividade(i18n("Home carregada"), -1.0f);
    } else ilha_atividade_detalhes(NULL, NULL);
  } else ilha_atividade_detalhes(NULL, NULL);
  if (!registro_aberto() && !player_aberto() && sessao_logada() &&
      tela != TELA_LOGIN && tela != TELA_ESCOLHA_PERFIL) {
    ilha_relogio_visivel(relogioCabe() && ajustes_relogio_ligado());
    ilha_posicionar(1);
    // O painel de Salvos que nasceu da pilula recolhe para ela (o retangulo
    // do quadro anterior) e, enquanto esta na tela, a cobre.
    { float ix = 0, iy = 0, iw = 0, ih = 0;
      int ok = ajustes_relogio_ligado() && ilha_rect(&ix, &iy, &iw, &ih);
      spainel_recolher_para(ok, ix, iy, iw, ih); }
    ilha_coberta(spainel_da_ilha() || atualizacao_cobre_ilha());
    ilha_desenhar(agora);
  }
  if (!registro_aberto()) {
    spot_desenhar(agora, spotVeuPronto);
  }
  if (!registro_aberto()) {
    celb_desenhar();
  }
  // O MEDIDOR DE DESEMPENHO (Ajustes > Desempenho desta TV) nao e mais camada
  // propria: e conteudo da ilha do relogio (ilha.c, plrilha.c; desempenho.h).
  CAMADA_SE(registro_aberto());
  registro_desenhar();
  // A ilha do relogio fica acima do painel de registro, no canto de sempre.
  if (registro_aberto() && sessao_logada()) {
    ilha_relogio_visivel(ajustes_relogio_ligado());
    ilha_posicionar(1);
    ilha_desenhar(agora);
  }
  // AS DICAS DO CONTROLE por ultimo, por cima de tudo: a dica abre o
  // componente DE VERDADE pelo caminho normal (spainel, Spotlight, Central
  // e o menu do cartaz ja foram desenhados acima) e esta camada so soma o
  // controle animado, a legenda e os pontinhos. O app continua desenhado
  // por baixo — sem FBO nem desfoque proprio (TV fraca).
  if (dicascontrole_visivel()) {
    CAMADA_SE(dicascontrole_ocupado());
    dicascontrole_desenhar(agora);
  }
}

int app_quer_sair(void) { return sair; }
int app_central_pode(void) {
  if (central_aberta()) return 1;   // o CH+ que fecha passa pelo mesmo caminho
  return tela != TELA_LOGIN && tela != TELA_ESCOLHA_PERFIL && login_concluido() &&
         perfilsel_concluido() && !registro_aberto() && !spot_aberto() &&
         !teclado_aberto() && !dicascontrole_ocupado();
}

void app_encerrar(void) {
  avisos_encerrar();   // saida limpa: apaga a marca de sessao viva
  if (fioFonteVivo) {
    // O encerramento acontece depois do laco de desenho: aqui podemos
    // aguardar o transporte para fechar player/AVPlay e os demais modulos em
    // ordem segura. Se ainda estiver RUNNING, invalida a resposta antes do
    // join; o worker so escreve seu proprio slot. A espera pode durar
    // ST_PRAZO_S quando a rede nao responde, e e uma limitacao de teardown,
    // nao um join bloqueante no fio de desenho durante a UI.
    if (atomic_load_explicit(&fonteJob.estado, memory_order_acquire) == FJOB_RUNNING) {
      novaGeracaoFonte();
      limparFontePendente();
    }
    pthread_join(fioFonte, NULL);
    fioFonteVivo = 0;
    addons_consulta_liberar(fonteJob.consulta); fonteJob.consulta = NULL;
    atomic_store_explicit(&fonteJob.estado, FJOB_IDLE, memory_order_release);
  }
  aguardandoFonte = 0;
  limparFonteVOD();
  player_encerrar();
  legsync_destruir();   // F05: join dos fios do AutoSync, depois do player
  video_encerrar();    // solta o nome LS2 antes do processo sumir (deploy mata sem aviso)
  ajustes_encerrar();
  explorar_encerrar();
  busca_encerrar();
  home_encerrar();
}
