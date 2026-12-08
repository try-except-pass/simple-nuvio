// A central de avisos com o arquivo de dispensados (avisodisp.h): dispensar
// tira da lista, o mesmo evento nao volta quando a origem o repoe (o
// arranque seguinte), um evento novo volta, "Depois" so pula a estreia nesta
// sessao, e a ultima linha da lista e "Dispensar todos". Os itens vem do modo
// de demonstracao (NUVIO_AVISOS_DEMO=1), sem rede. Ver tests/avisodisp.sh.
#include "avisos.h"
#include "avisodisp.h"
#include "dados.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int main(void) {
  const char *d = getenv("NUVIO_DADOS");
  char id[72], tit[160];
  assert(d && strstr(d, "nuvio-avisodisp"));
  dados_iniciar(d);

  // Startup: the demo notice plus the "Dismiss all" row.
  avisos_iniciar();
  assert(avisos_lista_n() == 1 && avisos_lista_linhas() == 2);
  assert(avisos_lista_item(0, id, sizeof id, tit, sizeof tit));
  assert(!strcmp(id, "demo:canal"));

  // Dismissed stays dismissed after a restart.
  avisos_dispensar("demo:canal");
  assert(avisos_lista_n() == 0);
  avisos_encerrar();
  avisodisp_esquecer();
  avisos_iniciar();
  assert(avisos_lista_n() == 0);

  // A new key shows normally; dismiss by row and by "Dismiss all".
  avisos_modo_seguro("seguro:teste-2", "Ajuste desfeito", "texto");
  avisos_modo_seguro("seguro:teste-3", "Ajuste desfeito", "texto");
  assert(avisos_lista_n() == 2);
  assert(avisos_lista_dispensar(0) && avisos_lista_n() == 1);
  avisos_lista_ok(avisos_lista_n());
  assert(avisos_lista_n() == 0 && avisos_lista_linhas() == 0);

  // E nada volta no arranque seguinte.
  avisos_encerrar();
  avisodisp_esquecer();
  avisos_iniciar();
  assert(avisos_lista_n() == 0);
  avisos_encerrar();
  printf("avisodisp (central): ok\n");
  return 0;
}
