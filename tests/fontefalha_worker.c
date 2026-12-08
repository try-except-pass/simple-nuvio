// Production source worker + policy, with only network/settings boundaries mocked.
#define _POSIX_C_SOURCE 200809L
#define SDL_MAIN_HANDLED
#include "../src/streams.c"
#include "stub_player_source_actions.h"
#include <assert.h>

static int nHttp, cancelar, trocar, errar, bloquearManual;
static int prioridadeTeste = 1, primeiraTeste;
static const char *qualidadeTeste = "Automatica";
static AddEstado estadoAddons = ADD_PRONTO;
static Stream substituta;
static char ultimoCab[512];

uint64_t perfis_sessao_geracao(void) { return 1; }
int perfis_sessao_atual(uint64_t geracao) { return geracao == 1; }
int perfis_sessao_travar(uint64_t geracao) { return geracao == 1; }
void perfis_sessao_destravar(void) {}
Uint32 SDL_GetTicks(void) { return 1000; }
AddEstado addons_estado(void) { return estadoAddons; }
int rede_url_final_tipo(const char *url, int seg, const char *const *cab,
                        char *fim, unsigned tam, int *status,
                        char *mime, unsigned mimeTam, long *corpo) {
  (void)seg; nHttp++;
  ultimoCab[0] = 0;
  if (cab && cab[0]) snprintf(ultimoCab, sizeof ultimoCab, "%s", cab[0]);
  snprintf(fim, tam, "%s", url);
  snprintf(mime, mimeTam, "video/mp4"); *status = 200; *corpo = 1024;
  if (trocar) stream_definir_lista(&substituta, 1);
  if (cancelar == 1) cancelar = 2;
  return !errar;
}
char *rede_baixar_st(const char *u, int s, const char *const *c, int *st) {
  (void)u; (void)s; (void)c; (void)st; assert(!"no HLS in fixture"); return NULL;
}
int naovideo_mime(const char *m, const char *u, long b) { (void)m; (void)u; (void)b; return 0; }
int naovideo_nome(const char *a, const char *b, int h, long t) {
  (void)a; (void)b; (void)h; (void)t; return 0;
}
long fontesmortas_idade(const Stream *s) {
  return bloquearManual && strstr(s->url, "/manual.mp4") ? 0 : -1;
}
int ajustes_fonte_escopo(void) { return 0; }
int ajustes_fonte_regex_modo(void) { return 0; }
int ajustes_fonte_usar_outros(void) { return 0; }
int ajustes_fonte_prioridade(void) { return prioridadeTeste; }
int ajustes_fonte_hdr(void) { return 1; }
int ajustes_fonte_manual(void) { return 0; }
int ajustes_fonte_idioma_audio(void) { return 0; }
const char *extras_idioma_original_de(const char *imdb, int serie) { (void)imdb; (void)serie; return ""; }
const char *extras_idioma_original_esperar(const char *i, int s, int p, int (*f)(void *), void *u) { (void)i; (void)s; (void)p; (void)f; (void)u; return ""; }
int ajustes_fonte_preparar(void) { return 1; }
int ajustes_fonte_precarregar(void) { return 1; }
int ajustes_buffer_preset(void) { return 0; }
int ajustes_cache_seek_mb(void) { return 0; }
int ajustes_fonte_conferir_varias(void) { return 0; }
int ajustes_fonte_tocar_conferindo(void) { return 0; }
static int memoriaNextConsultas;
int fontepref_escolher_lista_next(const char *id, const Stream *s, int n,
                                  int (*pode)(int,int,void *), void *ctx) {
  (void)id;(void)s;(void)n;(void)pode;(void)ctx;memoriaNextConsultas++;return -1;
}
int ajustes_fonte_primeira(void) { return prioridadeTeste == 3 || primeiraTeste; }
int ajustes_fonte_ordem_uso(void) { return 0; }
int ajustes_dolby_vision(void) { return 0; }
int ajustes_dolby_atmos(void) { return 0; }
int ajustes_dv_mkv(void) { return 0; }
int ajustes_tamanho_max_gb(void) { return 0; }
int ajustes_tamanho_min_gb(void) { return 0; }
int ajustes_selos_coloridos(void) { return 0; }
const char *ajustes_qualidade(void) { return qualidadeTeste; }
unsigned fonteregra_versao(void) { return 1; }
int fonteregra_grupo(const FonteRegraCfg *c, const char *nome, int plugin, const char *texto) {
  (void)c; (void)plugin; (void)texto;
  return bloquearManual && strstr(nome, "Blocked") ? -1 : 0;
}
int fonteregra_no_escopo(const FonteRegraCfg *c, int p) { (void)c; (void)p; return 1; }
int fonteregra_ordem_rank(const char *p) { (void)p; return 0; }
uint64_t badges_bit(const char *s) { return !strcmp(s, "co-x265") ? UINT64_C(1) : 0; }
uint64_t badges_detectar(const char *s) {
  return s && (strstr(s, "HEVC") || strstr(s, "hevc")) ? UINT64_C(1) : 0;
}
int badges_fonte_hdr_marca(uint64_t b) { (void)b; return -1; }
uint64_t streamfit_agora_ms(void) { return 0; }
void streamfit_foto(StreamfitFoto *s, uint64_t ms) { (void)ms; memset(s, 0, sizeof *s); }
StreamfitClasse streamfit_classificar(const StreamfitFoto *f, const char *u,
                                      uint64_t b, double d, StreamfitResultado *s) {
  (void)f; (void)u; (void)b; (void)d; memset(s, 0, sizeof *s); return 0;
}
int selospacote_ativo(void) { return -1; }
unsigned selospacote_versao(void) { return 1; }
int selospacote_casar(const char *const *p, int n, unsigned short *o, int m) {
  (void)p; (void)n; (void)o; (void)m; return 0;
}
void selospacote_colorido(int c) { (void)c; }
int selospacote_embutidos_ok(void) { return 0; }
const SeloFiltro *selospacote_filtro(unsigned short id) { (void)id; return NULL; }

static int foiCancelado(void *ctx) { (void)ctx; return cancelar == 2; }
static FonteFalhaConfig cfg(void) {
  FonteFalhaConfig c = {0}; c.addons = 1;
  for (int p = 0; p < 4; p++) { c.ordem[p] = p; c.limites[p] = 1; }
  c.nAddons = 2;
  fontefalha_addon_chave("https://addon-a.invalid/manifest.json", c.addon[0].chave, sizeof c.addon[0].chave);
  fontefalha_addon_chave("https://addon-b.invalid/manifest.json", c.addon[1].chave, sizeof c.addon[1].chave);
  c.addon[0].limite = c.addon[1].limite = 10;
  return c;
}
static Stream fonte(const FonteFalhaConfig *c, int addon, const char *hash, int arq) {
  Stream s = {0};
  snprintf(s.provedor, sizeof s.provedor, "Addon %c", 'A' + addon);
  snprintf(s.addonChave, sizeof s.addonChave, "%s", c->addon[addon].chave);
  snprintf(s.rotulo, sizeof s.rotulo, "1080p");
  snprintf(s.url, sizeof s.url, "https://addon.invalid/%s/%d.mp4", hash, arq);
  s.fileIdx = arq; s.addonOrdem = addon; s.altura = 1080;
  return s;
}
static void resetar(void) {
  prioridadeTeste = 1; primeiraTeste = 0; qualidadeTeste = "Automatica";
  nHttp = cancelar = trocar = errar = bloquearManual = 0;
  estadoAddons = ADD_PRONTO;
  memset(&substituta, 0, sizeof substituta);
  strcpy(substituta.url, "https://replacement.invalid/next.mp4");
}
static int verificar(FonteFalhaSessao *s, unsigned ger, int *idx, int *serv, char *url) {
  return stream_falha_verificar(s, ger, -1, foiCancelado, NULL, idx, serv, url, 4096);
}
// Audio no idioma pedido vai na frente na politica de falha, como no automatico antigo (dono, 2026-10-27).
static void audioOriginalPrimeiro(void) {
  resetar(); FonteFalhaConfig c = cfg();
  Stream l[] = {fonte(&c, 0, "italiano", 0), fonte(&c, 0, "ingles", 0)};
  snprintf(l[0].rotulo, sizeof l[0].rotulo, "1080p Italian");
  snprintf(l[1].rotulo, sizeof l[1].rotulo, "720p English");
  l[0].altura = 1080; l[1].altura = 720;
  snprintf(l[0].audioIdiomas, sizeof l[0].audioIdiomas, "it"); snprintf(l[1].audioIdiomas, sizeof l[1].audioIdiomas, "en");
  ling_local_audio("en");
  stream_definir_lista(l, 2);
  FonteFalhaSessao *s = fontefalha_sessao_nova(&c, 2, -1); assert(s);
  int idx, serv; char url[4096]; unsigned ger = stream_lista_geracao();
  assert(stream_falha_verificar(s, ger, -1, foiCancelado, NULL, &idx, &serv, url, sizeof url) == FONTEFALHA_PROXIMA);
  assert(idx == 0);   // a ordem da lista: a etiqueta de audio nao reordena (a conferencia em segundo plano decide depois)
  ling_local_audio("");
  fontefalha_sessao_liberar(s);
}
// NUVIO_GO: audio ORIGINAL ligado. Fonte que nao declara o audio nem entra na fila (nao conta no limite do add-on);
// nenhuma declara: acaba sem fonte e stream_sem_audio_original() avisa uma vez.
static void soAudioOriginal(void) {
  resetar(); FonteFalhaConfig c = cfg();
  Stream l[] = {fonte(&c, 0, "italiano", 0), fonte(&c, 0, "semtag", 0), fonte(&c, 0, "ingles", 0)};
  snprintf(l[0].rotulo, sizeof l[0].rotulo, "2160p Italian"); snprintf(l[0].audioIdiomas, sizeof l[0].audioIdiomas, "it");
  snprintf(l[1].rotulo, sizeof l[1].rotulo, "1080p BluRay");
  snprintf(l[2].rotulo, sizeof l[2].rotulo, "720p English"); snprintf(l[2].audioIdiomas, sizeof l[2].audioIdiomas, "en");
  l[0].altura = 2160; l[1].altura = 1080; l[2].altura = 720;
  ling_local_audio("~"); ling_definir_original("en");
  stream_definir_lista(l, 3);
  { FonteFalhaSessao *s = fontefalha_sessao_nova(&c, 3, -1); assert(s);
    int idx, serv; char url[4096], idioma[24]; unsigned ger = stream_lista_geracao();
    assert(stream_falha_verificar(s, ger, -1, foiCancelado, NULL, &idx, &serv, url, sizeof url) == FONTEFALHA_PROXIMA);
    assert(idx == 0 && nHttp == 1);   // a ordem da lista: a etiqueta nao reordena
    assert(!stream_sem_audio_original(idioma, sizeof idioma));
    // 2026-10-28: a lista inteira vai para a conferencia, na ordem; so a que DECLARA o original leva a marca
    { int fila[16], lemb = -2; unsigned g = 0; unsigned char orig[16];
      int nq = stream_sinc_fila(nv_perfil_sessao_ler(), &g, &lemb, fila, orig, 16);
      int ing = -1;
      assert(nq == 3);
      for (int q = 0; q < nq; q++) if (fila[q] == 2) ing = q;
      assert(ing >= 0 && orig[ing] == 1); }
    fontefalha_sessao_liberar(s); }
  resetar();
  // sem nenhuma que declare o ingles: a que NAO diz nada de audio serve (e a de outro idioma, nao)
  { Stream m[] = {fonte(&c, 0, "italiano", 0), fonte(&c, 0, "semtag", 0)};
    snprintf(m[0].rotulo, sizeof m[0].rotulo, "2160p Italian"); snprintf(m[0].audioIdiomas, sizeof m[0].audioIdiomas, "it");
    snprintf(m[1].rotulo, sizeof m[1].rotulo, "1080p BluRay");
    stream_definir_lista(m, 2);
    FonteFalhaSessao *s = fontefalha_sessao_nova(&c, 2, -1); assert(s);
    int idx, serv; char url[4096], idioma[24]; unsigned ger = stream_lista_geracao();
    assert(stream_falha_verificar(s, ger, -1, foiCancelado, NULL, &idx, &serv, url, sizeof url) == FONTEFALHA_PROXIMA);
    assert(idx == 1 && nHttp == 1);   // a ordem de qualidade de sempre (1080p BluRay vem antes da italiana sem altura); a etiqueta nao exclui
    assert(!stream_sem_audio_original(idioma, sizeof idioma));
    fontefalha_sessao_liberar(s); }
  resetar();
  // so ha fonte de outro idioma: nada e tentado e o app avisa e volta ao titulo
  { Stream m[] = {fonte(&c, 0, "italiano", 0)};
    snprintf(m[0].rotulo, sizeof m[0].rotulo, "2160p Italian"); snprintf(m[0].audioIdiomas, sizeof m[0].audioIdiomas, "it");
    stream_definir_lista(m, 1);
    FonteFalhaSessao *s = fontefalha_sessao_nova(&c, 1, -1); assert(s);
    int idx, serv; char url[4096], idioma[24]; unsigned ger = stream_lista_geracao();
    assert(stream_falha_verificar(s, ger, -1, foiCancelado, NULL, &idx, &serv, url, sizeof url) == FONTEFALHA_PROXIMA);
    assert(idx == 0 && nHttp == 1);   // a etiqueta nao exclui: o arquivo e que diz (a conferencia le as faixas)
    assert(!stream_sem_audio_original(idioma, sizeof idioma));
    fontefalha_sessao_liberar(s); }
  ling_local_audio(""); ling_definir_original("");
}
static void decoderAprendido(void) {
  resetar(); FonteFalhaConfig c = cfg();
  Stream l[] = {fonte(&c, 0, "same-movie", 0), fonte(&c, 0, "same-movie", 1), fonte(&c, 1, "other-4k", 0)};
  for (int i = 0; i < 3; i++) {
    l[i].altura = i == 1 ? 1080 : 2160;
    snprintf(l[i].rotulo, sizeof l[i].rotulo, "%dp HEVC", l[i].altura);
  }
  stream_definir_lista(l, 3);
  FonteFalhaSessao *s = fontefalha_sessao_nova(&c, 3, 0); assert(s);
  int idx, serv; char url[4096]; unsigned ger = stream_lista_geracao();
  assert(stream_falha_verificar(s, ger, 0, foiCancelado, NULL, &idx, &serv, url, sizeof url) == FONTEFALHA_PROXIMA);
  assert(idx == 0 && serv == -1 && nHttp == 1);
  // a conferencia de sincronia le a fila por aqui: este caminho tem de deixa-la pronta (era vazia: nunca trocava)
  { int fila[16], lemb = -2; unsigned g = 0; unsigned char orig[16];
    assert(stream_sinc_fila(nv_perfil_sessao_ler(), &g, &lemb, fila, orig, 16) >= 1 && g == ger && fila[0] == 0); }
  fontefalha_marcar_aberta(s);
  stream_automatico_erro_decoder(idx, 4005, 0);
  // Initial explicit choice is allowed; after a real video decoder failure,
  // do not try another source of the unsupported 4K family. Lower HEVC can play.
  assert(stream_falha_verificar(s, ger, 0, foiCancelado, NULL, &idx, &serv, url, sizeof url) == FONTEFALHA_PROXIMA);
  assert(idx == 1 && serv == -1 && nHttp == 2);
  assert(stream_falha_verificar(s, ger, 0, foiCancelado, NULL, &idx, &serv, url, sizeof url) == FONTEFALHA_FIM);
  assert(nHttp == 2 && fontefalha_tentativas(s) == 2);
  fontefalha_sessao_liberar(s);
}
// A fila da conferencia de sincronia so tem o que os filtros do dono deixam o automatico tocar. O Poderoso Chefao
// (2026-10-28) trocou para um 2160p com TrueHD que os filtros recusam: o retrato saia de antes do fontefiltro_permite.
static void sincRespeitaFiltro(void) {
  resetar(); FonteFalhaConfig c = cfg();
  c.filtro.excluir[FONTEFILTRO_RESOLUCAO] = fontefiltro_valores(FONTEFILTRO_RESOLUCAO, "2160p");
  assert(c.filtro.excluir[FONTEFILTRO_RESOLUCAO]);
  Stream l[] = {fonte(&c, 0, "hd-a", 0), fonte(&c, 0, "uhd", 0), fonte(&c, 0, "hd-b", 0)};
  for (int i = 0; i < 3; i++) {
    l[i].altura = i == 1 ? 2160 : 1080;
    snprintf(l[i].rotulo, sizeof l[i].rotulo, "%dp", l[i].altura);
    l[i].filtro.valores[FONTEFILTRO_RESOLUCAO] = fontefiltro_valores(FONTEFILTRO_RESOLUCAO, i == 1 ? "2160p" : "1080p");
  }
  stream_definir_lista(l, 3);
  FonteFalhaSessao *s = fontefalha_sessao_nova(&c, 3, -1); assert(s);
  int idx, serv; char url[4096]; unsigned ger = stream_lista_geracao();
  assert(stream_falha_verificar(s, ger, -1, foiCancelado, NULL, &idx, &serv, url, sizeof url) == FONTEFALHA_PROXIMA);
  assert(idx != 1);   // o filtro ja valia para a escolha
  { int fila[16], lemb = -2; unsigned g = 0; unsigned char orig[16];
    int n = stream_sinc_fila(nv_perfil_sessao_ler(), &g, &lemb, fila, orig, 16);
    assert(n == 2);   // a 2160p que o filtro recusa nao entra: antes eram 3
    for (int q = 0; q < n; q++) assert(fila[q] == 0 || fila[q] == 2); }
  fontefalha_sessao_liberar(s);
}
// A ETIQUETA DE AUDIO NAO REORDENA (dono, 2026-10-28): a sem etiqueta do primeiro add-on abre antes da que diz ter o
// original de um add-on mais abaixo. Quem tem o audio original e decidido depois, em segundo plano.
static void classeAntesDoAddon(void) {
  resetar(); FonteFalhaConfig c = cfg();
  Stream l[] = {fonte(&c, 0, "semtag-a", 0), fonte(&c, 1, "ingles-b", 0), fonte(&c, 0, "ingles-a", 0)};
  snprintf(l[0].rotulo, sizeof l[0].rotulo, "1080p BluRay");
  snprintf(l[1].rotulo, sizeof l[1].rotulo, "1080p English"); snprintf(l[1].audioIdiomas, sizeof l[1].audioIdiomas, "en");
  snprintf(l[2].rotulo, sizeof l[2].rotulo, "720p English"); snprintf(l[2].audioIdiomas, sizeof l[2].audioIdiomas, "en");
  ling_local_audio("~"); ling_definir_original("en");
  stream_definir_lista(l, 3);
  { FonteFalhaSessao *s = fontefalha_sessao_nova(&c, 3, -1); assert(s);
    int idx, serv; char url[4096]; unsigned ger = stream_lista_geracao();
    assert(stream_falha_verificar(s, ger, -1, foiCancelado, NULL, &idx, &serv, url, sizeof url) == FONTEFALHA_PROXIMA);
    assert(idx == 0);   // a primeira da ordem, com ou sem etiqueta
    fontefalha_sessao_liberar(s); }
  ling_local_audio(""); ling_definir_original("");
}
static void geracaoECancelamento(void) {
  for (int modo = 0; modo < 2; modo++) {
    resetar(); FonteFalhaConfig c = cfg();
    Stream l[] = {fonte(&c, 0, "hash-a", 0), fonte(&c, 1, "hash-b", 0)};
    stream_definir_lista(l, 2);
    FonteFalhaSessao *viva = fontefalha_sessao_nova(&c, 3, -1); assert(viva);
    FonteFalhaSessao *worker = fontefalha_sessao_clonar(viva); assert(worker);
    unsigned ger = stream_lista_geracao(); int idx = 99, serv = 99; char url[4096] = "old";
    if (modo == 0) trocar = 1; else cancelar = 1;
    assert(verificar(worker, ger, &idx, &serv, url) == FONTEFALHA_FIM);
    assert(nHttp == 1 && idx == -1 && serv == -1 && !url[0]);
    assert(fontefalha_tentativas(viva) == 0 && "cancelled clone must not consume live playback budget");
    if (modo == 0) {
      assert(!stream_falha_aplicar(0, ger, -1, "https://stale.invalid/old.mp4"));
      assert(!strcmp(stream_item(0)->url, substituta.url) && stream_item(0)->debridServico == 0);
    }
    fontefalha_sessao_liberar(worker); fontefalha_sessao_liberar(viva);
  }
}
static void addonIndependente(void) {
  resetar(); FonteFalhaConfig c = cfg();
  c.addon[0].limite = 1; c.addon[1].limite = 2;
  Stream l[] = {fonte(&c, 1, "", 0), fonte(&c, 0, "", 0), fonte(&c, 0, "", 0), fonte(&c, 1, "", 0)};
  for (int i = 0; i < 4; i++) snprintf(l[i].url, sizeof l[i].url, "https://addon.invalid/%d.mp4", i);
  strcpy(l[1].cabecalhos, "Referer: https://addon-a.invalid/");
  stream_definir_lista(l, 4);
  FonteFalhaSessao *s = fontefalha_sessao_nova(&c, 15, -1); assert(s);
  int idx, serv; char url[4096]; unsigned ger = stream_lista_geracao();
  const int esperado[] = {1, 0, 3};
  for (int i = 0; i < 3; i++) {
    assert(verificar(s, ger, &idx, &serv, url) == FONTEFALHA_PROXIMA && idx == esperado[i] && serv == -1);
    if (i == 0) assert(!strcmp(ultimoCab, l[1].cabecalhos));
    fontefalha_marcar_aberta(s);
  }
  assert(verificar(s, ger, &idx, &serv, url) == FONTEFALHA_FIM);
  assert(nHttp == 3 && fontefalha_tentativas(s) == 3);
  fontefalha_sessao_liberar(s);
}
static void buscaParcial(void) {
  resetar(); FonteFalhaConfig c = cfg();
  Stream l = fonte(&c, 0, "hash-a", 0); stream_definir_lista(&l, 1);
  FonteFalhaSessao *s = fontefalha_sessao_nova(&c, 3, -1); assert(s);
  int idx, serv; char url[4096]; unsigned ger = stream_lista_geracao();
  estadoAddons = ADD_BUSCANDO; errar = 1;
  assert(verificar(s, ger, &idx, &serv, url) == FONTEFALHA_ESPERAR && nHttp == 1);
  // Final completion: the link already tried is not tried again.
  estadoAddons = ADD_PRONTO; errar = 0;
  assert(verificar(s, ger, &idx, &serv, url) == FONTEFALHA_FIM && nHttp == 1);
  fontefalha_sessao_liberar(s);
}
static void escolhaManual(void) {
  resetar(); FonteFalhaConfig c = cfg();
  c.addon[0].limite = c.addon[1].limite = 1;
  Stream l[] = {fonte(&c, 1, "hash-b", 2), fonte(&c, 0, "", 0), fonte(&c, 0, "", 0)};
  strcpy(l[1].url, "https://addon.invalid/manual.mp4");
  strcpy(l[2].url, "https://addon.invalid/excluded.mp4");
  strcpy(l[1].provedor, "Blocked manual"); strcpy(l[2].provedor, "Blocked other");
  strcpy(l[1].cabecalhos, "Referer: https://chosen.invalid/");
  stream_definir_lista(l, 3); bloquearManual = 1;
  FonteFalhaSessao *s = fontefalha_sessao_nova(&c, 3, 1); assert(s);
  int idx, serv; char url[4096]; unsigned ger = stream_lista_geracao();
  // Explicit selection bypasses automatic filters only for this row, and is
  // the first link.
  assert(stream_falha_verificar(s, ger, 1, foiCancelado, NULL, &idx, &serv, url, sizeof url) == FONTEFALHA_PROXIMA);
  assert(idx == 1 && serv == -1 && nHttp == 1);
  assert(!strcmp(ultimoCab, l[1].cabecalhos) && fontefalha_tentativas(s) == 1);
  fontefalha_marcar_aberta(s);
  assert(verificar(s, ger, &idx, &serv, url) == FONTEFALHA_PROXIMA && idx == 0 && serv == -1);
  assert(verificar(s, ger, &idx, &serv, url) == FONTEFALHA_FIM);
  assert(nHttp == 2 && fontefalha_tentativas(s) == 2);
  fontefalha_sessao_liberar(s);
}
static void ordemSemPrioridade(void) {
  for (int priority = 0; priority < 4; priority++) {
    resetar(); primeiraTeste = 1; prioridadeTeste = priority; qualidadeTeste = "1080p";
    FonteFalhaConfig c = cfg();
    Stream list[2] = {fonte(&c, 0, "hash-first", 0), fonte(&c, 0, "hash-second", 1)};
    list[0].altura = 2160;
    strcpy(list[0].rotulo, "First from AIOStreams");
    strcpy(list[1].rotulo, "1080p REMUX higher local preference");
    stream_definir_lista(list, 2);
    FonteFalhaSessao *s = fontefalha_sessao_nova(&c, 15, -1); assert(s);
    int index = -1, service = -1; char url[4096];
    assert(verificar(s, stream_lista_geracao(), &index, &service, url) == FONTEFALHA_PROXIMA);
    assert(index == (priority == 3 ? 0 : 1));
    assert(nHttp == 1);
    fontefalha_sessao_liberar(s);
    if (priority == 3) {
      memoriaNextConsultas = 0;
      StreamPreparo *prepared = stream_preparo_criar_alvo(list, 2, 1, "tt123:1:2");
      assert(prepared && prepared->nc == 2 && prepared->candidatas[0].indice == 0);
      assert(!memoriaNextConsultas); // No remembered source overrides the current order.
      Stream result;
      assert(stream_preparo_resolver(prepared, foiCancelado, NULL, &result, &index, NULL) == 1);
      assert(index == 0);
      prioridadeTeste = 0;
      assert(!stream_preparo_contexto_atual(prepared)); // Old preparation cannot survive a mode change.
      prioridadeTeste = 3;
      stream_preparo_liberar(prepared);
      // Explicit selection in Sources must still play the source the user tapped.
      s = fontefalha_sessao_nova(&c, 15, -1); assert(s);
      assert(stream_falha_verificar(s, stream_lista_geracao(), 1, foiCancelado, NULL,
                                   &index, &service, url, sizeof url) == FONTEFALHA_PROXIMA);
      assert(index == 1); fontefalha_sessao_liberar(s);
      // A profile's disallowed add-on cannot win just because it was first.
      bloquearManual = 1; strcpy(list[0].provedor, "Blocked addon");
      stream_definir_lista(list, 2);
      s = fontefalha_sessao_nova(&c, 15, -1); assert(s);
      assert(verificar(s, stream_lista_geracao(), &index, &service, url) == FONTEFALHA_PROXIMA);
      assert(index == 1); fontefalha_sessao_liberar(s);
    }
  }
  resetar();
  puts("add-on order worker: PASS (soft cap bypass, existing priorities, manual pick, add-on eligibility)");
}
int main(int argc, char **argv) {
  assert(argc == 2 && "runner supplies an isolated preference directory");
  decoderAprendido(); sincRespeitaFiltro(); classeAntesDoAddon(); audioOriginalPrimeiro(); soAudioOriginal();
  geracaoECancelamento(); addonIndependente(); buscaParcial(); escolhaManual();
  ordemSemPrioridade();
  stream_definir_lista(NULL, 0);
  puts("fontefalha worker: PASS (limits, generation, cancellation, addon order, partial search, manual selection)");
  return 0;
}
