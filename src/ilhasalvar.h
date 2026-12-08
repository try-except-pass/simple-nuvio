// SALVAR NA ILHA DO RELOGIO (pedido do dono, 03/10/2026): every write to the
// list ends in ilhasalvar_aviso, where the cover flies to the island and it says
// "Salvo em <destino>"; removing says "Removido da lista", without the flight.
#ifndef NV_ILHASALVAR_H
#define NV_ILHASALVAR_H
#include "catalogo.h"
#include <SDL2/SDL.h>


// O aviso e o voo da capa, para depois de gravar. `entrou` 1 = entrou, 0 = saiu.
void ilhasalvar_aviso(const CatItem *ci, int entrou);


// Writes like the detail "+" does (local list, catalogue mark) and animates.
void ilhasalvar_executar(const CatItem *ci, int entrar);

// Rotulo do destino em vigor, ja traduzido ("Lista do Nuvio" ...).
const char *ilhasalvar_destino(void);

#endif
