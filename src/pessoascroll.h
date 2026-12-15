// The actor page's grid of posters: how many rows fit and which row is the first one shown.
// Pure functions so tests/logic/test_pessoascroll.c can walk a 600-credit filmography without a screen.
#ifndef NV_PESSOASCROLL_H
#define NV_PESSOASCROLL_H

// Rows that fit whole under `topo` on a screen `telaH` high (24 px kept at the bottom). `vao` = gap between
// rows. Always at least one, so a huge poster size still shows the focused row.
static inline int pes_linhas_visiveis(float telaH, float topo, float cartaoH, float vao) {
  int n = (int)((telaH - 24.0f - topo + vao) / (cartaoH + vao));
  return n < 1 ? 1 : n;
}

// The first visible row once the focus is on `foco`: the focused row always shows, the grid never scrolls past
// the screenful that ends on the last row (no blank space), and a filmography that fits does not scroll at all.
static inline int pes_primeira_linha(int foco, int colunas, int linha, int n, int visiveis) {
  int linhas, row, max;
  if (n <= 0 || colunas < 1) return 0;
  linhas = (n + colunas - 1) / colunas;
  row = foco / colunas;
  max = linhas > visiveis ? linhas - visiveis : 0;
  if (row < linha) linha = row;
  if (row >= linha + visiveis) linha = row - visiveis + 1;
  return linha > max ? max : linha < 0 ? 0 : linha;
}

#endif
