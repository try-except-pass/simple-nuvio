// video.h on libmpv, for the Windows build. The track lists, their MKV matching
// and the automatic audio choice are the TV's own code (video_faixas.inc); this
// file only plays the role the uMS pipeline plays on webOS.
//
// mpv draws with its render API into one texture in the app's GL context, and
// nv_win_present() puts that texture under the UI's transparent hole.
//
// The cache, reconnect, decoding and tone-mapping options come from NuvioDesktop
// (composeApp/src/desktopMain/native/windows/player_bridge.cpp, GPL-3.0).
#ifdef NV_WINDOWS
#include "inicio.h"
#include "video.h"
#include "ajustes.h"
#include "audioescolha.h"
#include "audioinfo.h"
#include "capmkv.h"
#include "faixasmkv.h"
#include "idioma.h"
#include "legenda.h"
#include "linguas.h"
#include "marco.h"
#include "mkv.h"
#include "mkvass.h"
#include "rede.h"
#include "velocidade.h"
#include "video_dvretry.h"
#include "win/window.h"
#include <GLES2/gl2.h>
#include <GLES3/gl3.h>
#include <SDL2/SDL.h>
#include <mpv/client.h>
#include <mpv/render_gl.h>
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>

static int audioAoCarregar = -1, legAoCarregar = -1;
#include "select.h"
#include "video_faixas.inc"

static mpv_handle *mpv;
static mpv_render_context *rc;
static SDL_atomic_t quadroNovo;

static int ativo, pronto, falhou, terminou, pausado, pausaVista, cacheOcioso;
static Uint32 bufferandoDesde;
static double posSeg, durSeg, cacheFim, posAoCarregar;
static int vidW, vidH, vidAtmos, perdidos;
static char vidHdr[24] = "none", gama[24], erroTexto[96];
static int httpStatus, velPedida = VEL_NORMAL, fonteMp4, ehMkv, mkvPendente;
static int64_t entrada;               // playlist_entry_id of the current load
static unsigned sessao;
static char cabsHttp[512];
static int idAud[NV_FAIXA_MAX], idLeg[NV_FAIXA_MAX];   // mpv track ids
static char langLeg[NV_FAIXA_MAX][8];                  // mpv language, for a failed probe
static VideoLegendaEstilo estilo;
static int temEstilo;

// Destination in 1920x1080 layout units.
static int janX, janY, janW = 1920, janH = 1080;
// The video texture mpv renders into.
static GLuint vtex, vfbo;
static int texW, texH, temQuadro, redesenhar;

static void prop(const char *nome, const char *valor) {
  mpv_set_property_string(mpv, nome, valor);
}
static void propF(const char *nome, double v) {
  mpv_set_property_async(mpv, 0, nome, MPV_FORMAT_DOUBLE, &v);
}

static void acordarRender(void *u) { (void)u; SDL_AtomicSet(&quadroNovo, 1); }
static void *glProc(void *u, const char *nome) { (void)u; return SDL_GL_GetProcAddress(nome); }

static int iniciar(void) {
  static const char *const OPCOES[][2] = {
    { "config", "no" }, { "terminal", "no" }, { "ytdl", "no" }, { "load-scripts", "no" },
    { "input-default-bindings", "no" }, { "idle", "yes" }, { "keep-open", "yes" },
    { "vo", "libmpv" },
    // Zero-copy when the GL interop loads, copy-back or software otherwise.
    { "hwdec", "auto" }, { "hwdec-codecs", "all" },
    // The app picks and draws subtitles; mpv only draws a track when asked.
    { "sid", "no" }, { "sub-auto", "no" }, { "audio-file-auto", "no" },
    { "audio-fallback-to-null", "yes" }, { "volume-max", "100" },
    { "tone-mapping", "bt.2390" },
    { "demuxer-max-bytes", "150MiB" }, { "demuxer-max-back-bytes", "50MiB" },
    { "demuxer-seekable-cache", "yes" }, { "network-timeout", "20" },
    // For ffmpeg's own HTTP; plain http(s) uses mpv's curl stream, which retries by itself.
    { "stream-lavf-o", "reconnect=1,reconnect_streamed=1,reconnect_on_network_error=1,"
                       "reconnect_on_http_error=%23%408,429,500,502,503,504,reconnect_delay_max=15" },
  };
  static const struct { const char *nome; mpv_format f; } OBS[] = {
    { "time-pos", MPV_FORMAT_DOUBLE }, { "duration", MPV_FORMAT_DOUBLE },
    { "demuxer-cache-time", MPV_FORMAT_DOUBLE }, { "demuxer-cache-idle", MPV_FORMAT_FLAG },
    { "pause", MPV_FORMAT_FLAG }, { "paused-for-cache", MPV_FORMAT_FLAG },
    { "eof-reached", MPV_FORMAT_FLAG }, { "video-params/w", MPV_FORMAT_INT64 },
    { "video-params/h", MPV_FORMAT_INT64 }, { "video-params/gamma", MPV_FORMAT_STRING },
    { "frame-drop-count", MPV_FORMAT_INT64 },
  };
  size_t i;
  const char *v;
  if (mpv) return 1;
  if (!SDL_GL_GetCurrentContext()) return 0;
  mpv = mpv_create();
  if (!mpv) return 0;
  for (i = 0; i < sizeof OPCOES / sizeof *OPCOES; i++)
    mpv_set_option_string(mpv, OPCOES[i][0], OPCOES[i][1]);
  // Test and troubleshooting overrides (no audio device in a headless session).
  if ((v = getenv("NUVIO_MPV_AO")) && *v) mpv_set_option_string(mpv, "ao", v);
  if ((v = getenv("NUVIO_MPV_HWDEC")) && *v) mpv_set_option_string(mpv, "hwdec", v);
  mpv_request_log_messages(mpv, "warn");
  if (mpv_initialize(mpv) < 0) goto falha;
  {
    mpv_opengl_init_params gl = { glProc, NULL };
    mpv_render_param p[] = { { MPV_RENDER_PARAM_API_TYPE, MPV_RENDER_API_TYPE_OPENGL },
                             { MPV_RENDER_PARAM_OPENGL_INIT_PARAMS, &gl }, { 0 } };
    if (mpv_render_context_create(&rc, mpv, p) < 0) goto falha;
  }
  mpv_render_context_set_update_callback(rc, acordarRender, NULL);
  for (i = 0; i < sizeof OBS / sizeof *OBS; i++) mpv_observe_property(mpv, 0, OBS[i].nome, OBS[i].f);
  mkvass_aceitar_imagem(1);   // the app draws PGS, as on the TV
  printf("[video] libmpv ready\n");
  return 1;
falha:
  printf("[video] libmpv failed to start\n");
  mpv_terminate_destroy(mpv);
  mpv = NULL;
  rc = NULL;
  return 0;
}

int video_iniciar(void) { return iniciar(); }
int video_iniciar_auto(void) { return iniciar(); }
int video_registro_negado(void) { return 0; }
int video_luna(const char *uri, const char *carga, void (*cb)(const char *, void *), void *ctx) {
  (void)uri; (void)carga; (void)cb; (void)ctx; return 0;
}

// --- MKV header probe --------------------------------------------------------
// The thread only reads the network; video_bombear applies the result.
typedef struct {
  unsigned sessao;
  char url[4096];
  MkvFaixa fx[MKV_MAX_FAIXAS];
  MkvCap caps[MKV_MAX_CAPS];
  int n, nCaps;
} Sonda;
static void *sondaPronta;      // Sonda *, handed from the thread to the main loop
static pthread_mutex_t sondaTrava = PTHREAD_MUTEX_INITIALIZER;   // one slot: a slow old probe must not replace a newer result
static unsigned sondaSessao;   // session of the probe still running, 0 = none

static void *sondar(void *u) {
  Sonda *s = u;
  s->n = mkvLerFaixas(s->url, s->fx, s->caps, &s->nCaps);
  pthread_mutex_lock(&sondaTrava);
  if (sondaPronta && (int)(((Sonda *)sondaPronta)->sessao - s->sessao) > 0) free(s);   // the slot holds a newer session
  else { free(sondaPronta); sondaPronta = s; }
  pthread_mutex_unlock(&sondaTrava);
  return NULL;
}

int video_mkv_sondado(void) {
  if (!video_url_atual()[0] || fonteMp4) return 2;
  return mkvPendente || sondaSessao == sessao ? 0 : 1;
}

void video_sondar_mkv_agora(void) {
  pthread_t t;
  Sonda *s;
  if (!mkvPendente || !video_url_atual()[0]) return;
  mkvPendente = 0;
  s = calloc(1, sizeof *s);
  if (!s) return;
  s->sessao = sessao;
  snprintf(s->url, sizeof s->url, "%s", video_url_atual());
  sondaSessao = sessao;
  if (pthread_create(&t, NULL, sondar, s)) { sondaSessao = 0; free(s); }
  else pthread_detach(t);
}

static void aplicarSonda(void) {
  Sonda *s;
  int i;
  pthread_mutex_lock(&sondaTrava);
  s = sondaPronta; sondaPronta = NULL;
  pthread_mutex_unlock(&sondaTrava);
  if (!s) return;
  if (s->sessao == sessao) {
    sondaSessao = 0;
    mkvAplicarCapitulos(s->caps, s->nCaps);
    if (s->n > 0) {
      int casou = mkvAplicarLegendas(s->fx, s->n);
      nLeg = faixasmkv_acrescentar_texto(faixaLeg, nLeg, NV_FAIXA_MAX, s->fx, s->n);
      nLeg = faixasmkv_acrescentar_imagem(faixaLeg, nLeg, NV_FAIXA_MAX, s->fx, s->n);
      printf("[mkv] %d legendas ganharam idioma\n", casou);
    } else {
      // No header (network): keep what mpv knows about the languages.
      for (i = 0; i < nLeg; i++)
        if (!faixaLeg[i].idioma[0] && faixaLeg[i].numero >= 0) {
          snprintf(faixaLeg[i].idioma, sizeof faixaLeg[i].idioma, "%s", langLeg[i]);
          rotularLegenda(&faixaLeg[i]);
        }
    }
    fflush(stdout);
  }
  free(s);
}

// --- tracks ------------------------------------------------------------------
static const mpv_node *campo(const mpv_node *m, const char *chave) {
  int i;
  if (m->format != MPV_FORMAT_NODE_MAP) return NULL;
  for (i = 0; i < m->u.list->num; i++)
    if (!strcmp(m->u.list->keys[i], chave)) return &m->u.list->values[i];
  return NULL;
}
static const char *campoTexto(const mpv_node *m, const char *chave) {
  const mpv_node *c = campo(m, chave);
  return c && c->format == MPV_FORMAT_STRING ? c->u.string : "";
}
static int64_t campoNum(const mpv_node *m, const char *chave) {
  const mpv_node *c = campo(m, chave);
  return c && c->format == MPV_FORMAT_INT64 ? c->u.int64 : 0;
}

// The TV reports two-letter codes ("en", "pt"); containers mostly tag with three.
static void idiomaTv(const char *l, char *dst, size_t tam) {
  static const char *const CURTOS[] = {
    "pt","en","es","fr","de","it","ja","ko","zh","ru","ar","hi","nl","sv","no","da","fi","pl","tr",
    "he","th","cs","el","hu","ro","uk","vi","id","hr","bg","sk","sr","bs","sl","et","lv","lt","ca",
    "eu","gl","is","fa","ms","tl" };
  size_t i;
  dst[0] = 0;
  if (!*l || !strcasecmp(l, "und")) return;
  if (strlen(l) == 3 && strcasecmp(l, "pob") && strcasecmp(l, "hbs"))
    for (i = 0; i < sizeof CURTOS / sizeof *CURTOS; i++)
      if (ling_casa(l, CURTOS[i])) { snprintf(dst, tam, "%s", CURTOS[i]); return; }
  snprintf(dst, tam, "%s", l);
}

static void lerFaixas(void) {
  mpv_node raiz;
  int i, nSub = 0;
  nAudio = nLeg = 0; vidAtmos = 0; audioAtual = 0; legAtual = -1;
  if (mpv_get_property(mpv, "track-list", MPV_FORMAT_NODE, &raiz) < 0) return;
  for (i = 0; raiz.format == MPV_FORMAT_NODE_ARRAY && i < raiz.u.list->num; i++) {
    const mpv_node *t = &raiz.u.list->values[i];
    const char *tipo = campoTexto(t, "type"), *codec = campoTexto(t, "codec");
    const char *perfil = campoTexto(t, "codec-profile");
    const mpv_node *externo = campo(t, "external");
    VideoFaixa *f;
    if (externo && externo->format == MPV_FORMAT_FLAG && externo->u.flag) continue;
    if (!strcmp(tipo, "audio") && nAudio < NV_FAIXA_MAX) {
      int atmos = SDL_strstr(perfil, "Atmos") != NULL;
      f = &faixaAudio[nAudio];
      memset(f, 0, sizeof *f);
      f->numero = nAudio;
      f->stream_index = f->stream_id = -1;
      idiomaTv(campoTexto(t, "lang"), f->idioma, sizeof f->idioma);
      // DTS-HD only shows in the profile; the DTS checks read the codec string.
      snprintf(f->codec, sizeof f->codec, "%s", !strcmp(codec, "dts") && *perfil ? perfil : codec);
      f->canais = (int)campoNum(t, "demux-channel-count");
      snprintf(f->nome, sizeof f->nome, "%s", campoTexto(t, "title"));
      rotularAudio(f, f->codec, atmos ? "ATMOS" : "", f->canais);
      vidAtmos |= atmos;
      idAud[nAudio++] = (int)campoNum(t, "id");
    } else if (!strcmp(tipo, "sub") && nLeg < NV_FAIXA_MAX) {
      f = &faixaLeg[nLeg];
      memset(f, 0, sizeof *f);
      f->numero = nSub++;
      f->ordinalMkv = -1;
      f->stream_index = f->stream_id = -1;
      idiomaTv(campoTexto(t, "lang"), langLeg[nLeg], sizeof langLeg[0]);
      // In MKV the language comes from the header probe, as on the TV.
      if (!ehMkv) snprintf(f->idioma, sizeof f->idioma, "%s", langLeg[nLeg]);
      snprintf(f->nome, sizeof f->nome, "%s", campoTexto(t, "title"));
      rotularLegenda(f);
      idLeg[nLeg++] = (int)campoNum(t, "id");
    }
  }
  mpv_free_node_contents(&raiz);
  printf("[video] faixas: audio=%d legenda=%d atmos=%d\n", nAudio, nLeg, vidAtmos);
  fflush(stdout);
}

void video_escolher_audio(int i) {
  char id[16];
  if (!mpv || i < 0 || i >= nAudio) return;
  snprintf(id, sizeof id, "%d", idAud[i]);
  mpv_set_property_string(mpv, "aid", id);
  audioAtual = i;
}

// The TV draws this track (its pipeline) or none; here mpv takes that role.
void video_escolher_legenda(int i) {
  char id[16] = "no";
  const VideoFaixa *f = video_legenda(i);
  if (!mpv) return;
  if (f && f->numero >= 0) { snprintf(id, sizeof id, "%d", idLeg[f->numero]); legAtual = i; }
  else legAtual = -1;
  mpv_set_property_string(mpv, "sid", id);
}

static void aplicarEstilo(void) {
  static const unsigned COR[VIDEO_LEG_NCORES] = {
    0xffffff, 0xffde30, 0x40e070, 0x4e9cff, 0xff5050, 0x121212 };
  char v[32];
  int c, a, fundo;
  if (!mpv || !temEstilo) return;
  c = estilo.cor >= 0 && estilo.cor < VIDEO_LEG_NCORES ? estilo.cor : 0;
  a = estilo.opacidade == 3 ? 64 : estilo.opacidade == 2 ? 128 : estilo.opacidade == 1 ? 191 : 255;
  fundo = estilo.fundo < 0 ? 0 : estilo.fundo > 4 ? 4 : estilo.fundo;
  propF("sub-scale", estilo.tamanho / 120.0);
  snprintf(v, sizeof v, "#%02X%06X", a, COR[c]);
  prop("sub-color", v);
  prop("sub-border-style", fundo ? "background-box" : "outline-and-shadow");
  snprintf(v, sizeof v, "#%02X000000", fundo == 4 ? 255 : fundo * 64);
  prop("sub-back-color", v);
  snprintf(v, sizeof v, "#%06X", video_legenda_borda_rgb(estilo.corBorda));
  prop("sub-outline-color", v);
  propF("sub-outline-size", estilo.borda == 1 ? 2.0 : 0.0);
  propF("sub-shadow-offset", estilo.borda == 2 ? 2.0 : 0.0);
  propF("sub-pos", 100.0 - (estilo.posicao - 3) * 5.0);
  propF("sub-delay", estilo.atrasoMs / 1000.0);
}

void video_legenda_estilo(const VideoLegendaEstilo *e) {
  if (!e) return;
  estilo = *e;
  temEstilo = 1;
  aplicarEstilo();
}

// External subtitles are drawn by the app, as in the TV's converted sessions.
void video_legenda_externa(const char *url) {
  if (!url || !*url) return;
  video_escolher_legenda(-1);
  legenda_carregar(url);
}
int video_legenda_nativa(char *d, int t) { if (d && t > 0) d[0] = 0; return 0; }

// --- session -----------------------------------------------------------------
void video_definir_cabecalhos(const char *cabs) {
  snprintf(cabsHttp, sizeof cabsHttp, "%s", cabs ? cabs : "");
}
const char *video_cabecalhos(void) { return cabsHttp; }

// "Name: value" lines to mpv's header list; a node, so commas need no escaping.
static void enviarCabecalhos(void) {
  static char agentePadrao[128];
  char copia[sizeof cabsHttp], *linha, *resto = NULL;
  const char *agente, *ref = "";
  mpv_node itens[16], lista;
  mpv_node_list l = { 0, itens, NULL };
  if (!agentePadrao[0]) {
    char *p = mpv_get_property_string(mpv, "user-agent");
    snprintf(agentePadrao, sizeof agentePadrao, "%s", p ? p : "libmpv");
    mpv_free(p);
  }
  agente = agentePadrao;
  snprintf(copia, sizeof copia, "%s", cabsHttp);
  for (linha = strtok_r(copia, "\r\n", &resto); linha; linha = strtok_r(NULL, "\r\n", &resto)) {
    if (!strncasecmp(linha, "User-Agent:", 11)) { agente = linha + 11; while (*agente == ' ') agente++; }
    else if (!strncasecmp(linha, "Referer:", 8)) { ref = linha + 8; while (*ref == ' ') ref++; }
    else if (l.num < 16) {
      itens[l.num].format = MPV_FORMAT_STRING;
      itens[l.num++].u.string = linha;
    }
  }
  lista.format = MPV_FORMAT_NODE_ARRAY;
  lista.u.list = &l;
  mpv_set_property(mpv, "http-header-fields", MPV_FORMAT_NODE, &lista);
  prop("user-agent", agente);
  prop("referrer", ref);
}

static void zerar(void) {
  sessao++;
  sondaSessao = 0;
  mkvPendente = 0;
  ativo = pronto = falhou = terminou = pausaVista = cacheOcioso = 0;
  bufferandoDesde = 0;
  posSeg = durSeg = cacheFim = posAoCarregar = 0.0;
  vidW = vidH = vidAtmos = perdidos = ehMkv = httpStatus = 0;
  nAudio = nLeg = 0; audioAtual = 0; legAtual = -1;
  audioAoCarregar = legAoCarregar = -1;
  snprintf(vidHdr, sizeof vidHdr, "none");
  gama[0] = erroTexto[0] = 0;
  temQuadro = 0;
  entrada = 0;
}

static void descartarEventos(void) {
  while (mpv_wait_event(mpv, 0)->event_id != MPV_EVENT_NONE) {}
}

static int carregar(double inicio) {
  const char *cmd[] = { "loadfile", video_url_atual(), "replace", NULL };
  char v[32];
  mpv_node res;
  const char *stop[] = { "stop", NULL };
  mpv_command(mpv, stop);
  descartarEventos();
  zerar();
  enviarCabecalhos();
  prop("aid", "1");       // the TV starts on the first track; the app then chooses
  prop("sid", "no");
  prop("pause", pausado ? "yes" : "no");
  prop("keepaspect", "yes");
  prop("video-crop", "");
  prop("volume", "100");
  propF("speed", velPedida / 100.0);
  if (inicio > 1.0) snprintf(v, sizeof v, "%.3f", inicio); else snprintf(v, sizeof v, "none");
  prop("start", v);
  aplicarEstilo();
  if (mpv_command_ret(mpv, cmd, &res) < 0) { falhou = 1; return 0; }
  { const mpv_node *id = campo(&res, "playlist_entry_id");
    entrada = id && id->format == MPV_FORMAT_INT64 ? id->u.int64 : 0; }
  mpv_free_node_contents(&res);
  ativo = 1;
  return 1;
}

int video_tocar(const char *url) {
  char pub[160];
  if (!url || !*url || !iniciar()) return 0;
  video_modo_live_consumir();
  creditosNomeado = creditosUltimo = 0.0;
  video_win_url(url);
  video_win_tocou(0);
  pausado = 0;
  janX = janY = 0; janW = 1920; janH = 1080;
  printf("[video] URL: %s\n", rede_url_publica(url, pub, sizeof pub));
  fflush(stdout);
  marco("abrir: loadfile");
  return carregar(0.0);
}

void video_parar(void) {
  const char *stop[] = { "stop", NULL };
  if (!mpv) return;
  mpv_command(mpv, stop);
  descartarEventos();
  zerar();
}

int video_recarregar(void) {
  int aud = audioAtual, leg = legAtual;
  double pos = posSeg;
  if (!pronto || falhou || terminou) return 0;
  if (!carregar(pos)) return 0;
  audioAoCarregar = aud;
  legAoCarregar = leg;
  return 1;
}

static void falhar(const char *texto) {
  snprintf(erroTexto, sizeof erroTexto, "%s", texto);
  falhou = 1;
  printf("[video] erro: %s\n", erroTexto);
  marco("video erro");
  fflush(stdout);
}

static void aoCarregar(void) {
  char *formato = mpv_get_property_string(mpv, "file-format");
  ehMkv = formato && strstr(formato, "mkv");
  mpv_free(formato);
  marco("video loadCompleted");
  lerFaixas();
  pronto = 1;
  if (audioAoCarregar >= 0) {
    int a = audioAoCarregar;
    audioAoCarregar = -1;
    video_escolher_audio(a);
  } else video_reaplicar_audio();
  if (legAoCarregar >= 0) video_escolher_legenda(legAoCarregar);
  legAoCarregar = -1;
  mkvPendente = ehMkv && !fonteMp4 && !nv_url_e_mp4(video_url_atual());
}

static void aoMudar(const mpv_event_property *p) {
  const char *n = p->name;
  double d = p->format == MPV_FORMAT_DOUBLE ? *(double *)p->data : 0.0;
  int sim = p->format == MPV_FORMAT_FLAG ? *(int *)p->data : 0;
  int num = p->format == MPV_FORMAT_INT64 ? (int)*(int64_t *)p->data : 0;
  if (p->format == MPV_FORMAT_NONE) return;
  if (!strcmp(n, "time-pos")) posSeg = d > 0.0 ? d : 0.0;
  else if (!strcmp(n, "duration")) durSeg = d;
  else if (!strcmp(n, "demuxer-cache-time")) cacheFim = d;
  else if (!strcmp(n, "demuxer-cache-idle")) cacheOcioso = sim;
  else if (!strcmp(n, "pause")) pausaVista = sim;
  else if (!strcmp(n, "paused-for-cache"))
    bufferandoDesde = sim ? (bufferandoDesde ? bufferandoDesde : inicio_carimbo(SDL_GetTicks())) : 0;
  else if (!strcmp(n, "video-params/w")) vidW = num;
  else if (!strcmp(n, "video-params/h")) vidH = num;
  else if (!strcmp(n, "frame-drop-count")) perdidos = num;
  else if (!strcmp(n, "video-params/gamma")) {
    const char *g = *(char **)p->data;
    snprintf(vidHdr, sizeof vidHdr, "%s", !strcmp(g, "pq") ? "HDR10" : !strcmp(g, "hlg") ? "HLG" : "none");
  } else if (!strcmp(n, "eof-reached") && sim && pronto && !falhou) {
    // A connection lost for good also ends the stream: that is a failed source,
    // not the end of the episode.
    if (durSeg > 0.0 && posSeg < durSeg * 0.9 && durSeg - posSeg > 60.0 &&
        strstr(video_url_atual(), "://"))
      falhar("network: stream ended early");
    else { terminou = 1; marco("endOfStream"); }
  }
}

static void aoRegistro(const mpv_event_log_message *m) {
  const char *h = strstr(m->text, "HTTP error ");
  if (h) httpStatus = atoi(h + 11);
  // Messages with an address may carry credentials: not for the log.
  if (!strstr(m->text, "://")) printf("[mpv] %s: %s", m->prefix, m->text);
}

// The forms fontesonda_causa() already reads from the TV.
static void falharCarga(int erro) {
  char t[96];
  if (httpStatus >= 400)
    snprintf(t, sizeof t, "%d server error:%d", 40000 + httpStatus, 40000 + httpStatus);
  else if (erro == MPV_ERROR_LOADING_FAILED)
    snprintf(t, sizeof t, "network: loading failed");
  else snprintf(t, sizeof t, "unsupported format: %s", mpv_error_string(erro));
  falhar(t);
}

void video_bombear(void) {
  int erro = 0;
  if (!mpv) return;
  for (;;) {
    mpv_event *e = mpv_wait_event(mpv, 0);
    if (e->event_id == MPV_EVENT_NONE) break;
    if (e->event_id == MPV_EVENT_LOG_MESSAGE) aoRegistro(e->data);
    else if (!ativo) continue;
    else if (e->event_id == MPV_EVENT_FILE_LOADED) aoCarregar();
    else if (e->event_id == MPV_EVENT_PROPERTY_CHANGE) aoMudar(e->data);
    else if (e->event_id == MPV_EVENT_END_FILE) {
      const mpv_event_end_file *f = e->data;
      if (f->playlist_entry_id != entrada) continue;
      if (f->reason == MPV_END_FILE_REASON_ERROR) {
        erro = f->error;
      } else if (f->reason == MPV_END_FILE_REASON_EOF) {
        if (pronto) terminou = 1;
        else falhar("unsupported format: empty stream");
      }
    }
  }
  // mpv hands log lines out after other events: the HTTP status is only known now.
  if (erro) falharCarga(erro);
  aplicarSonda();
  if (!pronto) return;
  if (posSeg > 0.5) video_win_tocou(1);
  // Same trigger as the TV: after the buffer is healthy, not while it fills.
  if (mkvPendente && (cacheFim - posSeg >= 20.0 || cacheOcioso ||
                      mkvass_cabecalho(video_url_atual(), NULL, NULL)))
    video_sondar_mkv_agora();
  fflush(stdout);
}

// --- transport ---------------------------------------------------------------
void video_pausar(int p) {
  pausado = p ? 1 : 0;
  if (mpv) mpv_set_property_async(mpv, 0, "pause", MPV_FORMAT_FLAG, &pausado);
}
int video_pausa_confirmada(void) { return pronto && pausado && pausaVista; }
void video_volume(int pct) {
  if (mpv) propF("volume", pct < 0 ? 0.0 : pct > 100 ? 100.0 : pct);
}
void video_buscar(double s) {
  char v[32];
  const char *cmd[] = { "seek", v, "absolute", NULL };
  if (!mpv || !ativo) return;
  if (s < 0.0) s = 0.0;
  snprintf(v, sizeof v, "%.3f", s);
  mpv_command_async(mpv, 0, cmd);
  // keep-open pauses at the end: seeking back resumes unless the person paused.
  if (terminou) { terminou = 0; video_pausar(pausado); }
}

double video_pos(void) { return posSeg; }
double video_duracao(void) { return durSeg; }
double video_buffer_fim(void) { return cacheFim; }
unsigned video_bufferando_ms(void) {
  Uint32 v;
  if (!bufferandoDesde) return 0;
  v = SDL_GetTicks() - bufferandoDesde;
  return v ? v : 1u;
}
int video_tocando(void) { return pronto && !pausado && !terminou && !falhou; }
int video_pronto(void) { return pronto; }
int video_ativo(void) { return ativo; }
int video_falhou(void) { return falhou; }
const char *video_erro_texto(void) { return erroTexto; }
int video_terminou(void) { return terminou; }
int video_iniciando(void) { return 0; }
int video_decoder_anunciou(void) { return 1; }
int video_reconectando(void) { return 0; }   // mpv retries inside the stream
void video_definir_reconexao(int sim) { (void)sim; }
void video_definir_mp4(int m) { fonteMp4 = m; }
int video_audio_nao_suportado(void) { return 0; }
int video_seek_desistiu(void) { return 0; }
int video_conflito_recurso(void) { return 0; }
void video_estatisticas(VideoStats *s) {
  video_stats_vazio(s);
  if (!pronto) return;
  if (cacheFim > 0.0) s->bufferSeg = cacheFim - posSeg;
  s->quadrosPerdidos = perdidos;
}

int video_velocidade_suportada(void) { return 1; }
void video_velocidade(int c) {
  velPedida = c > 0 && c <= 400 ? c : VEL_NORMAL;
  if (mpv) propF("speed", velPedida / 100.0);
}
int video_velocidade_atual(void) { return velPedida; }
void video_velocidade_recusada(void) { video_velocidade(VEL_NORMAL); }
int video_velocidade_bloqueada(void) { return 0; }

// --- picture -----------------------------------------------------------------
int video_tem_atmos(void) { return vidAtmos; }
int video_tem_dolby_vision(void) { return 0; }
const char *video_hdr(void) { return vidHdr; }
int video_largura(void) { return vidW; }
int video_altura(void) { return vidH; }
void video_escala_definir(int sw, int sh) { (void)sw; (void)sh; }

static void destino(int x, int y, int w, int h) {
  janX = x; janY = y; janW = w; janH = h;
  redesenhar = 1;
}
// Fit inside the rectangle, keeping the aspect (the TV's plain window).
void video_janela(int x, int y, int w, int h) {
  destino(x, y, w, h);
  if (!mpv) return;
  prop("video-crop", "");
  prop("keepaspect", "yes");
}
// Crop the source and stretch it over the destination (the TV's custom window).
void video_janela_fonte(int sx, int sy, int sw, int sh, int dx, int dy, int dw, int dh) {
  char v[64] = "";
  destino(dx, dy, dw, dh);
  if (!mpv || sw <= 0 || sh <= 0) return;
  if (sx > 0 || sy > 0 || sw < vidW || sh < vidH) snprintf(v, sizeof v, "%dx%d+%d+%d", sw, sh, sx, sy);
  prop("video-crop", v);
  prop("keepaspect", "no");
}
int video_recorte_fonte(void) { return 1; }
void video_recorte_reaplicar(void) {}

// Everything the app's gfx layer keeps bound between draws, around mpv's pass.
typedef struct {
  GLint fbo, vp[4], tesoura[4], prog, abuf, ebuf, unidade, tex[4], src, dst, srcA, dstA, alinha;
  GLint aLigado, aTam, aTipo, aNorm, aPasso, aBuf;
  void *aPtr;
  GLboolean blend, scissor, mascara[4];
  GLfloat limpa[4];
} Estado;

static void guardar(Estado *e) {
  int i;
  glGetIntegerv(GL_FRAMEBUFFER_BINDING, &e->fbo);
  glGetIntegerv(GL_VIEWPORT, e->vp);
  glGetIntegerv(GL_SCISSOR_BOX, e->tesoura);
  glGetIntegerv(GL_CURRENT_PROGRAM, &e->prog);
  glGetIntegerv(GL_ARRAY_BUFFER_BINDING, &e->abuf);
  glGetIntegerv(GL_ELEMENT_ARRAY_BUFFER_BINDING, &e->ebuf);
  glGetIntegerv(GL_ACTIVE_TEXTURE, &e->unidade);
  for (i = 0; i < 4; i++) {
    glActiveTexture((GLenum)(GL_TEXTURE0 + i));
    glGetIntegerv(GL_TEXTURE_BINDING_2D, &e->tex[i]);
  }
  glGetIntegerv(GL_BLEND_SRC_RGB, &e->src);
  glGetIntegerv(GL_BLEND_DST_RGB, &e->dst);
  glGetIntegerv(GL_BLEND_SRC_ALPHA, &e->srcA);
  glGetIntegerv(GL_BLEND_DST_ALPHA, &e->dstA);
  glGetIntegerv(GL_UNPACK_ALIGNMENT, &e->alinha);
  glGetVertexAttribiv(0, GL_VERTEX_ATTRIB_ARRAY_ENABLED, &e->aLigado);
  glGetVertexAttribiv(0, GL_VERTEX_ATTRIB_ARRAY_SIZE, &e->aTam);
  glGetVertexAttribiv(0, GL_VERTEX_ATTRIB_ARRAY_TYPE, &e->aTipo);
  glGetVertexAttribiv(0, GL_VERTEX_ATTRIB_ARRAY_NORMALIZED, &e->aNorm);
  glGetVertexAttribiv(0, GL_VERTEX_ATTRIB_ARRAY_STRIDE, &e->aPasso);
  glGetVertexAttribiv(0, GL_VERTEX_ATTRIB_ARRAY_BUFFER_BINDING, &e->aBuf);
  glGetVertexAttribPointerv(0, GL_VERTEX_ATTRIB_ARRAY_POINTER, &e->aPtr);
  e->blend = glIsEnabled(GL_BLEND);
  e->scissor = glIsEnabled(GL_SCISSOR_TEST);
  glGetBooleanv(GL_COLOR_WRITEMASK, e->mascara);
  glGetFloatv(GL_COLOR_CLEAR_VALUE, e->limpa);
}

static void devolver(const Estado *e) {
  int i;
  glBindFramebuffer(GL_FRAMEBUFFER, (GLuint)e->fbo);
  glViewport(e->vp[0], e->vp[1], e->vp[2], e->vp[3]);
  glScissor(e->tesoura[0], e->tesoura[1], e->tesoura[2], e->tesoura[3]);
  glUseProgram((GLuint)e->prog);
  glBindBuffer(GL_ARRAY_BUFFER, (GLuint)e->aBuf);
  glVertexAttribPointer(0, e->aTam, (GLenum)e->aTipo, (GLboolean)e->aNorm, e->aPasso, e->aPtr);
  if (e->aLigado) glEnableVertexAttribArray(0); else glDisableVertexAttribArray(0);
  glBindBuffer(GL_ARRAY_BUFFER, (GLuint)e->abuf);
  glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, (GLuint)e->ebuf);
  for (i = 0; i < 4; i++) {
    glActiveTexture((GLenum)(GL_TEXTURE0 + i));
    glBindTexture(GL_TEXTURE_2D, (GLuint)e->tex[i]);
  }
  glActiveTexture((GLenum)e->unidade);
  glBlendFuncSeparate((GLenum)e->src, (GLenum)e->dst, (GLenum)e->srcA, (GLenum)e->dstA);
  glPixelStorei(GL_UNPACK_ALIGNMENT, e->alinha);
  if (e->blend) glEnable(GL_BLEND); else glDisable(GL_BLEND);
  if (e->scissor) glEnable(GL_SCISSOR_TEST); else glDisable(GL_SCISSOR_TEST);
  glColorMask(e->mascara[0], e->mascara[1], e->mascara[2], e->mascara[3]);
  glClearColor(e->limpa[0], e->limpa[1], e->limpa[2], e->limpa[3]);
}

// Renders a new frame (if any) at the size it will have on screen, then hands the
// texture and its place to the compositor. 0 = no picture. Main thread, GL current.
unsigned video_win_quadro(int telaW, int telaH, int ret[4]) {
  Estado e;
  int w, h, novo = 0;
  if (!rc || !ativo) return 0;
  w = (int)((long long)janW * telaW / 1920);
  h = (int)((long long)janH * telaH / 1080);
  if (w < 2 || h < 2) return 0;
  if (SDL_AtomicSet(&quadroNovo, 0))
    novo = (mpv_render_context_update(rc) & MPV_RENDER_UPDATE_FRAME) != 0;
  if (novo || ((redesenhar || w != texW || h != texH) && temQuadro)) {
    guardar(&e);
    if (!vtex) {
      glGenTextures(1, &vtex);
      glGenFramebuffers(1, &vfbo);
      texW = texH = 0;
    }
    if (w != texW || h != texH) {
      glActiveTexture(GL_TEXTURE0);
      glBindTexture(GL_TEXTURE_2D, vtex);
      glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, w, h, 0, GL_RGBA, GL_UNSIGNED_BYTE, NULL);
      glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
      glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
      glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
      glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
      glBindFramebuffer(GL_FRAMEBUFFER, vfbo);
      glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, vtex, 0);
      texW = w; texH = h;
    }
    glDisable(GL_SCISSOR_TEST);
    glDisable(GL_BLEND);
    { mpv_opengl_fbo alvo = { (int)vfbo, w, h, 0 };
      int esperar = 0;   // never stall the UI thread for the frame's display time
      int virar = 1;     // gfx_rect reads the texture bottom-up, like the UI's own
      mpv_render_param p[] = { { MPV_RENDER_PARAM_OPENGL_FBO, &alvo },
                               { MPV_RENDER_PARAM_FLIP_Y, &virar },
                               { MPV_RENDER_PARAM_BLOCK_FOR_TARGET_TIME, &esperar }, { 0 } };
      mpv_render_context_render(rc, p); }
    devolver(&e);
    redesenhar = 0;
    if (novo && pronto) temQuadro = 1;
  }
  if (!temQuadro) return 0;
  ret[0] = janX; ret[1] = janY; ret[2] = janW; ret[3] = janH;
  return vtex;
}

// After each buffer swap: lets mpv time the next frame against the real presentation. Main thread.
void video_win_swap(void) {
  if (rc && ativo) mpv_render_context_report_swap(rc);
}

// For tests/windows_video.c: one mpv property as text.
const char *video_win_prop(const char *name) {
  static char t[512];
  char *v = mpv ? mpv_get_property_string(mpv, name) : NULL;
  snprintf(t, sizeof t, "%s", v ? v : "");
  mpv_free(v);
  return t;
}

void video_encerrar(void) {
  if (!mpv) return;
  video_parar();
  // The render context must go before the core, with the GL context current.
  if (rc) mpv_render_context_free(rc);
  rc = NULL;
  mpv_terminate_destroy(mpv);
  mpv = NULL;
  if (vfbo) glDeleteFramebuffers(1, &vfbo);
  if (vtex) glDeleteTextures(1, &vtex);
  vfbo = vtex = 0;
  ativo = 0;
  pthread_mutex_lock(&sondaTrava);
  free(sondaPronta); sondaPronta = NULL;
  pthread_mutex_unlock(&sondaTrava);
}

// --- webOS-only features -----------------------------------------------------
void video_definir_dv(int dv) { (void)dv; }
void video_dv_fase(VideoDvFase *f) { if (f) memset(f, 0, sizeof *f); }
int video_dv_candidato(const char *url) { (void)url; return 0; }
void video_dv_tela(int cobrindo) { (void)cobrindo; }
void video_dv_recusar(void) {}
void video_dv_segurar(int segurar) { (void)segurar; }
int video_pode_forcar_sdr(void) { return 0; }
void video_forcar_sdr(void) {}
#endif
