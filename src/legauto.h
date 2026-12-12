// The file name of the playing source, to compare with subtitle names.
#ifndef NV_LEGAUTO_H
#define NV_LEGAUTO_H

// O que comparar com o nome das legendas: o nome do arquivo da fonte que toca
// (Stream.arquivo, dado por legauto_fonte) quando ha, senao `url`.
void legauto_fonte(const char *arquivo);
const char *legauto_midia(const char *url);
#endif
