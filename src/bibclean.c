#include "bibclean.h"
#include "ajustes.h"
#include "catalogo.h"
#include "descoberta.h"
#include "gfx.h"
#include "idioma.h"
#include "layout.h"
#include "pieces.h"
#include "plrui.h"
#include "ponteiro.h"
#include "salvos.h"
#include "sizes.h"
#include "tex_cache.h"
#include "text.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct { char id[24], tipo[8], titulo[160]; char *poster; unsigned char sel; } Linha;

static Linha *it;
static int n, aberto, foco, amostra;
static float rolagem, rolagemV;   // wanted and drawn scroll, px
static int okSegurado;
static Uint32 okDesde;

enum { MARGEM = 96, TOPO = 190, BASE = 986 };   // the grid shows between TOPO and BASE

static void limpar(void) {
  for (int i = 0; i < n; i++) free(it[i].poster);
  free(it);
  it = NULL; n = 0;
}
static void juntar(const char *id, const char *tipo, const char *titulo, const char *poster) {
  Linha *l;
  if (!id || !id[0]) return;
  l = (Linha *)realloc(it, sizeof *it * (size_t)(n + 1));
  if (!l) return;
  it = l; l = &it[n++];
  memset(l, 0, sizeof *l);
  snprintf(l->id, sizeof l->id, "%s", id);
  snprintf(l->tipo, sizeof l->tipo, "%s", tipo && tipo[0] ? tipo : "movie");
  snprintf(l->titulo, sizeof l->titulo, "%s", titulo ? titulo : "");
  l->poster = strdup(poster ? poster : "");
}

// The titles the Library row shows: the same union the Saved panel uses (local list first, then
// what the catalogue has marked from the account).
static void montar(void) {
  static SalvosEntrada u[SALVOS_MAX];
  int k = salvos_uniao(u, SALVOS_MAX);
  limpar();
  for (int i = 0; i < k; i++) {
    const SalvoItem *s = u[i].local >= 0 ? salvos_item(u[i].local) : NULL;
    const CatItem *c = u[i].cat >= 0 ? cat_item(u[i].cat) : NULL;
    char id[24];
    if (s) juntar(s->id, s->tipo, s->titulo, s->poster);
    else if (c) { salvos_id_titulo(c->imdb, id, sizeof id); juntar(id, c->tipo, c->titulo, c->poster); }
  }
}

void bibclean_abrir(void) {
  montar();
  aberto = 1; amostra = 0; foco = 0; rolagem = rolagemV = 0; okSegurado = 0;
}
int bibclean_open_now(void) { return aberto; }
int bibclean_n(void) { return n; }
void bibclean_alternar(int i) { if (i >= 0 && i < n) it[i].sel ^= 1; }
int bibclean_marcados(void) { int q = 0; for (int i = 0; i < n; i++) q += it[i].sel; return q; }

static void fechar(void) { aberto = 0; limpar(); }

int bibclean_confirmar(void) {
  static CatItem ci;   // the stub the poster menu's removal would have had: id, type, name, poster
  int q = 0;
  for (int i = 0; i < n; i++) {
    if (!it[i].sel) continue;
    memset(&ci, 0, sizeof ci);
    snprintf(ci.imdb, sizeof ci.imdb, "%s", it[i].id);
    snprintf(ci.tipo, sizeof ci.tipo, "%s", it[i].tipo);
    snprintf(ci.titulo, sizeof ci.titulo, "%s", it[i].titulo);
    snprintf(ci.poster, sizeof ci.poster, "%s", it[i].poster);
    salvos_definir(&ci, 0);
    cat_definir_na_lista_titulo(it[i].id, 0);
    q++;
  }
  if (q) desc_remontar_fileiras();
  fechar();
  return q;
}

// --- geometry ---------------------------------------------------------------------------------
static float gap(void) { return (float)ajustes_bib_espaco(); }
static float esq(void) { return MARGEM + size_margin(SIZE_LIBCLEAN_LEFT); }
static float larguraUtil(void) { return NV_TELA_BASE_W - esq() - MARGEM - size_margin(SIZE_LIBCLEAN_RIGHT); }
static float larg(void) { return size_factor(SIZE_LIBCLEAN) * 210.0f; }       // the poster; its size entry is in px
static int   colunas(void) { int c = (int)((larguraUtil() + gap()) / (larg() + gap())); return c < 1 ? 1 : c; }
static float cartaoH(void) { return larg() * 1.5f + (piece_on(PIECE_LIB_NAMES) ? 56.0f : 14.0f) + gap(); }
static float linhaY(int fileira) { return TOPO + fileira * cartaoH(); }   // before scrolling

static void foca(int a, int b) { (void)b; if (a >= 0 && a < n) foco = a; }

void bibclean_event(const SDL_Event *e) {
  SDL_Keycode k;
  int c = colunas();
  if (!e || (e->type != SDL_KEYDOWN && e->type != SDL_KEYUP)) return;
  k = e->key.keysym.sym;
  if (k == SDLK_RETURN || k == SDLK_KP_ENTER) {
    if (e->type == SDL_KEYDOWN) {
      if (!e->key.repeat && !okSegurado) { okSegurado = 1; okDesde = SDL_GetTicks(); }
      return;
    }
    if (!okSegurado) return;   // the release of the press that opened the page
    okSegurado = 0;
    bibclean_alternar(foco);   // a short press; a long one was handled by bibclean_update
    return;
  }
  if (e->type != SDL_KEYDOWN) return;
  if (k == SDLK_ESCAPE || k == SDLK_AC_BACK || k == SDLK_BACKSPACE || k == SDLK_DELETE) fechar();
  else if (k == SDLK_LEFT && foco > 0) foco--;
  else if (k == SDLK_RIGHT && foco < n - 1) foco++;
  else if (k == SDLK_UP && foco - c >= 0) foco -= c;
  else if (k == SDLK_DOWN && foco + c < n) foco += c;
  else if (k == SDLK_DOWN && foco / c < (n - 1) / c) foco = n - 1;   // the last, short row
}

void bibclean_update(float dt, Uint32 now) {
  float alto = BASE - TOPO, y0, y1;
  int c = colunas();
  if (!aberto && !amostra) return;
  if (aberto && okSegurado && now - okDesde >= NV_HOLD_MS) { okSegurado = 0; bibclean_confirmar(); return; }
  y0 = (foco / c) * cartaoH(); y1 = y0 + cartaoH() - gap();
  if (y0 < rolagem) rolagem = y0;
  if (y1 > rolagem + alto) rolagem = y1 - alto;
  if (ajustes_animacoes_reduzidas()) rolagemV = rolagem;
  else rolagemV += (rolagem - rolagemV) * (dt * 14.0f > 1.0f ? 1.0f : dt * 14.0f);
}

// --- drawing ----------------------------------------------------------------------------------
static void texto(TxtEstilo st, const char *s, int cinza, float x, float y, float w, float a) {
  txt_desenhar_alpha(txt_linha_corta(st, s, cinza, cinza, cinza, 255, w), x, y, a);
}

static void cartao(int i, float x, float y, float w, int focado) {
  float h = w * 1.5f, ar, ag, ab, raio = 14.0f / w;
  const Linha *l = &it[i];
  GLuint tex = l->poster && l->poster[0] ? tex_obter_larg(l->poster, (int)w) : 0;
  ajustes_acento(&ar, &ag, &ab);
  if (focado) gfx_cor((GfxRect){ x - 7, y - 7, w + 14, h + 14 }, 20.0f / w, 1, 1, 1, 0.95f);
  else if (l->sel) gfx_cor((GfxRect){ x - 4, y - 4, w + 8, h + 8 }, 18.0f / w, ar, ag, ab, 1);
  if (tex) {
    gfx_tex_aspect_atual = tex_aspecto(l->poster);
    gfx_card_forcar_cover_atual = 1.0f;
    gfx_rect((GfxRect){ x, y, w, h }, tex, GFX_CARD, 0, 0, 0, raio, 0, 0, 0, l->sel ? 1.0f : 0.72f);
    gfx_card_forcar_cover_atual = 0.0f;
    gfx_tex_aspect_atual = 0.0f;
  } else gfx_cor((GfxRect){ x, y, w, h }, raio, NV_COR_ESQUELETO_R, NV_COR_ESQUELETO_G, NV_COR_ESQUELETO_B, 1);
  if (l->sel) {
    GfxRect b = { x + w - 58, y + 14, 44, 44 };
    gfx_cor(b, 0.5f, ar, ag, ab, 1);
    gfx_icone((GfxRect){ b.x + 9, b.y + 9, 26, 26 }, "aj_check", 0.05f, 0.05f, 0.06f, 1);
  }
  if (piece_on(PIECE_LIB_NAMES)) texto(TXT_ILHA_NOME, l->titulo, focado || l->sel ? 245 : 190, x, y + h + 14, w, 1);
}

static void pagina(Uint32 now) {
  float w = larg(), ar, ag, ab, alvo = 0;
  int c = colunas(), q = bibclean_marcados();
  float x0 = esq() + (larguraUtil() - (c * w + (c - 1) * gap())) * 0.5f;
  char b[160];
  ajustes_acento(&ar, &ag, &ab);
  gfx_cor((GfxRect){ 0, 0, NV_TELA_BASE_W, NV_TELA_BASE_H }, 0, .05f, .05f, .06f, 1);
  if (aberto) { ponteiro_camada(); }
  for (int i = 0; i < n; i++) {
    float x = x0 + (i % c) * (w + gap()), y = linhaY(i / c) - rolagemV;
    if (y + cartaoH() < TOPO - 10 || y > BASE + 10) continue;
    cartao(i, x, y, w, i == foco);
    if (aberto) ponteiro_alvo_faixa(x, y, w, w * 1.5f + 50, TOPO, BASE, foca, NULL, i, 0);
  }
  // The header and the footer cover what scrolls under them.
  gfx_cor((GfxRect){ 0, 0, NV_TELA_BASE_W, TOPO - 8 }, 0, .05f, .05f, .06f, 1);
  gfx_cor((GfxRect){ 0, BASE + 8, NV_TELA_BASE_W, NV_TELA_BASE_H - BASE - 8 }, 0, .05f, .05f, .06f, 1);
  texto(TXT_PAINEL_TITULO, i18n("Limpar biblioteca"), 245, esq(), 70, 900, 1);
  if (piece_on(PIECE_LIB_COUNT)) {
    snprintf(b, sizeof b, n ? i18n("%d de %d escolhidos") : "%d", q, n);
    if (!n) b[0] = 0;
    texto(TXT_PAINEL_ITEM, b, q ? 245 : 150, esq(), 126, 700, 1);
  }
  if (!n) texto(TXT_PAINEL_ITEM, i18n("A biblioteca está vazia."), 190, esq(), TOPO + 20, 900, 1);
  if (aberto && okSegurado && now - okDesde > 150) alvo = (now - okDesde - 150) / (float)(NV_HOLD_MS - 150);
  if (alvo > 1.0f) alvo = 1.0f;
  if (alvo > 0.0f) {
    gfx_cor((GfxRect){ esq(), BASE + 14, larguraUtil(), 6 }, 0.5f, 1, 1, 1, 0.16f);
    gfx_cor((GfxRect){ esq(), BASE + 14, (larguraUtil()) * alvo, 6 }, 0.5f, ar, ag, ab, 1);
  }
  if (piece_on(PIECE_LIB_HINT))
    texto(TXT_PG_FIM, q ? i18n("OK escolhe · OK longo remove os escolhidos · Voltar cancela")
                        : i18n("OK escolhe · OK longo sai · Voltar cancela"), 150, esq(), BASE + 30, larguraUtil(), 1);
}

void bibclean_draw(Uint32 now) { if (aberto) pagina(now); }

// The guides: the catalogue's own titles, the second, fifth and sixth selected.
void bibclean_amostra(int ligado) {
  if (ligado == amostra) return;
  amostra = ligado;
  if (aberto) return;
  limpar();
  if (!ligado) return;
  for (int i = 0; i < cat_n() && n < 18; i++) {
    const CatItem *c = cat_item(i);
    if (c) juntar(c->imdb, c->tipo, c->titulo, c->poster);
  }
  for (int i = 1; i < n && i < 6; i += 3) it[i].sel = 1;
  foco = n > 2 ? 2 : 0; rolagem = rolagemV = 0;
}
void bibclean_amostra_desenhar(Uint32 now) { if (amostra && !aberto) pagina(now); }
