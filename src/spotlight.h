#include "arteurl.h"
// THE SEARCH BOX OF SETTINGS AND OF THE USAGE GUIDE, over the Settings screen. Titles, people and channels are the Search
// tab's business (busca.h), which also borrows SpotPedido for the person it asks to open.
#ifndef NV_SPOTLIGHT_H
#define NV_SPOTLIGHT_H
#include <SDL2/SDL.h>

// Teclas sinteticas (ver o topo): quem traduz o controle manda estas.
#define SPOT_TECLA_VOZ   SDLK_F6
#define SPOT_TECLA_ABRIR SDLK_F5

// Busca somente preferencias locais, sem consultas de catalogo/pessoas nem historico.
void spot_abrir_ajustes(int voz);
// "Buscar no guia" (Guia de uso): os recursos do guia e os ajustes que casam.
void spot_abrir_guia(void);
// Reabre a busca local após abrir um resultado, restaurando consulta e foco.
void spot_reabrir_ajustes(void);
void spot_fechar(void);
int  spot_aberto(void);
// Ainda na tela (aberto ou saindo na animacao).
int  spot_visivel(void);
// Entrada assentada: o fundo de tras pode ser congelado (ver app.c).
int  spot_cheio(void);
void spot_evento(const SDL_Event *e);
void spot_atualizar(float dt, Uint32 agora);
// `veuPronto` = 1 quando o veu ja foi pintado na copia congelada do fundo.
void spot_desenhar(Uint32 agora, int veuPronto);
// O veu de tela inteira, para quem congela o fundo pinta-lo dentro da copia.
void spot_veu(void);

// O que a pessoa escolheu. Consumido na leitura, como busca_pediu_abrir.
enum {
  SPOT_NADA = 0,
  SPOT_PESSOA,      // indice = titulo de onde a pessoa veio (-1 = veio do
                    // TMDB: abre por tituloTmdb/tituloTipo); tmdb/nome/arte
  SPOT_AJUSTE,      // indice = OpcaoId estavel da preferencia
  SPOT_GUIA         // indice = recurso do Guia de uso (ajustes_guia_ir)
};
typedef struct {
  int  tipo;
  int  indice;
  long tmdb;
  long tituloTmdb;
  char tituloTipo[8];
  char id[80];
  char nome[140];
  char arte[NV_ARTE_URL_MAX];
  char base[600];
} SpotPedido;
int  spot_pediu(SpotPedido *p);

// Texto que veio de fora (ditado, testes): substitui o campo.
void spot_texto_externo(const char *t);
const char *spot_consulta(void);
// Para testes: quantas linhas a lista tem, o tipo e o texto da linha i e a
// linha focada (-1 com o foco no teclado).
int  spot_n_linhas(void);
int  spot_linha_tipo(int i);
const char *spot_linha_texto(int i);
int  spot_linha_focada(void);
// Para testes: o teclado do app esta aberto? Foco na barra (1 campo, 2
// microfone, 0 fora dela)? Altura atual do corpo (0 = so a barra).
int  spot_teclado_app_aberto(void);
int  spot_foco_campo(void);
float spot_altura_corpo(void);
#endif
