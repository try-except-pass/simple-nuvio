#include "fontevolta.h"
#include <pthread.h>
#include <stdio.h>
#include <string.h>

static pthread_mutex_t trava = PTHREAD_MUTEX_INITIALIZER;
static struct {
  char alvo[64], conta[96];
  int perfil, cheia;
  Uint32 obtido;       // SDL_GetTicks when the link came from the add-on
  Stream s;
} ent;

void fontevolta_guardar(const char *alvo, const char *conta, int perfil,
                        const Stream *s, Uint32 idadeLink, Uint32 agora) {
  if (!alvo || !*alvo || !conta || !*conta || !s || !s->url[0]) return;
  pthread_mutex_lock(&trava);
  snprintf(ent.alvo, sizeof ent.alvo, "%s", alvo);
  snprintf(ent.conta, sizeof ent.conta, "%s", conta);
  ent.perfil = perfil;
  ent.s = *s;
  ent.obtido = agora - idadeLink;
  ent.cheia = 1;
  pthread_mutex_unlock(&trava);
  printf("[voltafonte] guardada para %s (link com %u s)\n", alvo, (unsigned)(idadeLink / 1000u));
  fflush(stdout);
}

int fontevolta_pegar(const char *alvo, const char *conta, int perfil,
                     Uint32 agora, Stream *saida) {
  const char *por = NULL;
  Uint32 idade;
  pthread_mutex_lock(&trava);
  if (!ent.cheia || !alvo || !*alvo) { pthread_mutex_unlock(&trava); return 0; }
  idade = agora - ent.obtido;   // unsigned: a clock gone backwards = expired
  if (idade >= FONTEVOLTA_VALIDADE_MS) por = "vencida";
  else if (!conta || strcmp(conta, ent.conta) || perfil != ent.perfil) por = "outra conta/perfil";
  if (por) {
    ent.cheia = 0;
    pthread_mutex_unlock(&trava);
    printf("[voltafonte] descartada: %s (%u s)\n", por, (unsigned)(idade / 1000u));
    fflush(stdout);
    return 0;
  }
  // Another title/episode does not erase: resuming the previous one may still come.
  if (strcmp(alvo, ent.alvo)) { pthread_mutex_unlock(&trava); return 0; }
  if (saida) *saida = ent.s;
  pthread_mutex_unlock(&trava);
  printf("[voltafonte] usando a fonte guardada de %s (link com %u s)\n", alvo, (unsigned)(idade / 1000u));
  fflush(stdout);
  return 1;
}

void fontevolta_esquecer(const char *porque) {
  int tinha;
  pthread_mutex_lock(&trava);
  tinha = ent.cheia;
  ent.cheia = 0;
  pthread_mutex_unlock(&trava);
  if (tinha) {
    printf("[voltafonte] esquecida: %s\n", porque ? porque : "?");
    fflush(stdout);
  }
}

int fontevolta_abertura_vencida(const FontevoltaSinais *g, unsigned prazoMs) {
  if (!g || g->falhou || g->pronto || !g->carregando || g->quadro) return 0;
  return g->desdeMs > prazoMs;
}
