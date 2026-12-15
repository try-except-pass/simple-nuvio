// What the user's layout and content really hold, for the elements guide: it offers a piece only
// if the thing that draws it exists for this person (no Top 10 numbers without a Top 10 row).
#ifndef NV_GUIAFATOS_H
#define NV_GUIAFATOS_H

typedef struct GuideFacts {
  int layout;                              // HOME_LAYOUT_* (Moderna, Padrao, Dinamica)
  int hero, cw, gallery, sidebar, pause;   // the switches: banner, Continue row, Gallery tab, side menu, pause screen
  // By view: 0 Home, 1 Gallery. Only rows that are in the layout (on screen, not turned off, not in the queue).
  int rows[2], continuar[2], top10[2], ai[2], verTudo[2];
  int tudo;   // 1 = the sample world: whatever the sample screens can draw counts as present (walk, tests)
} GuideFacts;

void guiafatos_ler(GuideFacts *f);   // the real state right now
// Pure: is this row a Top 10 / an "AI" row. `tipo` is the row's FilTipo.
int  guiafatos_top10(const char *titulo, int tipo);
int  guiafatos_ai(const char *chave);   // keys are "<hash>/<type>/<catalog id>"; AI catalogs have ids starting "ai_"

#endif
