// LISTAS: o terceiro recorte da Biblioteca, ao lado de "Salvos" e "Coleção".
//
// A list here is a named set: a collection folder of the Nuvio account
// (colecoes.c). No network to list them; they are already in memory.
#ifndef NV_LISTAS_H
#define NV_LISTAS_H
#include "catalogo.h"
#include "colecoes.h"

// How many lists the screen shows.
#define LST_MAX      64
// Fixadas na Biblioteca. Teto pequeno de proposito: e uma tela de atalhos, nao
// um segundo catalogo, e cada fixada vira uma linha no arquivo do perfil.
#define LST_FIX_MAX  24
// Context-menu batch size.
#define LST_ITENS_MAX 120

// LST_TRAKT and LST_SIMKL are retired; the values stay so LST_NUVIO does not move.
typedef enum { LST_TRAKT = 0, LST_SIMKL, LST_NUVIO, LST_FONTE_N } LstFonte;

typedef struct {
  int  fonte;             // LstFonte
  char titulo[128];
  char autor[64];         // grupo da colecao
  char descricao[192];
  char colId[96];         // id da pasta de colecao (Nuvio)
  char midia[8];          // "MOVIE" | "TV" — ver a nota sobre tipo em listas.c
  int  itens;             // -1 quando a fonte nao informa
  int  curtidas;          // -1
} LstLista;

// --- ciclo de vida -----------------------------------------------------------
// Le as fixadas do perfil ATIVO (perfis_ativo()) e reaplica as que vao para a
// Home. Idempotente; chamar ao abrir a Biblioteca.
void lst_iniciar(void);
void lst_abrir_sessao(void); // cancela resultados antigos e recarrega fixadas sem apagar arquivos
// Solta o que esta em MEMORIA, sem tocar em arquivo. A proxima leitura recarrega
// do disco — e o par lst_esquecer/lst_iniciar e exatamente o que um reinicio do
// app faz, que e como o teste o usa.
void lst_esquecer(void);
// LOGOUT: solta a memoria E APAGA o arquivo do perfil ativo. As listas fixadas
// sao da conta que saiu; deixa-las no disco as devolveria para a proxima pessoa
// que usasse o mesmo perfil.
//
// FALTA UMA LINHA PARA ISTO ACONTECER SOZINHO, e ela mora no logout de
// ajustes.c, ao lado de `fil_esquecer()`:
//
//     fil_esquecer();
//     lst_esquecer_conta();      // <- esta
//
// Tentei pendurar em fil_esquecer para nao mexer em ajustes.c e QUEBROU
// tests/fileiras.sh: aquele teste compila fileiras.c SOZINHO, com dubles de
// dados_gravar/dados_ler, exatamente para nao arrastar rede nem disco — e o
// cabecalho dele diz isso. Uma dependencia de fileiras.c para ca desmonta essa
// garantia, que vale mais do que a conveniencia de nao editar outro arquivo.
void lst_esquecer_conta(void);

// --- catalogo de listas ------------------------------------------------------
// Fills the table with the lists of `fonte`.
void lst_pedir(int fonte);
// As FIXADAS do perfil, no lugar de uma fonte. Nao tem rede.
void lst_pedir_fixadas(void);

int  lst_carregando(void);
int  lst_n(void);
const LstLista *lst_lista(int i);
// Motivo de a lista ter vindo vazia, ja em portugues e pronto para i18n: "" =
// nao ha motivo a mostrar (veio cheia, ou ainda esta carregando).
const char *lst_aviso(void);

// --- fixar e levar para a Home -----------------------------------------------
int  lst_fixada(const LstLista *l);
int  lst_na_home(const LstLista *l);
// Fixa (ou desfixa) na Biblioteca. Grava na hora. Devolve o estado NOVO.
int  lst_alternar_fixada(const LstLista *l);
// Liga (ou desliga) a lista na Home. Devolve o estado NOVO.
//
// A Nuvio folder already is a collection: only its row in fileiras.c changes.
int  lst_alternar_home(const LstLista *l);
// 0 quando esta lista nao pode ir para a Home, com o motivo em `porque`.
int  lst_aceita_home(const LstLista *l, const char **porque);

// --- abrir uma lista ---------------------------------------------------------
// Comeca a carregar os itens de `l`.
void lst_abrir(const LstLista *l, const char *midia);
int  lst_itens_n(void);
int  lst_item(int i, CatItem *dst);
int  lst_itens_carregando(void);
// So para testes e capturas: itens de mentira na lista aberta; ver listas.c.
void lst_teste_itens(const CatItem *v, int n);
// Pede a proxima pagina, quando a fonte pagina.
void lst_itens_mais(void);


// Nome do arquivo de fixadas do perfil ativo. Exposto para o teste provar ONDE
// escreve.
const char *lst_arquivo(void);

#endif
