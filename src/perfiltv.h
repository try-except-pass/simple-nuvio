// PERFIL AUTOMATICO POR APARELHO: a UNICA tabela que diz quanto de textura,
// quantos fios de rede de arte e qual teto de heroi cada TV recebe.
//
// Existe porque a mesma regra morava em dois lugares (orcamentoMB e
// tetoPermitidoMB em tex_cache.c) e eles ja
// tinham descasado uma vez: o degrau "< 1,2 GB" do teto em Ajustes nao era o
// mesmo do NV_TEX_MB_FIXO. Aqui nao ha SDL, GL nem arquivo: e aritmetica pura.
//
// A tabela, e de onde veio cada numero, esta em perfiltv.c.
#ifndef NV_PERFILTV_H
#define NV_PERFILTV_H
#include <stddef.h>

// PTV_TPK = o .tpk NATIVO da Samsung (NV_TPK). Nao e o PTV_TIZEN: la o app
// vive no heap fixo de 256 MiB do WASM e as texturas no processo de GPU do
// navegador; aqui e um processo nativo como o da LG, com fios de rede proprios
// (curl) e as texturas no driver da TV. Tabela propria em perfiltv.c.
typedef enum { PTV_LG = 0, PTV_TIZEN = 1, PTV_TPK = 2, PTV_ANDROID = 3 } PtvPlataforma;

typedef struct {
  int texMb;      // orcamento de texturas, MB
  int fiosRede;   // fios de rede do cache de artes ativos (os criados sao o teto)
  int heroiLarg;  // teto de decodificacao da arte de tela cheia, px
} PtvPerfil;

// Build identity. Android retains the previous conservative native policy.
PtvPlataforma ptv_plataforma(void);
// Stable English identifiers for diagnostics; not a hardware recommendation.
const char *ptv_plataforma_nome(PtvPlataforma p);

// GPU FRACA, pelo GL_RENDERER (so vale para PTV_TPK). 1 = Mali de geracao
// antiga (Utgard "Mali-4xx", Midgard "Mali-T...", inclusive o "Mali-TDVX" das
// Samsung 2019 — registro 8825: 22-29 fps na home com a CPU ociosa). Aritmetica
// de texto, sem GL: gpunivel.c le a string e passa por ptv_definir_gpu_fraca.
int  ptv_gpu_fraca(const char *renderer);
// Utgard (Mali-400/450/470): o subconjunto mais fraco de ptv_gpu_fraca.
int  ptv_gpu_utgard(const char *renderer);
void ptv_definir_gpu_fraca(int fraca);
int  ptv_gpu_fraca_atual(void);
// 2.0.3 (#286, UA40N5300): a GPU e Utgard (Mali-400/450/470). So o .tpk marca
// (gpunivel.c); quem nao marca recebe 0 e nada muda. Liga a piramide de mipmap
// na CPU (tex_cache.c) e o heroi de 960 px (ptv_padrao, tex_cache.c).
void ptv_definir_gpu_utgard(int utgard);
int  ptv_gpu_utgard_atual(void);

// Orcamento automatico pela RAM (MemTotal na LG, deviceMemory no Tizen). 0 =
// RAM desconhecida.
int ptv_tex_auto_mb(PtvPlataforma p, long memMB);
// Artwork pipeline budgets, MiB unless named otherwise. See docs/cache-capas.md.
typedef struct {
  int fileiras, decodeMb, reservaDecodeMb, corpoMb, discoMb;
  int uploadKiB, uploadMs;
} PtvCache;
PtvCache ptv_cache(PtvPlataforma p, long memMB);
// O MAXIMO que a RAM permite (Ajustes e NV_TEX_MB_FIXO). No
// Tizen e o proprio automatico: medido, teto maior decodifica mais devagar.
int ptv_tex_teto_mb(PtvPlataforma p, long memMB);
// Fios de rede de arte que o build CRIA (o teto de ptv_perfil*.fiosRede).
int ptv_fios_rede_max(PtvPlataforma p);
int ptv_heroi_max(PtvPlataforma p, long memMB);

// Os padroes do aparelho: o que vale no arranque com Ajustes em Automatico.
void ptv_padrao(PtvPlataforma p, long memMB, PtvPerfil *out);
// Indice da definicao do trailer IMDb a tocar; teto 0 = Automatico (720p em Samsung <= 2 GB).
int ptv_trailer_indice(PtvPlataforma p, long memMB, int teto, const int *alt, int n);
int ptv_trailer_indice_duro(PtvPlataforma p, long memMB, int teto, const int *alt, int n);

#endif
