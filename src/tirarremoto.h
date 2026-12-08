#ifndef TIRARREMOTO_H
#define TIRARREMOTO_H
#include "syncprog.h"
#include <stdint.h>
// Capture before queueing; the authentication is
// immutable even when another profile opens before the worker runs.
typedef struct {
  uint64_t sessao; int perfil; char usuario[80]; SyncProgRemocao conta;
} TirarRemotoPedido;
int tirarremoto_capturar(TirarRemotoPedido *, const char *imdb);
void tirarremoto_executar_pedido(const TirarRemotoPedido *, const char *chave, int ocultar);
// Synchronous legacy entry.
void tirarremoto_executar(const char *imdb, const char *chave, int ocultar);
#endif
