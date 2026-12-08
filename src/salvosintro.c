// Explicador de primeira vez do "Salvos". Ver salvosintro.h para o porque.
//
#include "salvosintro.h"
#include "salvos.h"
#include "catalogo.h"
#include "dados.h"
#include "ajustes.h"
#include "gfx.h"
#include "text.h"
#include "tex_cache.h"
#include "anim.h"
#include "layout.h"
#include "idioma.h"
#include "ponteiro.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define SI_ARQ "salvos-intro.txt"

// Mesma pegada do painel de Salvos, de proposito: o cartao que explica a
// novidade ocupa o lugar exato onde a novidade vai aparecer. Quem fechar o
// explicador e apertar a AZUL ve a camada nascer na mesma moldura.
#define SI_X        1120.0f
#define SI_W         776.0f
#define SI_Y          24.0f
#define SI_H        1032.0f
#define SI_PAD        44.0f
#define SI_INT      (SI_W - SI_PAD * 2.0f)
#define SI_MINI_W     84.0f
#define SI_MINI_H    126.0f
#define SI_N_MINI      6
#define SI_ABRIR_MS  260.0f
#define SI_FECHAR_MS 150.0f

static int aberto, decidido;
static float entrada;
// Cartazes de quem ja esta salvo, resolvidos UMA vez na abertura. Resolver por
// quadro voltaria ao catalogo 60 vezes por segundo para desenhar seis imagens
// que nao mudam enquanto o cartao esta em pe.
//
// A URL E COPIADA, e nao apontada para dentro do CatItem. Ver a nota longa em
// salvospainel.c: o vetor de itens do catalogo troca de bloco a cada
// republicacao e o bloco antigo e liberado. Guardar o ponteiro aqui derrubou o
// app na TV poucos segundos depois do arranque — e so na TV, porque no Mac sem
// conta o catalogo nunca era republicado.
static char minis[SI_N_MINI][NV_TEX_URL_MAX];   // o poster inteiro (#361)
static int nMinis;

int sintro_aberto(void) { return aberto; }

// Ate seis cartazes do que a pessoa ja tem salvo. A ordem e a mesma do painel:
// primeiro a lista local, depois o que o catalogo marcou como naLista. Com
// nenhum, o bloco inteiro some do cartao (ver o desenho) — uma fileira de seis
// retangulos cinza dizendo "Já na sua lista" seria pior que nao ter a fileira.
static void juntarMinis(void) {
  // A MESMA UNIAO DO PAINEL (salvos_uniao): um titulo com duas copias no
  // catalogo ("tt123" e "tt123:1:2") nao vira dois cartazes iguais aqui.
  static SalvosEntrada u[SALVOS_MAX + CAT_MAX];
  int i, n = salvos_uniao(u, (int)(sizeof u / sizeof u[0]));
  nMinis = 0;
  for (i = 0; i < n && nMinis < SI_N_MINI; i++) {
    const SalvoItem *s = u[i].local >= 0 ? salvos_item(u[i].local) : NULL;
    const CatItem *c = u[i].local < 0 ? cat_item(u[i].cat) : NULL;
    const char *p = s ? s->poster : (c ? c->poster : "");
    if (p[0]) snprintf(minis[nMinis++], sizeof minis[0], "%s", p);
  }
}

// Grava a marca. Sem pasta gravavel (dados_dir() vazio) isto e no-op e o cartao
// volta no proximo arranque; e honesto, e o log de dados.c ja disse por que nao
// ha pasta. Mesma escolha de registro.c.
static void marcarVisto(void) { dados_gravar(SI_ARQ, "1\n"); }

void sintro_primeira_vez(void) {
  char *s;
  if (decidido) return;
  decidido = 1;
  s = dados_ler(SI_ARQ);
  if (s) { free(s); return; }
  aberto = 1;
  juntarMinis();
}

void sintro_evento(const SDL_Event *e) {
  SDL_Keycode k;
  if (!aberto || e->type != SDL_KEYDOWN) return;
  k = e->key.keysym.sym;
  // OK and Back both dismiss and write the mark.
  if (k == SDLK_RETURN || k == SDLK_KP_ENTER || k == SDLK_SPACE ||
      k == SDLK_AC_BACK || k == SDLK_ESCAPE || k == SDLK_BACKSPACE ||
      k == SDLK_DELETE || e->key.keysym.scancode == NV_SCANCODE_BACK) {
    aberto = 0;
    marcarVisto();
  }
}

void sintro_atualizar(float dt, Uint32 agora) {
  (void)agora;
  if (!aberto && entrada < 0.002f) { entrada = 0.0f; return; }
  entrada = anim_rampa(entrada, aberto ? 1.0f : 0.0f, dt,
                       aberto ? SI_ABRIR_MS : SI_FECHAR_MS);
}

// A ILUSTRACAO. Nao ha renderizador de SVG neste app (ver gfx.h), entao "figura"
// quer dizer primitivas compostas: tres cartazes em leque, cada um um pouco
// mais claro que o de tras, e o disco branco do "+" encostado no da frente.
//
// Tres retangulos e um disco custam quatro desenhos de area pequena. A conta
// importa: gfx.c registra que DUAS camadas de tela cheia ja derrubavam esta
// Mali-G71 para ~40 fps, e este cartao ja paga um veu de tela cheia.
// O BOTAO, DESENHADO, ao lado da frase que o nomeia.
//
// So o nome nao basta numa TV: "CH+" e um rocker que nem todo mundo associa a
// palavra. O desenho responde antes da leitura — e e o que o dono pediu ao
// perguntar pela imagem do aviso.
//
// Uma forma so em todas as plataformas (dono: "padronizar ... o ch+"): a
// pastilha neutra com o rotulo "CH+". Antes eram tres desenhos — o botao azul
// da LG, o rocker da Samsung e esta pastilha no Android.
void sintro_tecla_atalho(float x, float y, float lado, float a) {
  float h = lado * 0.56f;
  GfxRect corpo = { x, y + (lado - h) * 0.5f, lado, h };
  GfxRect tecla = { corpo.x + 3.0f, corpo.y + 3.0f, corpo.w - 6.0f, corpo.h - 6.0f };
  gfx_cor(corpo, 0.42f, 0.16f, 0.17f, 0.20f, a);
  gfx_cor(tecla, 0.40f, 0.26f, 0.32f, 0.33f, a);
  { TxtLinha t = txt_linha(TXT_MINI, "CH+", 240, 242, 248, 255);
    txt_desenhar_alpha(t, tecla.x + (tecla.w - (float)t.w) * 0.5f,
                       tecla.y + (tecla.h - (float)t.h) * 0.5f, a); }
}

static void desenhaFigura(float cx, float y, float a) {
  static const float lum[3] = { 0.15f, 0.20f, 0.27f };
  int i;
  // O leque vai de cx-135 a cx+105 e o disco de cx+67 a cx+135: o conjunto fica
  // simetrico em cx, e o disco ENCOSTA no cartao da frente. Na primeira versao
  // ele comecava em cx+96, depois da borda do ultimo cartao — na captura da TV
  // o "+" aparecia solto no ar, sem relacao visivel com a pilha, e o conjunto
  // inteiro puxava para a direita.
  for (i = 0; i < 3; i++) {
    float w = 86.0f, h = 124.0f + (float)i * 6.0f;
    GfxRect c = { cx - 126.0f + (float)i * 69.0f, y + (float)(2 - i) * 6.0f, w, h };
    gfx_cor(c, 0.09f, lum[i], lum[i] + 0.004f, lum[i] + 0.014f, a);
  }
  { GfxRect d = { cx + 60.0f, y + 84.0f, 66.0f, 66.0f };
    gfx_cor(d, 0.5f, 0.95f, 0.96f, 0.98f, a);
    gfx_icone((GfxRect){ d.x + 18.0f, d.y + 18.0f, 30.0f, 30.0f },
              "mais", 0.07f, 0.07f, 0.09f, a); }
}

// POINTER (#99): a click anywhere on the card is OK.
static void ponteiroCartao(int i, int b) { (void)i; (void)b; }

void sintro_desenhar(Uint32 agora) {
  float a = anim_suave(entrada), dx, x, y;
  int i;
  (void)agora;
  if (entrada < 0.002f) return;

  gfx_cor((GfxRect){ 0, 0, NV_TELA_W, NV_TELA_H }, 0.0f, 0, 0, 0, 0.66f * entrada);

  dx = (1.0f - a) * (NV_TELA_W - SI_X);
  x = SI_X + dx + SI_PAD;
  { GfxRect p = { SI_X + dx, SI_Y, SI_W, SI_H };
    gfx_vidro_ou_solido(p, 0.035f, GFX_VIDRO_DENS_MODAL, a, 0.075f, 0.078f, 0.088f, 0.98f); }
  gfx_recorte(SI_X + dx, SI_Y, SI_W, SI_H);
  if (aberto && entrada > 0.99f) ponteiro_alvo(SI_X, SI_Y, SI_W, SI_H, ponteiroCartao, NULL, 0, 0);

  // Na maquete o lugar deste rotulo e o nome do titulo aberto atras do cartao.
  // Aqui o explicador nasce na HOME, nao sobre um titulo — e nao ha nome para
  // pedir emprestado. O rotulo diz entao o que ele e de verdade.
  { TxtLinha t = txt_linha(TXT_CAPTION2, "NOVO NO NUVIO", 150, 154, 165, 255);
    txt_desenhar_alpha(t, x, SI_Y + 38.0f, a * 0.92f); }
  { TxtLinha t = txt_linha(TXT_TITULO2, "Salvando com +", 246, 247, 252, 255);
    txt_desenhar_alpha(t, x, SI_Y + 70.0f, a); }

  y = SI_Y + 152.0f;
  desenhaFigura(SI_X + dx + SI_W * 0.5f, y, a);
  y += 160.0f;

  y += txt_bloco(TXT_CAPTION,
        "+ põe um título na sua lista para você achar de novo sem procurar. "
        "Ele não marca nada como assistido.",
        196, 200, 210, x, y, SI_INT, 30.0f, a * 0.95f, 3);
  y += 24.0f;

  // QUAL TECLA REABRE A LISTA — e ela NAO E A MESMA nos dois aparelhos.
  //
  // Sem esta linha o explicador ensinava a guardar e nao a encontrar: a pessoa
  // salvava e ficava sem saber como ver o que salvou. Foi o dono quem notou.
  //
  // CH+ em toda plataforma (dono: "padronizar ... o ch+"): e fisico em todo
  // controle — a LG tem a azul, mas o One Remote novo da Samsung nao tem
  // fileira de cores. Ver tools/tizen-shell.html.
  //
  // O botao a ESQUERDA e o texto recuado ao lado dele: os dois formam uma
  // linha so, e o olho pega o desenho antes de ler a frase.
  //
  // A FRASE E CURTA DE PROPOSITO. Recuada em `rec` para abrir lugar ao desenho,
  // ela perde 62 px de largura; com a redacao longa ("do controle abre sua
  // lista a qualquer momento") passava a quebrar em duas linhas e empurrava
  // TUDO 30 px para baixo — na captura da TV a dica do rodape caiu em cima da
  // pilula do Trakt e a linha dos Ajustes saiu cortada pela borda do cartao.
  { const float lado = 46.0f, rec = 62.0f;
    float alturaTexto;
    sintro_tecla_atalho(x, y - 2.0f, lado, a);
    alturaTexto = txt_bloco(TXT_CAPTION,
          "Depois, o CH+ abre sua lista quando quiser.",
          196, 200, 210, x + rec, y, SI_INT - rec, 30.0f, a * 0.95f, 2);
    // QUEM MANDA E O MAIOR DOS DOIS. `y` e coordenada absoluta, entao a conta e
    // sobre a ALTURA que esta linha ocupa — o botao tem `lado`, o texto tem o
    // que txt_bloco devolveu. Comparar `y` com 46 (foi o meu primeiro reflexo)
    // testa a posicao na tela, nao a altura, e deixaria o bloco seguinte subir
    // por cima do desenho.
    y += alturaTexto > lado ? alturaTexto : lado; }
  y += 24.0f;

  // O bloco de cartazes SO EXISTE se houver cartaz. Ver juntarMinis.
  if (nMinis > 0) {
    float px = x, passo = (SI_INT - SI_MINI_W) / (float)(SI_N_MINI - 1);
    { TxtLinha t = txt_linha(TXT_CAPTION2, "Já na sua lista", 150, 154, 165, 255);
      txt_desenhar_alpha(t, x, y, a * 0.9f); }
    y += 30.0f;
    for (i = 0; i < nMinis; i++) {
      GfxRect r = { px, y, SI_MINI_W, SI_MINI_H };
      // Mini pedida pela largura com que desenha (SI_MINI_W=84, cap 128 pelo
      // piso) — o 640 unico decodificava um cartaz inteiro por selo. Ver
      // tests/artemenor.c.
      GLuint tex = tex_obter_larg(minis[i], SI_MINI_W);
      if (tex) {
        gfx_tex_aspect_atual = tex_aspecto(minis[i]);
        gfx_rect(r, tex, GFX_CARD, 0.0f, 0.0f, 0.0f, 0.08f, 0, 0, 0, a);
        gfx_tex_aspect_atual = 0.0f;
      } else {
        gfx_cor(r, 0.08f, NV_COR_ESQUELETO_R, NV_COR_ESQUELETO_G,
                NV_COR_ESQUELETO_B, a);
      }
      px += passo;
    }
    y += SI_MINI_H + 30.0f;
  }

  gfx_sem_recorte();
}
