// O GRAFICO DE TEMPORADAS (temporadas_grafico.h), so a conta, sem GL:
// exibido x total (agenda), especiais, o que nao estreou nao conta como visto.
#include "temporadas_grafico.h"
#include "idioma.h"
#include "ajustes.h"
#include "dados.h"
#include "catalogo.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

static int montagens;
void __cyg_profile_func_enter(void *funcao, void *chamador) {
  (void)chamador;
  if (funcao == (void *)tgraf_montar) montagens++;
}
void __cyg_profile_func_exit(void *funcao, void *chamador) {
  (void)funcao; (void)chamador;
}

static TgEp eps[64];
static int nEps;
static void ep(int t, int e, int visto) {
  eps[nEps].temporada = (short)t; eps[nEps].episodio = (short)e;
  eps[nEps].visto = (signed char)visto; nEps++;
}
}

int main(void) {
  TgDados d;
  char cam[600];
  int i;
  FILE *f;

  ajustes_iniciar();
  dados_iniciar("deploy/app/art");
  snprintf(cam, sizeof cam, "%s/ajustes.txt", dados_dir());
  f = fopen(cam, "w"); assert(f); fputs("idioma 0\n", f); fclose(f);
  ajustes_dir(dados_dir());

  // A serie: T3 chega ANTES na lista (ordem do addon), especiais com um visto,
  // T1 inteira vista, T2 pela metade, T3 com o E5 em diante ainda por estrear
  // (agenda: proximo = T3E5) e o E6 marcado como visto por engano no Trakt.
  memset(&d, 0, sizeof d);
  nEps = 0;
  for (i = 1; i <= 8; i++) ep(3, i, i <= 2 || i == 6 ? 1 : 0);
  ep(0, 1, 1);
  for (i = 1; i <= 10; i++) ep(1, i, 1);
  for (i = 1; i <= 10; i++) ep(2, i, i <= 5 ? 1 : 0);
  assert(tgraf_montar(&d, eps, nEps, 1, 3, 5, 0) == 3);
  assert(d.t[0].numero == 1 && d.t[1].numero == 2 && d.t[2].numero == 3);   // ordenado
  assert(d.t[0].total == 10 && d.t[0].exibidos == 10 && d.t[0].vistos == 10 && d.t[0].completa);
  assert(d.t[1].vistos == 5 && !d.t[1].completa && d.t[1].ultVisto == 5);
  assert(d.t[2].total == 8 && d.t[2].exibidos == 4);          // E5..E8 nao estrearam
  assert(d.t[2].vistos == 2 && d.t[2].ultVisto == 2);         // o E6 "visto" nao conta
  assert(d.meuT == 3 && d.meuE == 2);
  assert(d.total == 28 && d.exibidos == 24 && d.vistos == 17 && d.completas == 1);
  assert(tgraf_existe(&d));
  assert(tgraf_coluna(&d, 2) == 1 && tgraf_coluna(&d, 0) == -1);

  // Especiais so quando pedidos, e entram primeiro.
  assert(tgraf_montar(&d, eps, nEps, 1, 3, 5, 1) == 4);
  assert(d.t[0].numero == 0 && d.t[0].vistos == 1 && d.t[0].completa);

  // Sem agenda tudo conta como exibido (e o E6 volta a contar).
  tgraf_montar(&d, eps, nEps, 1, 0, 0, 0);
  assert(d.t[2].exibidos == 8 && d.t[2].vistos == 3 && d.meuT == 3 && d.meuE == 6);

  // Without the watched map there is nothing to show.
  tgraf_montar(&d, eps, nEps, 0, 3, 5, 0);
  assert(d.vistos == 0 && d.meuT == 0 && !tgraf_existe(&d));

  // Com mapa mas nada visto: nao ha o que mostrar.
  nEps = 0;
  for (i = 1; i <= 6; i++) ep(1, i, 0);
  tgraf_montar(&d, eps, nEps, 1, 0, 0, 0);
  assert(d.n == 1 && d.vistos == 0 && !tgraf_existe(&d));

  // Id de Continuar assistindo: a segunda consulta reutiliza a montagem.
  { CatItem item = {0}; CatEp episodio = {0}; const TgDados *cache;
    snprintf(item.imdb, sizeof item.imdb, "tt123:2:6");
    snprintf(item.tipo, sizeof item.tipo, "series");
    cat_definir_tudo(&item, 1, NULL, 0);
    episodio.temporada = 2; episodio.episodio = 6;
    cat_definir_episodios(0, &episodio, 1);
    montagens = 0;
    cache = tgraf_dados(0);
    assert(!strcmp(cache->imdb, "tt123") && cache->total == 1);
    assert(montagens == 1);
    tgraf_dados(0);
    assert(montagens == 1); }

  puts("temporadas_grafico: ok");
  return 0;
}
