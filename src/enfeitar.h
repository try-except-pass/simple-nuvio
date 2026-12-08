#ifndef NV_ENFEITAR_H
#define NV_ENFEITAR_H
#include "catalogo.h"
#include <stdint.h>

// Completa itens que ja tem imdb, tipo e progresso com arte (metahub, sem
// rede), sinopse/meta/nota (Cinemeta so se ainda faltarem) e minutos
// restantes, em paralelo. Compacta quem ficou sem poster ou "a seguir"
// invalido — falha do Cinemeta sozinha NAO remove o item. BLOQUEIA — chamar do fio de descoberta.
int  trakt_enfeitar_lote(CatItem *saida, int n);
int trakt_enfeitar_lote_sessao(CatItem *saida, int n, uint64_t sessao);

#endif
