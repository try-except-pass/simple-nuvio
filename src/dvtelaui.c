// O DESENHO DA TELA DO DOLBY VISION EM MKV (dvtela.h).
//
// O QUE A PESSOA VE. A arte do titulo tao desfocada que so fica a cor, um veu
// escuro e, no meio, um cartao de vidro (o mesmo material das ilhas e das
// novidades): a esquerda o que esta acontecendo, em passos que so acendem com
// o sinal real do backend; a direita uma ilustracao do que e Dolby Vision em
// MKV — a imagem HDR10 e, por cima, a camada do Dolby Vision. A camada de
// cima flutua separada enquanto o arquivo e lido, acende quando o perfil
// aparece no cabecalho e desce ate encaixar na de baixo conforme o caminho
// abre e a TV aceita o fluxo. Nada aqui anda por relogio: o relogio so faz a
// camada respirar e a varredura de leitura passar.
//
// CUSTO (C9, 60 fps): nenhuma passada de desfoque por quadro. O fundo e a
// copia 96x54 ja desfocada da arte (gfx_desfocado, gerada uma vez) esticada,
// um veu e uns vinte retangulos pequenos. Com Animacoes reduzidas tudo nasce
// no lugar (anim_mola* obedecem a politica) e a varredura fica parada.
#include "dvtela.h"
#include "ajustes.h"
#include "anim.h"
#include "botoes.h"
#include "corviva.h"
#include "gfx.h"
#include "idioma.h"
#include "layout.h"
#include "plrui.h"
#include "tex_cache.h"
#include "text.h"
#define NV_ESCALA_TELA_ATIVA
#include "escala.h"
#include "ponteiro.h"
#include <math.h>
#include <stdio.h>
#include <string.h>

#define C_W        1320.0f
#define C_H         720.0f
#define C_RAIO       40.0f
#define C_PAD        64.0f
#define COL_W       700.0f       // coluna do texto
#define IL_W        420.0f       // a ilustracao
#define LIN_H        50.0f       // um passo
#define PLACA_W     340.0f
#define PLACA_H     118.0f

static char arteUrl[600];
static Uint32 ultQuadro;
#ifdef NV_SHOT_HOOKS
static Uint32 relogioFixo;
void dvtela_shot_relogio(Uint32 ms) { relogioFixo = ms; }
#endif

// As molas do desenho (independentes da maquina, que so diz o estado). Uma
// instancia e a da tela de verdade; a previa das novidades tem a propria.
typedef struct {
  float vao, vaoV;          // 1 = camada solta no alto, 0 = encaixada
  float luz, luzV;          // a camada do DV acesa (perfil achado)
  float linhaAudio;         // a linha do audio abrindo espaco
  float feito[DVT_PASSOS], feitoV[DVT_PASSOS];
} Molas;
static Molas molas = { .vao = 1.0f };

void dvtela_definir_arte(const char *url) {
  snprintf(arteUrl, sizeof arteUrl, "%s", url ? url : "");
}

// "A_TRUEHD" -> "TrueHD": como o app chama o codec em todo lugar.
static const char *nomeCodec(const char *c) {
  if (!c || !*c) return "";
  if (!strcmp(c, "A_TRUEHD") || !strncmp(c, "A_MLP", 5)) return "TrueHD";
  if (!strcmp(c, "A_EAC3")) return "E-AC-3";
  if (!strcmp(c, "A_AC3")) return "AC-3";
  if (!strncmp(c, "A_DTS", 5)) return "DTS";
  if (!strncmp(c, "A_AAC", 5)) return "AAC";
  if (!strcmp(c, "A_FLAC")) return "FLAC";
  if (!strcmp(c, "A_OPUS")) return "Opus";
  return c[0] == 'A' && c[1] == '_' ? c + 2 : c;
}

// ------------------------------------------------------------------- os passos
typedef struct { const char *icone; char rot[96]; int feito, atual, visivel; } Linha;

static int montarLinhas(const DvtelaEstado *e, Linha L[DVT_PASSOS]) {
  int i, atual = -1;
  memset(L, 0, sizeof(Linha) * DVT_PASSOS);
  L[DVT_PASSO_LER].icone = "aj_file-text";
  snprintf(L[DVT_PASSO_LER].rot, sizeof L[0].rot, "%s", i18n("Lendo o arquivo"));
  L[DVT_PASSO_LER].feito = e->passo >= DVT_PASSO_ACHOU;
  L[DVT_PASSO_ACHOU].icone = "aj_sparkles";
  if (e->perfil > 0) snprintf(L[DVT_PASSO_ACHOU].rot, sizeof L[0].rot, i18n("Dolby Vision perfil %d"), e->perfil);
  else snprintf(L[DVT_PASSO_ACHOU].rot, sizeof L[0].rot, "%s", i18n("Procurando o Dolby Vision"));
  L[DVT_PASSO_ACHOU].feito = e->perfil > 0;
  L[DVT_PASSO_AUDIO].icone = "aj_audio-lines";
  if (e->audioTrocado)
    snprintf(L[DVT_PASSO_AUDIO].rot, sizeof L[0].rot, i18n("Áudio %s trocado por %s"),
             nomeCodec(e->audioDe), nomeCodec(e->audioPara));
  L[DVT_PASSO_AUDIO].feito = 1;
  L[DVT_PASSO_ABRIR].icone = "aj_download";
  snprintf(L[DVT_PASSO_ABRIR].rot, sizeof L[0].rot, "%s", i18n("Abrindo a fonte"));
  L[DVT_PASSO_ABRIR].feito = e->passo >= DVT_PASSO_IMAGEM;
  L[DVT_PASSO_IMAGEM].icone = "aj_image";
  snprintf(L[DVT_PASSO_IMAGEM].rot, sizeof L[0].rot, "%s", i18n("Preparando a imagem"));
  L[DVT_PASSO_IMAGEM].feito = 0;
  for (i = 0; i < DVT_PASSOS; i++) {
    L[i].visivel = i != DVT_PASSO_AUDIO || e->audioTrocado;
    if (L[i].visivel && !L[i].feito && atual < 0) atual = i;
  }
  if (atual >= 0) L[atual].atual = 1;
  return atual;
}

static int dvtPont;

// ------------------------------------------------------------------ o cartao
// As molas seguem o estado real (a mola2 parte macia e nao passa do alvo).
static void molasSeguir(Molas *m, const DvtelaEstado *e, float dt) {
  int i;
  float alvoVao = e->passo >= DVT_PASSO_IMAGEM ? 0.0f : e->passo >= DVT_PASSO_ABRIR ? 0.45f : 1.0f;
  Linha L[DVT_PASSOS];
  if (!e->ativa && e->saida == DVT_SAIDA_DV) alvoVao = 0.0f;
  m->vao = anim_mola2(&m->vaoV, m->vao, alvoVao, dt, 6.5f);
  m->luz = anim_mola2(&m->luzV, m->luz, e->perfil > 0 ? 1.0f : 0.0f, dt, 8.0f);
  m->linhaAudio = anim_mola(m->linhaAudio, e->audioTrocado ? 1.0f : 0.0f, dt, NV_MOLA_TELA);
  montarLinhas(e, L);
  for (i = 0; i < DVT_PASSOS; i++)
    m->feito[i] = anim_mola2(&m->feitoV[i], m->feito[i], L[i].feito ? 1.0f : 0.0f, dt, 14.0f);
}

static void molasZerar(Molas *m) {
  memset(m, 0, sizeof *m);
  m->vao = 1.0f;
}

// A CARA CINEMA (#205) E A DA ABERTURA NORMAL: desenharCinema (player.c) desenha
// arte, logo, anel e linhas — Centro ou Canto, com os ajustes de sempre — e chama
// estes dois encaixes. So a marca Dolby Vision e a UMA linha de passo sao daqui;
// ambas nascem e somem com a mola da tela, entao a troca entre a abertura normal
// e a do DV nunca mexe no resto.
#ifdef NV_SHOT_HOOKS
static GfxRect zonaMarca, zonaLinha, zonaMarcaAnt, zonaLinhaAnt;
void dvtela_abertura_zonas(float marca[4], float linha[4]) {
  marca[0] = zonaMarca.x; marca[1] = zonaMarca.y; marca[2] = zonaMarca.w; marca[3] = zonaMarca.h;
  linha[0] = zonaLinha.x; linha[1] = zonaLinha.y; linha[2] = zonaLinha.w; linha[3] = zonaLinha.h;
  // On a fade-out frame nothing draws; compare against the last active zone.
  if (marca[2] <= 0) memcpy(marca, &zonaMarcaAnt, sizeof zonaMarcaAnt);
  if (linha[2] <= 0) memcpy(linha, &zonaLinhaAnt, sizeof zonaLinhaAnt);
}
#define ZONA(z, r) do { (z) = (r); if ((r).w > 0) (z##Ant) = (r); } while (0)
#else
#define ZONA(z, r) ((void)0)
#endif

// A marca: DOLBY VISION espacada entre fios, acima do logo (topo = o topo dele).
// Centro: x e o meio, fios dos dois lados. Canto: x e a borda do logo, um fio so.
// Acende no acento quando o perfil aparece no arquivo.
void dvtela_abertura_marca(int canto, float x, float topo, float a) {
  float r, g, b, luz = molas.luz;
  a *= dvtela_alfa();
  ZONA(zonaMarca, ((GfxRect){ 0, 0, 0, 0 }));
  if (a < 0.004f) return;
  ajustes_acento(&r, &g, &b);
  { TxtLinha l = txt_linha(TXT_V3_SELO, "DOLBY VISION", 243, 242, 239, 255);
    float mx = canto ? x : x - l.w * 0.5f, my = topo - 52.0f, aw = (0.62f + 0.38f * luz) * a;
    ZONA(zonaMarca, ((GfxRect){ mx - 76.0f, my - 22.0f, l.w + 152.0f, l.h + 44.0f }));
    if (luz > 0.01f)
      gfx_rect((GfxRect){ mx - 60.0f, my - 22.0f, l.w + 120.0f, l.h + 44.0f }, 0, GFX_SOMBRA,
               1.0f, 0, 0, 0.5f, r, g, b, 0.22f * luz * a);
    txt_desenhar_alpha(l, mx, my, aw);
    gfx_cor((GfxRect){ mx + l.w + 20.0f, my + l.h * 0.5f, 56.0f, 1.0f }, 0.5f, 1, 1, 1, 0.35f * aw);
    if (!canto) gfx_cor((GfxRect){ mx - 76.0f, my + l.h * 0.5f, 56.0f, 1.0f }, 0.5f, 1, 1, 1, 0.35f * aw); }
}

// UMA linha de passo, so com o sinal real, na pilha de linhas sob/ao lado do anel
// (x e o meio no Centro e a borda no Canto). Devolve o quanto empurra as de baixo,
// pesado pela mola, para elas escorregarem em vez de pular.
float dvtela_abertura_linha(int canto, float x, float y, float a) {
  const DvtelaEstado *e = dvtela_estado();
  char lin[96];
  const char *p;
  float k = dvtela_alfa();
  a *= k;
  ZONA(zonaLinha, ((GfxRect){ 0, 0, 0, 0 }));
  if (a < 0.004f) return 34.0f * k;
  if (e->passo >= DVT_PASSO_IMAGEM) p = i18n("Preparando a imagem");
  else if (e->passo >= DVT_PASSO_ABRIR) p = i18n("Abrindo a fonte");
  else if (e->audioTrocado && e->passo >= DVT_PASSO_AUDIO)
    { snprintf(lin, sizeof lin, i18n("Áudio %s trocado por %s"), nomeCodec(e->audioDe), nomeCodec(e->audioPara)); p = lin; }
  else if (e->perfil > 0) { snprintf(lin, sizeof lin, i18n("Dolby Vision perfil %d"), e->perfil); p = lin; }
  else p = i18n("Lendo o arquivo");
  { TxtLinha l = txt_linha(TXT_G19M, p, 243, 242, 239, 255);
    float lx = canto ? x : x - l.w * 0.5f;
    txt_desenhar_alpha(l, lx, y, 0.92f * a);
    ZONA(zonaLinha, ((GfxRect){ lx, y, (float)l.w, (float)l.h })); }
  return 34.0f * k;
}

// When the DV status sits below existing loading lines, its exclusion band
// still covers the same region so switching cannot report false movement.
void dvtela_abertura_zona_linha(float y, float w) {
#ifdef NV_SHOT_HOOKS
  zonaLinha = (GfxRect){ 0, y, w > 0 ? w : NV_TELA_W, 34.0f };
#else
  (void)y; (void)w;
#endif
}


void dvtela_desenhar(Uint32 agora) {
  const DvtelaEstado *e = dvtela_estado();
  float a = dvtela_alfa(), dt;
  if (!dvtela_visivel() || a <= 0.002f) { ultQuadro = 0; return; }
#ifdef NV_SHOT_HOOKS
  if (relogioFixo) agora = relogioFixo;
#endif
  dt = ultQuadro ? (float)(agora - ultQuadro) / 1000.0f : 1.0f / 60.0f;
  if (dt > 0.1f || dt < 0.0f) dt = 1.0f / 60.0f;
  ultQuadro = agora;
  molasSeguir(&molas, e, dt);
  if (e->ativa && e->passo == DVT_PASSO_LER && e->perfil == 0 && agora - e->entrouEm < 50u) {
    // Tela nova: as molas comecam do comeco (a anterior pode ter acabado encaixada).
    molasZerar(&molas);
  }

  { // Both variants use the player's loading presentation.
    // A cinema nao tem botao nem desenho proprio (o player desenha, com os encaixes
    // acima): so o anteparo do ponteiro (o player por baixo nao o recebe).
    dvtPont = 0;
    if (e->ativa) {
      ponteiro_camada();
      if (a >= 0.999f) { ponteiro_alvo(0, 0, NV_TELA_W, NV_TELA_H, NULL, NULL, 0, 0); dvtPont = 1; }
    }
    return;
  }
}

