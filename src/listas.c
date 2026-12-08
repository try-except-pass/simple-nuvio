// Ver listas.h para o que cada fonte entrega de verdade. Aqui fica o COMO.
#include "listas.h"
#include "musica.h"
#include "descoberta.h"
#include "colecoes.h"
#include "addons.h"
#include "fileiras.h"
#include "dados.h"
#include "perfis.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <pthread.h>

#ifndef LST_SO_ITENS
static pthread_mutex_t trava = PTHREAD_MUTEX_INITIALIZER;
static LstLista  tabela[LST_MAX];
static int       nTabela;
static char      aviso[160];

// --------------------------------------------------------------- fixadas

typedef struct {
  int  fonte;
  char id[96];       // traktId em texto, colId, ou o estado do Simkl
  char midia[8];
  int  naHome;
  char titulo[128];
  char autor[64];
} LstFixa;
static LstFixa fixas[LST_FIX_MAX];
static int     nFixas;
static int     fixasLidas;
static int     perfilLido = -1;

const char *lst_arquivo(void) {
  static char nome[64];
  int p = perfis_ativo();
  if (p <= 0) { snprintf(nome, sizeof nome, "listas.txt"); return nome; }
  snprintf(nome, sizeof nome, "listas-p%d.txt", p);
  return nome;
}

// Campo de TSV: tabulacao e quebra viram espaco. Um titulo de lista com
// tabulacao dentro parte a linha em duas e a leitura seguinte pega lixo — a
// mesma guarda que agenda.c ja tem.
static void limpo(char *dst, size_t tam, const char *s) {
  size_t i = 0;
  if (!tam) return;
  if (!s) { dst[0] = 0; return; }
  for (; s[i] && i + 1 < tam; i++)
    dst[i] = (s[i] == '\t' || s[i] == '\n' || s[i] == '\r') ? ' ' : s[i];
  dst[i] = 0;
}

// A CHAVE de uma lista, que e o que sobrevive no arquivo.
static void chaveDe(const LstLista *l, char *dst, size_t n) {
  if (!l) { if (n) dst[0] = 0; return; }
  snprintf(dst, n, "%s", l->colId);
}

static void gravarFixas(void) {
  char txt[LST_FIX_MAX * 320 + 256];
  size_t k = 0;
  int i;
  // O comentario vai NO ARQUIVO, pelo mesmo motivo de fileiras.c: quem o
  // encontrar primeiro sera alguem depurando a TV de outra pessoa.
  k += (size_t)snprintf(txt + k, sizeof txt - k,
      "# Listas fixadas na Biblioteca deste perfil.\n"
      "# fonte\\tid\\tmidia\\tnaHome\\ttitulo\\tautor\n");
  for (i = 0; i < nFixas && k + 320 < sizeof txt; i++)
    k += (size_t)snprintf(txt + k, sizeof txt - k, "%s\t%s\t%s\t%d\t%s\t%s\n",
                          "nuvio", fixas[i].id,
                          fixas[i].midia[0] ? fixas[i].midia : "-",
                          fixas[i].naHome, fixas[i].titulo, fixas[i].autor);
  dados_gravar(lst_arquivo(), txt);
}

static void lerFixas(void) {
  char *b, *linha, *fim;
  int p = perfis_ativo();
  if (fixasLidas && p == perfilLido) return;
  nFixas = 0; fixasLidas = 1; perfilLido = p;
  b = dados_ler(lst_arquivo());
  if (!b) return;
  for (linha = b; *linha; linha = fim) {
    char *campo[6]; int c = 0; char *s;
    fim = strchr(linha, '\n');
    if (fim) *fim++ = 0; else fim = linha + strlen(linha);
    if (linha[0] == '#' || !linha[0]) continue;
    campo[c++] = linha;
    for (s = linha; *s && c < 6; s++) if (*s == '\t') { *s = 0; campo[c++] = s + 1; }
    // Pins of retired sources (older versions) are skipped.
    if (c < 5 || nFixas >= LST_FIX_MAX || strcmp(campo[0], "nuvio")) continue;
    { LstFixa *f = &fixas[nFixas];
      memset(f, 0, sizeof *f);
      f->fonte = LST_NUVIO;
      snprintf(f->id, sizeof f->id, "%s", campo[1]);
      if (strcmp(campo[2], "-")) snprintf(f->midia, sizeof f->midia, "%s", campo[2]);
      f->naHome = atoi(campo[3]) ? 1 : 0;
      snprintf(f->titulo, sizeof f->titulo, "%s", campo[4]);
      if (c > 5) snprintf(f->autor, sizeof f->autor, "%s", campo[5]);
      if (f->id[0] && f->titulo[0]) nFixas++; }
  }
  free(b);
}

static int acharFixa(const LstLista *l) {
  char ch[96];
  int i;
  if (!l) return -1;
  chaveDe(l, ch, sizeof ch);
  for (i = 0; i < nFixas; i++)
    if (fixas[i].fonte == l->fonte && !strcmp(fixas[i].id, ch)) return i;
  return -1;
}

int lst_fixada(const LstLista *l) { lerFixas(); return acharFixa(l) >= 0; }
int lst_na_home(const LstLista *l) {
  int i;
  lerFixas();
  i = acharFixa(l);
  return i >= 0 && fixas[i].naHome;
}

int lst_alternar_fixada(const LstLista *l) {
  int i;
  lerFixas();
  i = acharFixa(l);
  if (i >= 0) {
    // Desfixar tambem tira da Home: a fileira existia porque a lista estava
    // fixada aqui. Deixar a fileira orfa daria uma linha na home que nenhuma
    // tela sabe mais desligar.
    memmove(&fixas[i], &fixas[i + 1], sizeof fixas[0] * (size_t)(nFixas - i - 1));
    nFixas--;
    gravarFixas();
    return 0;
  }
  if (nFixas >= LST_FIX_MAX) return 0;
  { LstFixa *f = &fixas[nFixas];
    memset(f, 0, sizeof *f);
    f->fonte = l->fonte;
    chaveDe(l, f->id, sizeof f->id);
    snprintf(f->midia, sizeof f->midia, "%s", l->midia);
    limpo(f->titulo, sizeof f->titulo, l->titulo);
    limpo(f->autor, sizeof f->autor, l->autor);
    nFixas++; }
  gravarFixas();
  return 1;
}

int lst_aceita_home(const LstLista *l, const char **porque) {
  if (porque) *porque = "";
  return l != NULL;
}

int lst_alternar_home(const LstLista *l) {
  int i;
  const char *porque;
  if (!lst_aceita_home(l, &porque)) return 0;
  lerFixas();
  // Levar para a Home IMPLICA fixar: a pasta que a Home desenha e montada a
  // partir da linha do arquivo, e sem a linha nao ha o que montar.
  i = acharFixa(l);
  if (i < 0) { if (!lst_alternar_fixada(l)) return 0; i = acharFixa(l); }
  if (i < 0) return 0;
  fixas[i].naHome = !fixas[i].naHome;
  gravarFixas();
  {
    // A pasta Nuvio JA e uma colecao e ja tem fileira propria na Home — a do
    // GRUPO dela. O que muda e o liga/desliga dessa fileira em fileiras.c, que
    // e onde essa escolha mora para todas as outras fileiras da home. Criar uma
    // segunda fileira para a mesma pasta a mostraria duas vezes.
    char chave[192] = "";
    int j, k;
    for (j = 0; j < col_n(); j++) {
      const ColFolder *f = col_folder(j);
      if (f && !strcmp(f->id, l->colId)) {
        col_chave_grupo(f->group, chave, sizeof chave); break; }
    }
    for (k = 0; chave[0] && k < fil_n(); k++) {
      if (strcmp(fil_chave(k), chave)) continue;
      if (fixas[i].naHome) { int e = 0; fil_adicionar(k, &e); }
      else                   fil_remover(k);
      break;
    }
  }
  return fixas[i].naHome;
}

void lst_iniciar(void) {
  fixasLidas = 0;
  lerFixas();
}

void lst_esquecer(void) {
  pthread_mutex_lock(&trava);
  nTabela = 0; aviso[0] = 0;
  pthread_mutex_unlock(&trava);
  nFixas = 0; fixasLidas = 0; perfilLido = -1;
}

void lst_esquecer_conta(void) {
  // Apaga ANTES de soltar a memoria: lst_arquivo() depende de perfis_ativo(),
  // que continua valendo aqui, e nao do que ficou em `perfilLido`.
  dados_apagar(lst_arquivo());
  lst_esquecer();
}

// ------------------------------------------------------------ fontes locais

// NUVIO: as pastas de colecao da conta. Zero pedidos — ja estao em memoria
// (sync_pull_collections -> col_definir_json). Uma pasta por lista, com o GRUPO
// como autor: e assim que a pessoa reconhece de onde ela veio na conta.
static int montarNuvio(void) {
  int i, n = 0;
  for (i = 0; i < col_n() && n < LST_MAX; i++) {
    const ColFolder *f = col_folder(i);
    LstLista *d;
    if (!f || !f->title[0] || !f->nSources) continue;
    d = &tabela[n];
    memset(d, 0, sizeof *d);
    d->fonte = LST_NUVIO;
    d->itens = -1;
    d->curtidas = -1;
    snprintf(d->titulo, sizeof d->titulo, "%s", f->title);
    snprintf(d->autor, sizeof d->autor, "%s", f->group);
    snprintf(d->colId, sizeof d->colId, "%s", f->id);
    n++;
  }
  if (n < LST_MAX) {
    LstLista *d = &tabela[n++];
    memset(d, 0, sizeof *d);
    d->fonte = LST_NUVIO;
    snprintf(d->titulo, sizeof d->titulo, "Músicas");
    snprintf(d->colId, sizeof d->colId, "musicas");
    d->curtidas = -1;
    MusSalva saved[MUS_GUARDADAS_MAX];
    d->itens = mus_listar(saved, MUS_GUARDADAS_MAX);
  }
  nTabela = n;
  if (!n) snprintf(aviso, sizeof aviso,
                   "Nenhuma coleção na sua conta Nuvio ainda");
  return n;
}

static int montarFixadas(void) {
  int i, n = 0;
  lerFixas();
  for (i = 0; i < nFixas && n < LST_MAX; i++) {
    LstLista *d = &tabela[n++];
    memset(d, 0, sizeof *d);
    d->fonte = fixas[i].fonte;
    d->itens = -1;
    d->curtidas = -1;
    snprintf(d->titulo, sizeof d->titulo, "%s", fixas[i].titulo);
    snprintf(d->autor, sizeof d->autor, "%s", fixas[i].autor);
    snprintf(d->midia, sizeof d->midia, "%s", fixas[i].midia);
    snprintf(d->colId, sizeof d->colId, "%s", fixas[i].id);
  }
  nTabela = n;
  if (!n) snprintf(aviso, sizeof aviso,
                   "Nada fixado ainda. Abra uma lista e escolha Fixar na Biblioteca.");
  return n;
}

void lst_pedir(int fonte) {
  pthread_mutex_lock(&trava);
  aviso[0] = 0; nTabela = 0;
  pthread_mutex_unlock(&trava);
  if (fonte == LST_NUVIO) montarNuvio();
}

void lst_pedir_fixadas(void) {
  pthread_mutex_lock(&trava);
  aviso[0] = 0;
  pthread_mutex_unlock(&trava);
  montarFixadas();
}

int lst_carregando(void) { return 0; }
int lst_n(void) {
  int v;
  pthread_mutex_lock(&trava); v = nTabela; pthread_mutex_unlock(&trava);
  return v;
}
// COPIA, e nao ponteiro para a tabela. O anel de quatro existe porque `lst_lista(0)` e `lst_lista(1)` na
// MESMA expressao sao normais em quem desenha e comparam duas listas — com um
// slot so, os dois ponteiros apontariam para a segunda. Nao e teoria: foi o que
// o teste apanhou. O valor vale ate a QUINTA chamada seguinte.
const LstLista *lst_lista(int i) {
  static LstLista anel[4];
  static int vez;
  const LstLista *r = NULL;
  pthread_mutex_lock(&trava);
  if (i >= 0 && i < nTabela) {
    anel[vez] = tabela[i];
    r = &anel[vez];
    vez = (vez + 1) & 3;
  }
  pthread_mutex_unlock(&trava);
  return r;
}
const char *lst_aviso(void) {
  static char copia[160];
  pthread_mutex_lock(&trava);
  snprintf(copia, sizeof copia, "%s", aviso);
  pthread_mutex_unlock(&trava);
  return copia;
}

#endif
// ------------------------------------------------------------ itens da lista

static pthread_mutex_t itTrava = PTHREAD_MUTEX_INITIALIZER;
static CatItem *itens;
static int      nItens, itProprios;   // itProprios: the items are ours (music, tests)
static int      itInjetado;   // so os testes (lst_teste_itens)

void lst_abrir(const LstLista *l, const char *midia) {
  if (!l || itInjetado) return;
  pthread_mutex_lock(&itTrava);
  nItens = 0;
  itProprios = 0;
  pthread_mutex_unlock(&itTrava);
  (void)midia;

  if (l->fonte == LST_NUVIO && !strcmp(l->colId, "musicas")) {
    MusSalva saved[MUS_GUARDADAS_MAX];
    int n = mus_listar(saved, MUS_GUARDADAS_MAX);
    CatItem *copy = n ? calloc((size_t)n, sizeof *copy) : NULL;
    if (n && !copy) return;
    for (int i = 0; i < n; i++) {
      snprintf(copy[i].imdb, sizeof copy[i].imdb, "%s", saved[i].imdb);
      snprintf(copy[i].titulo, sizeof copy[i].titulo, "%s", saved[i].titulo);
      snprintf(copy[i].tipo, sizeof copy[i].tipo, "%s", saved[i].temp ? "series" : "movie");
    }
    pthread_mutex_lock(&itTrava);
    free(itens); itens = copy; nItens = n; itProprios = 1;
    pthread_mutex_unlock(&itTrava);
    return;
  }
  // NUVIO: a pasta ja tem as fontes dela. A primeira e a que a tela de colecao
  // (vertudo.c) tambem abriria — mesma regra, mesmo resultado.
  { int i;
    for (i = 0; i < col_n(); i++) {
      const ColFolder *f = col_folder(i);
      if (!f || strcmp(f->id, l->colId) || !f->nSources) continue;
      if (f->sources[0].prov[0]) desc_vertudo_fonte(&f->sources[0]);
      // Base vazia = nao coube no atalho da fonte (colecoes.c): a inteira esta
      // na tabela de addons.
      else desc_vertudo_filtro(f->sources[0].base[0] ? f->sources[0].base
                               : addons_base_por_id(f->sources[0].addonId), f->sources[0].type,
                               f->sources[0].catId, f->sources[0].genre);
      return;
    } }
}

// GANCHO DE TESTE/CAPTURA: poe `n` itens como se a lista aberta os tivesse
// baixado, e faz lst_abrir deixa-los em paz. Sem rede nenhuma lista tem item, e
// o resumo do menu de contexto (ctxmenu.c) so se julga com eles na tela.
void lst_teste_itens(const CatItem *v, int n) {
  CatItem *copy = n > 0 ? malloc(sizeof *copy * (size_t)n) : NULL;
  if (n > 0 && !copy) return;
  if (n > 0) memcpy(copy, v, sizeof *copy * (size_t)n);
  pthread_mutex_lock(&itTrava);
  free(itens); itens = copy;
  nItens = n; itProprios = 1; itInjetado = n > 0;
  pthread_mutex_unlock(&itTrava);
}

int lst_itens_n(void) {
  int v;
  pthread_mutex_lock(&itTrava);
  v = itProprios ? nItens : -1;
  pthread_mutex_unlock(&itTrava);
  // #366: a Biblioteca mostra a lista recebida, nao a projecao da descoberta.
  return v >= 0 ? v : desc_vertudo_n_bruto();
}

int lst_item(int i, CatItem *dst) {
  int own, ok = 0;
  pthread_mutex_lock(&itTrava);
  own = itProprios;
  if (own && dst && i >= 0 && i < nItens) { *dst = itens[i]; ok = 1; }
  pthread_mutex_unlock(&itTrava);
  if (own) return ok;
  return desc_vertudo_item_bruto(i, dst);
}

int lst_itens_carregando(void) {
  int own;
  pthread_mutex_lock(&itTrava); own = itProprios; pthread_mutex_unlock(&itTrava);
  return own ? 0 : desc_vertudo_carregando();
}

void lst_itens_mais(void) {
  int own;
  pthread_mutex_lock(&itTrava);
  own = itProprios;
  pthread_mutex_unlock(&itTrava);
  if (!own) desc_vertudo_mais();
}

#ifndef LST_SO_ITENS
void lst_abrir_sessao(void) {
  lst_esquecer();
  pthread_mutex_lock(&trava);
  nTabela = 0;
  pthread_mutex_unlock(&trava);
  pthread_mutex_lock(&itTrava);
  free(itens); itens = NULL;
  nItens = itProprios = itInjetado = 0;
  pthread_mutex_unlock(&itTrava);
  lst_iniciar();
}
#endif
