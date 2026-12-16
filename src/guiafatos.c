#include "guiafatos.h"
#include "ajustes.h"
#include "home.h"
#include "fileiras.h"
#include <ctype.h>
#include <string.h>

// Same rule as home.c perfilCatalogo: Automatic reads the catalog's own name.
int guiafatos_top10(const char *titulo, int tipo) {
  if (tipo == FIL_TIPO_TOP10 || tipo == FIL_TIPO_RANKING) return 1;
  return tipo == FIL_TIPO_AUTO && (contemNome(titulo, "top 10") || contemNome(titulo, "top10") || contemNome(titulo, "top 100") || contemNome(titulo, "top100"));
}

int guiafatos_ai(const char *chave) {
  const char *p = chave ? strchr(chave, '/') : NULL;
  p = p ? strchr(p + 1, '/') : NULL;
  return p && !strncmp(p + 1, "ai_", 3);
}

void guiafatos_ler(GuideFacts *f) {
  int i, v, n = fil_n();
  memset(f, 0, sizeof *f);
  { int v = home_vista(); ajustes_galeria_vista(0); f->layout = ajustes_home_layout(); ajustes_galeria_vista(v); }
  f->hero = ajustes_hero_ligado();
  f->cw = ajustes_cw_ligado();
  f->gallery = ajustes_menu_galeria();
  f->sidebar = !ajustes_menu_topo();
  f->pause = ajustes_pausa_overlay();
  for (i = 0; i < n; i++) {
    const char *chave = fil_chave(i);
    if (fil_estado(i) != FIL_NA_HOME) continue;   // turned off, or waiting in the queue: not part of the layout
    for (v = 0; v < 2; v++) {
      if (!fil_na_vista(chave, v)) continue;
      f->rows[v]++;
      if (!strcmp(chave, "continue_watching")) f->continuar[v] = 1;
      if (guiafatos_top10(fil_titulo(i), fil_linha_tipo(i))) f->top10[v] = 1;
      if (guiafatos_ai(chave)) f->ai[v] = 1;
      if (fil_linha_origem(i) == FIL_ORIGEM_CATALOGO) f->verTudo[v] = 1;
    }
  }
}
