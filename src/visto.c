#include "visto.h"
#include "perfisessao.h"
#include "contapend.h"
#include "sessao.h"
#include "ajustes.h"
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define VT_LOTE VISTO_LOTE_MAX

int visto_destinos(void) {
  // "Enviar histórico para a conta Nuvio" (por perfil).
  return sessao_logada() && ajustes_hist_conta() ? VISTO_CONTA : 0;
}

// Trakt and Simkl were removed. Journal entries written before still carry their
// bits: report them as delivered so they drain.
int visto_reenviar(const char *imdb, const char *tipo, const VistoPar *pares, int n,
                   int visto, int destinos, const int *temps, int nt) {
  (void)imdb; (void)tipo; (void)pares; (void)n; (void)visto; (void)temps; (void)nt;
  return destinos & (VISTO_TRAKT | VISTO_SIMKL);
}

void visto_iniciar(void) { contapend_reenviar_com(visto_reenviar); }

int visto_episodios_ja(const char *imdb, const char *tipo, const VistoPar *pares,
                       int n, int visto, int destinos) {
  int ok = 1;
  if (!imdb || !imdb[0] || !pares || n < 1) return 0;
  if (n > VT_LOTE) n = VT_LOTE;
  NvPerfilSessao sessao = nv_perfil_sessao_ler();
  if (!nv_perfil_sessao_travar(sessao)) return 0;
  contapend_gesto(imdb, tipo, pares, n, visto, destinos, NULL, 0);
  nv_perfil_sessao_destravar();
  // A CONTA PASSA PELO JORNAL (contapend.c): o gesto fica em disco antes da
  // rede e so sai de la com 2xx. Era uma RPC solta — sem rede, a marca se
  // perdia. Quem ja registrou (visto_episodios) manda VISTO_CONTA_JORNAL.
  if (destinos & VISTO_CONTA) {
    ok &= contapend_enviar() >= 0 ? 1 : 0;
  }
  return ok;
}

int visto_titulo_ja(const char *imdb, const char *tipo, const int *temporadas,
                    int nt, int visto, int destinos) {
  int ok = 1;
  if (!imdb || !imdb[0]) return 0;
  NvPerfilSessao sessao = nv_perfil_sessao_ler();
  if (!nv_perfil_sessao_travar(sessao)) return 0;
  contapend_gesto(imdb, tipo, NULL, 0, visto, destinos, temporadas, nt);
  nv_perfil_sessao_destravar();
  if (destinos & VISTO_CONTA) {
    ok &= contapend_enviar() >= 0 ? 1 : 0;
  }
  return ok;
}

// A COPIA E DO FIO: quem chamou pode ter o CatItem trocado de bloco pela
// descoberta antes de o fio ler (mesma razao do Envio de episodios.c).
typedef struct {
  char imdb[24], tipo[12];
  VistoPar pares[VT_LOTE];
  int n, destinos, titulo;
  long long ms;
  int perfil;
  NvPerfilSessao sessao;
} Envio;

static void *fio(void *u) {
  Envio *e = (Envio *)u;
  // The UI/journal already received the gesture before this worker started.
  if (!nv_perfil_sessao_travar(e->sessao)) { free(e); return NULL; }
  // Keep only journal entries still owned by this queued gesture.
  int n = 0;
  for (int i = 0; i < e->n; i++)
    if (contapend_gesto_atual(e->imdb, e->pares[i].temporada, e->pares[i].episodio, e->ms))
      e->pares[n++] = e->pares[i];
  e->n = n;
  if (e->titulo ? !contapend_gesto_atual(e->imdb, 0, 0, e->ms) : !n) {
    nv_perfil_sessao_destravar(); free(e); return NULL;
  }
  nv_perfil_sessao_destravar();
  if (e->destinos & VISTO_CONTA) contapend_enviar(); // each journal record owns its account/profile
  memset(e, 0, sizeof *e);
  free(e);
  return NULL;
}

static int lancar(Envio *e) {
  pthread_t t;
  if (pthread_create(&t, NULL, fio, e) != 0) { free(e); return 0; }
  pthread_detach(t);
  return 1;
}

int visto_episodios(const char *imdb, const char *tipo, const VistoPar *pares,
                    int n, int visto, int destinos) {
  if (!imdb || !imdb[0] || !pares || n < 1) return 0;
  if (n > VT_LOTE) n = VT_LOTE;
  NvPerfilSessao sessao = nv_perfil_sessao_ler();
  if (!nv_perfil_sessao_travar(sessao)) return 0;
  long long ms = contapend_gesto(imdb, tipo, pares, n, visto, destinos, NULL, 0);
  Envio *e = calloc(1, sizeof *e);
  if (!e) { nv_perfil_sessao_destravar(); return 0; }
  snprintf(e->imdb, sizeof e->imdb, "%s", imdb);
  snprintf(e->tipo, sizeof e->tipo, "%s", tipo && tipo[0] ? tipo : "series");
  memcpy(e->pares, pares, sizeof(VistoPar) * (size_t)n);
  e->n = n; e->destinos = destinos; e->sessao = sessao; e->ms = ms;
  int ok = lancar(e);
  nv_perfil_sessao_destravar(); return ok;
}
int visto_titulo(const char *imdb, const char *tipo, const int *temporadas,
                 int nt, int visto, int destinos) {
  if (!imdb || !imdb[0]) return 0;
  NvPerfilSessao sessao = nv_perfil_sessao_ler();
  if (!nv_perfil_sessao_travar(sessao)) return 0;
  vistoep_titulo_gesto(imdb, visto);
  long long ms = contapend_gesto(imdb, tipo, NULL, 0, visto, destinos, temporadas, nt);
  Envio *e = calloc(1, sizeof *e);
  if (!e) { nv_perfil_sessao_destravar(); return 0; }
  snprintf(e->imdb, sizeof e->imdb, "%s", imdb);
  snprintf(e->tipo, sizeof e->tipo, "%s", tipo && tipo[0] ? tipo : "movie");
  e->destinos = destinos; e->titulo = 1; e->sessao = sessao; e->ms = ms;
  int ok = lancar(e);
  nv_perfil_sessao_destravar(); return ok;
}
