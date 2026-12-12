#ifndef NV_FONTEFALHA_H
#define NV_FONTEFALHA_H

#include "fontefiltro.h"

// Limites contam links distintos, incluindo o primeiro; nunca repeticoes de
// transporte/decoder do mesmo link. A configuracao nao contem credenciais.
#define FONTEFALHA_MAX_LINKS 10
#define FONTEFALHA_LINKS_ADDON 5   // Nuvio_GO: links por add-on, fixo (nao ha mais ajuste)
#define FONTEFALHA_MAX_ADDONS 128
#define FONTEFALHA_CHAVE 40

typedef struct {
  char chave[FONTEFALHA_CHAVE];
  int limite;
} FonteFalhaAddon;
typedef struct {
  int provedores, addons;
  int ordem[4], limites[4];
  int nAddons;
  FonteFalhaAddon addon[FONTEFALHA_MAX_ADDONS];
  FonteFiltroConfig filtro;
} FonteFalhaConfig;

// Chamar com o diretorio de dados ao iniciar ajustes. Setters gravam antes
// de publicar a mudanca e retornam 0 se a gravacao falhar.
void fontefalha_dir(const char *dir);
// A escolha de compartilhar pertence ao perfil, definida pelos Ajustes.
// A primeira copia privada parte de fontefalha.txt; arquivos existentes sao
// preservados. Selecionar um arquivo recarrega a configuracao sem regrava-lo.
int fontefalha_preparar_privado(const char *arquivo);
int fontefalha_arquivo(const char *arquivo);
void fontefalha_config_ler(void);
void fontefalha_config(FonteFalhaConfig *saida);
int fontefalha_provedores(void);
int fontefalha_addons(void);
void fontefalha_filtro(FonteFiltroConfig *saida);
int fontefalha_filtro_definir(const FonteFiltroConfig *filtro);
int fontefalha_filtro_ativo(void);
int fontefalha_definir_provedores(int sim);
int fontefalha_definir_addons(int sim);
int fontefalha_provedor_posicao(int servico);
int fontefalha_provedor_limite(int servico);
int fontefalha_provedor_mover(int servico, int delta);
int fontefalha_provedor_definir_limite(int servico, int limite);
// Identifica INSTANCIA pela base completa, sem guardar sua URL/token.
void fontefalha_addon_chave(const char *base, char *dst, unsigned n);
// Sincroniza addons instalados: preserva a ordem/limites existentes, novos
// entram ao fim. Nao grava nem remove preferencias de addons ausentes.
void fontefalha_addons_registrar(const char *const *chaves, int n);
int fontefalha_addon_posicao(const char *chave);
int fontefalha_addon_limite(const char *chave);
int fontefalha_addon_mover(const char *chave, int delta);
int fontefalha_addon_definir_limite(const char *chave, int limite);

#endif
