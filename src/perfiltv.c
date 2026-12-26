// Tabela de padroes por aparelho e regra de comparacao do otimizador. Ver
// perfiltv.h para o porque de morar tudo aqui.
//
// A TABELA (RAM = MemTotal na LG, navigator.deviceMemory no Tizen):
//
//   aparelho            textura  teto   fios rede  heroi
//   LG sem MemTotal       96     160       4       1920
//   LG  < 800 MB          48      64       2       1280   webOS 3 de 2016
//   LG  < 1,2 GB          48      64       2       1280   webOS 3/4 de 1 GB
//   LG  < 2 GB           128     160       4       1920   webOS 4/5 menores
//   LG  < 3 GB (C9)      128     300       4       1920   medido na C9
//   LG >= 3 GB           192     512       4       1920   C1/C2/C3
//   Samsung sem devMem    96      96       2       1280
//   Samsung <= 1 GB       64      64       2       1280
//   Samsung 2 GB          96      96       2       1280*
//   Samsung >= 4 GB      128     128       2       1280*
//   (* 1920 so com Qualidade da imagem = Alta, regra de tetoDoHeroi)
//
// DE ONDE SAIU CADA COLUNA:
// - textura/teto: a escada que ja existia em tex_cache.c (orcamentoMB e
//   tetoPermitidoMB), movida para ca SEM mudar numero. O relatorio da C9 de
//   22/09 (2245 MB, build alto-cache de 300 MB) confirma o degrau de 128: a
//   sessao inteira de diagnostico usou 35 MB e 44 texturas, zero pendentes e
//   zero quentes despejadas — 128 cobre isso com 3,6x de folga, e 300 fica
//   como TETO que o modo Qualidade pode pedir, nao como padrao.
// - LG < 1,2 GB desceu de 64/96 para 48/64 (23/09/2026, registros 1720-1774,
//   MemTotal=964 MB, 36 sessoes). O rss acompanha o orcamento cheio: sessoes
//   com texturas em ~25 MB ficaram em rss ~125 MB, e as que encheram os 64 MB
//   (63,9) ficaram em rss 188-198 MB. Nove sessoes dessa pessoa morreram sem
//   se despedir com ultimo=vivo e rss 112-195 MB. QUE A TV MATOU POR MEMORIA E
//   HIPOTESE (nao ha log do sistema); o que e medido e o rss subir com as
//   texturas. A tela mais cheia do registro usou 26 MB (tela=27/26.2MB), entao
//   48 ainda cobre a tela com folga, e o preco e redecodificar mais ao voltar.
//   O agregado de 23/09 (tools/diag-agregado.py) propunha 96 para esta faixa,
//   mas so porque a replica da tabela no script ainda dizia 64/96; os
//   relatorios com pico 61,7/64 MB sao de builds de antes do 48. Fica 48/64.
// - LG 1,2-2 GB subiu de 96 para 128 (23/09/2026, agregado de ~38 relatorios
//   diagnostico=v2): nesta faixa o pico chegou a 160 de 160 MB e houve arte
//   VISIVEL despejada em 12 de 27 relatorios. 128 e o degrau seguinte da
//   escada, abaixo do teto de 160 que ja valia; fios e heroi nao mudam.
// - fios de rede: o build cria 4 na LG e 2 no Tizen (NV_TEX_FIOS_REDE). Na LG
//   de 1 GB ficam 2 ativos: cada fio segura um corpo baixado ate o decode
//   (ate 12 MB de fundo), e 4 corpos em voo numa TV com ~300 MB livres e o
//   caminho do OOM que no webOS fecha o app sem aviso. No Tizen os 2 seguem:
//   cada fetch passa pelo fio principal (nota de ADD_FIOS em addons.c), e
//   ninguem mediu 1 melhor que 2 na Samsung.
// - heroi: 1920 e a largura do painel (8,3 MB por arte). 1280 custa 3,7 MB e
//   e o teto de fabrica do Tizen (heap fixo de 256 MiB; registro 1450: fundos
//   grandes levaram o heap a 5,7 MiB livres e a Aborted(OOM)). Na LG abaixo de
//   1,2 GB o heroi desce ao mesmo 1280 pelo mesmo motivo de RAM.
#include "perfiltv.h"
#include "layout.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// A TABELA DO .tpk NATIVO (PTV_TPK, 29/09/2026). Ate aqui o .tpk caia no ramo
// da LG (ptv_plataforma so conhecia __EMSCRIPTEN__), entao uma Samsung 2019 de
// 1108 MB recebia a faixa "LG < 1,2 GB": 48 MB de textura, 2 fios, heroi 1280.
// Aquela faixa desceu por OOM do webOS (registros 1720-1774), que NINGUEM
// mediu na Samsung nativa. O que foi medido nela (registro D1 8825, Tizen 5.0,
// Mali-TDVX, 1108 MB): textura em 47,6 de 48 MB com ate ~150 despejos por
// janela de 3 s — o cache gira o tempo todo.
//
//   aparelho (MemTotal)   textura  teto   fios rede  heroi
//   tpk sem MemTotal        96      96       4       1280
//   tpk  < 1,2 GB           64      96       2       1280
//   tpk  < 2,5 GB           96     160       4       1280 (1920 com >= 2 GB e GPU nao fraca)
//   tpk >= 2,5 GB          128     256       4       1920 (1280 com GPU fraca)
//
// - textura < 1,2 GB: 64, um degrau acima dos 48 que despejavam ~150 por
//   janela, e o mesmo numero que o .wgt ja usa na Samsung de 1 GB. NAO e
//   medido que 64 cabe sem o sistema matar o app: e o palpite conservador, e
//   o `rss=` do relatorio de FPS e quem confirma na TV.
// - fios: o .tpk cria 4 (NV_TEX_FIOS_REDE nativo, curl proprio como na LG);
//   abaixo de 1,2 GB ficam 2 pelo mesmo motivo de memoria da LG (cada fio
//   segura um corpo baixado ate o decode).
// - heroi: GPU fraca fica em 1280 em qualquer RAM. A arte de tela cheia e o
//   maior desenho da home; 1280 e 3,7 MB contra 8,3 MB de 1920, e numa GPU
//   presa em preenchimento cada byte lido por quadro conta.
static int gpuFraca = 0;
void ptv_definir_gpu_fraca(int f) { gpuFraca = f ? 1 : 0; }
int  ptv_gpu_fraca_atual(void) { return gpuFraca; }

static int gpuUtgardAtual = 0;
void ptv_definir_gpu_utgard(int u) { gpuUtgardAtual = u ? 1 : 0; }
int  ptv_gpu_utgard_atual(void) { return gpuUtgardAtual; }

int ptv_gpu_utgard(const char *r) {
  const char *m = r ? strstr(r, "Mali-") : NULL;
  return m && m[5] == '4' && m[6] >= '0' && m[6] <= '9';
}

int ptv_gpu_fraca(const char *r) {
  const char *m;
  if (!r) return 0;
  m = strstr(r, "Mali-");
  if (!m) return 0;
  m += 5;
  // Utgard (Mali-400/450/470): so GLES2, o mais fraco de todos.
  if (ptv_gpu_utgard(r)) return 1;
  // Midgard (Mali-T6xx/T7xx/T8xx) e o "Mali-TDVX" que a Samsung rebatiza.
  if (m[0] == 'T') return 1;
  return 0;
}

PtvPlataforma ptv_plataforma(void) {
  return PTV_LG;
}

// Android previously used PTV_LG. Preserve its budgets and mode behavior
// until physical-device measurements justify a separate resource policy.
const char *ptv_plataforma_nome(PtvPlataforma p) {
  switch (p) {
    case PTV_LG: return "lg";
    case PTV_TIZEN: return "tizen_wgt";
    case PTV_TPK: return "tizen_tpk";
    case PTV_ANDROID: return "android";
    default: return "unknown";
  }
}

// Cache contract budgets. Keep docs/cache-capas.md and its SHA256 in sync.
PtvCache ptv_cache(PtvPlataforma p, long mem) {
  PtvCache c = {2, 96, 48, 8, 512, 1024, 5};
  if (!mem || mem < 1200) { c.fileiras = 1; c.decodeMb = 64; }
  if (p == PTV_ANDROID) {
    c.decodeMb = ptv_tex_auto_mb(p, mem) / 2;
    if (c.decodeMb < 64) c.decodeMb = 64;
    if (c.decodeMb > 96) c.decodeMb = 96;
    c.discoMb = 64;
  } else if (p == PTV_TIZEN) c.discoMb = 48;
  return c;
}

int ptv_tex_auto_mb(PtvPlataforma p, long mem) {
  if (p == PTV_ANDROID) {
    if (!mem || mem < 1500) return 32;
    // Keep several poster rows resident; OS memory pressure still trims the cache.
    if (mem < 2000) return 96;
    if (mem < 3000) return 160;
    if (mem < 4000) return 192;
    return 256;
  }
  if (p == PTV_TPK) {
    if (!mem) return NV_TEX_ORCAMENTO_MB;
    if (mem < 1200) return 64;
    if (mem < 2500) return 96;
    return 128;
  }
  if (p == PTV_TIZEN) {
    if (!mem) return NV_TEX_ORCAMENTO_MB;
    if (mem <= 1024) return 64;
    if (mem < 4096) return 96;
    return 128;
  }
  if (!mem) return NV_TEX_ORCAMENTO_MB;
  if (mem < 1200) return 48;
  if (mem < 3000) return 128;   // 1,2-2 GB e a C9: ver a tabela no topo
  return 192;
}

int ptv_tex_teto_mb(PtvPlataforma p, long mem) {
  if (p == PTV_ANDROID) return ptv_tex_auto_mb(p, mem);
  if (p == PTV_TIZEN) return ptv_tex_auto_mb(p, mem);
  if (p == PTV_TPK) {
    if (!mem || mem < 1200) return 96;
    if (mem < 2500) return 160;
    return 256;
  }
  if (!mem) return 160;
  if (mem < 1200) return 64;
  if (mem <= 1300) return 128;
  if (mem < 2000) return 160;
  if (mem < 3000) return p == PTV_ANDROID ? 192 : 300;
  return 512;
}

int ptv_fios_rede_max(PtvPlataforma p) { return p == PTV_TIZEN ? 2 : 4; }

// Fios que a RAM aceita: a LG abaixo de 1 GB fica nos 2 da tabela em
// QUALQUER perfil — padrao, candidato de Qualidade ou perfil salvo. Antes so
// o padrao respeitava isso; o candidato de Qualidade pedia ptv_fios_rede_max
// (4), e LGs de 658 MB aprovaram 64 MB com 4 fios (diagnostico de campo,
// pessoas 80cd1a98 e f9f204be) — os 4 corpos em voo que a tabela evita.
static int fiosTeto(PtvPlataforma p, long mem) {
  // The LG of 1 GB (1091 MB): 3. With 2, one server that did not answer held half of the loading for 8 s.
  if (p == PTV_LG && mem >= 1000 && mem < 1200) return 3;
  if ((p == PTV_LG || p == PTV_ANDROID || p == PTV_TPK) && mem && mem < 1200) return 2;
  return ptv_fios_rede_max(p);
}

// Teto de heroi que a RAM aceita. No Tizen 1920 so passa com 2 GB ou mais
// (a mesma linha de tetoDoHeroi); abaixo disso, 1280 sempre.
int ptv_heroi_max(PtvPlataforma p, long mem) {
  if (p == PTV_TIZEN) return mem >= 2000 ? 1920 : 1280;
  if (p == PTV_TPK && !mem) return 1280;
  if (mem && mem <= 1300) return 1280;
  return 1920;
}

// Trailer em MP4 progressive (#584): sem ABR, o Samsung mostra o que ja baixou,
// entao o 1080p chega borrado e demora a firmar. Em Automatico (teto 0) a TV
// Samsung de 2 GB ou menos comeca no 720p. `alt` vem em ordem decrescente;
// devolve o indice da maior definicao que nao passa do teto (ou a menor).
int ptv_trailer_indice(PtvPlataforma p, long mem, int teto, const int *alt, int n) {
  int i;
  if (!teto && (p == PTV_TIZEN || p == PTV_TPK) && mem > 0 && mem <= 2048) teto = 720;
  for (i = 0; i < n; i++) if (!teto || alt[i] <= teto) return i;
  return n - 1;
}

// Teto duro (Android fraco): -1 quando nem a menor definicao cabe no teto.
int ptv_trailer_indice_duro(PtvPlataforma p, long mem, int teto, const int *alt, int n) {
  int i = ptv_trailer_indice(p, mem, teto, alt, n);
  return (teto && alt[i] > teto) ? -1 : i;
}

void ptv_padrao(PtvPlataforma p, long mem, PtvPerfil *out) {
  if (!out) return;
  out->texMb = ptv_tex_auto_mb(p, mem);
  out->fiosRede = fiosTeto(p, mem);
  // Padrao do Tizen e 1280 mesmo com 2 GB: 1920 la e escolha de quem pos a
  // qualidade em Alta, nunca o padrao (ver a tabela no topo).
  out->heroiLarg = p == PTV_TIZEN ? 1280 : ptv_heroi_max(p, mem);
  // .tpk: 1920 so com 2 GB ou mais E GPU que nao e das fracas (tabela acima).
  if (p == PTV_TPK && (gpuFraca || mem < 2000)) out->heroiLarg = 1280;
  // Utgard (#286, registro 1V5YJY): o heroi decodificado a 1280 chegava depois
  // do prazo de 600 ms em 26 de 55 trocas, e a TV so tem 2 fios de decode. 960
  // tem 56% dos pixels de 1280 (decode e upload menores) e a tela de 1920 ja
  // ampliava a arte; GPUs que nao sao Utgard continuam em 1280/1920.
  if (p == PTV_TPK && gpuUtgardAtual) out->heroiLarg = 960;
}
