// Salvar na ilha — ver ilhasalvar.h.
#include "ilhasalvar.h"
#include "ilha.h"
#include "ilhaacao.h"
#include "descoberta.h"
#include "idioma.h"
#include "salvos.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

const char *ilhasalvar_destino(void) {
  return i18n("Lista do Nuvio");
}

typedef struct { CatItem ci; int entrou; } SalvarCtx;

static void gravarLista(const CatItem *ci, int entrar) {
  salvos_definir(ci, entrar);
  cat_definir_na_lista_imdb(ci->imdb, entrar);
  desc_remontar_fileiras();
}

// DESFAZER do salvar/remover: o inverso exato, pelo mesmo caminho de gravacao.
static void desfazerSalvar(const void *p) {
  const SalvarCtx *c = p;
  gravarLista(&c->ci, !c->entrou);
}

void ilhasalvar_aviso(const CatItem *ci, int entrou) {
  char txt[200];
  static SalvarCtx c;
  IlhaAcao a;
  if (!ci) return;
  if (entrou) snprintf(txt, sizeof txt, i18n("Salvo em %s"), ilhasalvar_destino());
  else snprintf(txt, sizeof txt, "%s", i18n("Removido da lista"));
  c.ci = *ci; c.entrou = entrou;
  memset(&a, 0, sizeof a);
  a.icone = "aj_bookmark"; a.frase = txt; a.titulo = ci->titulo;
  a.onde = "";   // a frase ja diz onde
  a.thumb = ci->poster; a.arte = ci->backdrop; a.tipo = entrou ? ILHA_ACENTO : ILHA_INFO; a.voar = entrou;
  a.desfazer = desfazerSalvar; a.ctx = &c; a.ctxN = sizeof c;
  ilhaacao_feita(&a);
}

void ilhasalvar_executar(const CatItem *ci, int entrar) {
  if (!ci || !ci->imdb[0]) return;
  gravarLista(ci, entrar);
  ilhasalvar_aviso(ci, entrar);
}
