// THE LAST SOURCE THAT PLAYED, kept for the warm resume (retomamorna.h).
//
//   - Memory only. Never on disk or in the log: a debrid URL is a credential in
//     practice. The log speaks of target and age, not of link.
//   - One entry, from the last good session. A session that failed or finished
//     the title erases it.
//   - Key = target ("tt1" or "tt1:S:E") + account + profile.
//   - Validity counts from when the LINK came from the add-on.
#ifndef NV_FONTEVOLTA_H
#define NV_FONTEVOLTA_H
#include "streams.h"

#define FONTEVOLTA_VALIDADE_MS (3u * 3600u * 1000u)

// Keeps the source of the session that just closed well. `s->url` is the URL the
// player was playing; `idadeLink` = its age in ms (stream_idade_ms). Empty
// target, account or url keeps nothing.
void fontevolta_guardar(const char *alvo, const char *conta, int perfil,
                        const Stream *s, Uint32 idadeLink, Uint32 agora);

// 1 and a copy in *saida when there is a valid entry for this target/account/
// profile. An expired entry, or another person's, is erased here (0).
int  fontevolta_pegar(const char *alvo, const char *conta, int perfil,
                      Uint32 agora, Stream *saida);

// Erases the entry. `porque` goes to the log (no URL).
void fontevolta_esquecer(const char *porque);

typedef struct {
  int falhou;        // video_falhou() || player_fonte_falhou()
  int pronto;        // video_pronto()
  int carregando;    // player_carregando()
  int quadro;        // the player already drew a frame: the deadline no longer counts
  unsigned desdeMs;  // since the request
} FontevoltaSinais;

// PRAZO DA ESCOLHA MANUAL (folha de Fontes, OK numa fonte): sem o automatico
// nao havia prazo nenhum, e uma fonte que nunca chega ao "pronto" deixava
// "Abrindo fonte" na tela para sempre (TV do dono, 04/10: Happy Valley S1E2
// passou de 25 s). ao vencer, o player mostra o erro, com as saidas
// de sempre (Abrir Fontes, Voltar). So conta ate o primeiro quadro: depois
// de pronto, buffering lento nao entra aqui.
#define FONTE_MANUAL_PRAZO_MS 25000u
// 1 quando a abertura vencida deve virar erro: carregando, sem "pronto", sem
// erro ja mostrado, e passou do prazo.
int fontevolta_abertura_vencida(const FontevoltaSinais *g, unsigned prazoMs);

#endif
