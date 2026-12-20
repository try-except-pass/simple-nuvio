// The layout guide (dev_container/layout-guide-plan.md). Pages of looks and
// arrangement options over a live preview, with the user's own content. Part of
// ajustes.c so it changes values through the same path as the Settings screen
// (safety sheet included) and reuses its list editors.
//
// Up/Down picks a line, Left/Right changes it, OK goes on (on a list line it
// opens the list), Back goes back, long OK closes.

#include "bibclean.h"
#include "busca.h"
#include "catalogo.h"
#include "detail.h"
#include "colecoes.h"
#include "extras.h"
#include "home.h"
#include "menu.h"
#include "plrui.h"
#include "pieces.h"
#include "removeguide.h"
#include "streams.h"
#include "trailer.h"
#include "vertudo.h"

enum { LGT_BANNER, LGT_ROWS, LGT_GALLERY, LGT_TITLE, LGT_PLAYER_SUB, LGT_PLAYER, LGT_MENU, LGT_SEARCH, LGT_POSTERS, LGT_STAGE, LGT_LIBRARY,
       LGT_AMOSTRA, LGT_COLECAO };   // LGT_AMOSTRA: a size-guide sample screen (sizeguide.c, embedded), the one the focused piece belongs to
// The Home previews: LGT_ROWS focuses the Continue row, LGT_POSTERS the first plain poster row.
static int lgEhHome(int t) { return t == LGT_ROWS || t == LGT_BANNER || t == LGT_GALLERY || t == LGT_MENU || t == LGT_POSTERS || t == LGT_STAGE; }

_Static_assert(LGP_PERF == SIZEGUIDE_PAGES, "every layout page is a size guide page");
static const char *lgPagina(int p) { return p == LGP_PERF ? "Guia de desempenho" : sizeguide_page_name(p + 1); }

#define LG_MAX 13
// An entry of ops[] at or above LG_PECA is a piece of the elements guide (pieces.h): shown or hidden, not a setting.
#define LG_PECA 0x1000
#define P(x) (LG_PECA + (x))
typedef struct { int pagina, tela; const char *titulo; int ops[LG_MAX]; } LgGrupo;   // ops: ends at -1
static const LgGrupo LG[] = {
  { LGP_BANNER, LGT_BANNER, "Destaque", { AJ_HERO, AJ_HERO_CHEIO, AJ_HERO_CATALOGOS, AJ_HERO_TRANSICAO, AJ_HERO_SOMBRA_PCT, -1 } },
  { LGP_BANNER, LGT_BANNER, "O que aparece", { AJ_HERO_GENERO, AJ_HERO_SINOPSE, AJ_HERO_NOTAS, AJ_HERO_ANO, AJ_HERO_DURACAO, P(PIECE_HERO_LOGO), P(PIECE_HERO_STATUS), P(PIECE_HERO_DOTS), -1 } },
  { LGP_BANNER, LGT_BANNER, "Imagem", { AJ_HERO_FUNDO, AJ_HERO_ARTE_DIF, AJ_ADDON_FUNDO, -1 } },
  { LGP_BANNER, LGT_BANNER, "Trailer do destaque", { AJ_HERO_TRAILER, AJ_HERO_TRAILER_SOM, AJ_LOGO_TRAILER, AJ_HERO_TRAILER_ESPERA, -1 } },
  { LGP_ROWS, LGT_POSTERS, "Layout", { AJ_HOME_LAYOUT, AJ_PALCO_FUNDO, AJ_FUNDO_DIN, AJ_FUNDO_DIN_COR, AJ_PREVIA_TITULO, -1 } },
  { LGP_ROWS, LGT_POSTERS, "Fileiras", { AJ_FIL_ORDEM, AJ_FIL_LIMITE, AJ_ITENS_FILEIRA, -1 } },
  { LGP_ROWS, LGT_POSTERS, "Nos cartazes", { AJ_OCULTAR_NLANC, AJ_OCULTAR_FILMES_VISTOS, AJ_NOTAS_HOME, AJ_SELO_VISTO, AJ_ROTULOS, AJ_RAIO_DP, -1 } },
  { LGP_ROWS, LGT_ROWS, "Continuar assistindo", { AJ_CW_LIGADO, AJ_CW_THUMB, AJ_CW_BLUR_PROX, P(PIECE_CW_BADGE), P(PIECE_CW_EPISODE), P(PIECE_CW_NUMBER), P(PIECE_CW_BAR), -1 } },
  { LGP_ROWS, LGT_POSTERS, "Textos das fileiras", { P(PIECE_HOME_HEADINGS), P(PIECE_HOME_TYPE), P(PIECE_POSITION), P(PIECE_HOME_AI), P(PIECE_HOME_SEEALL), P(PIECE_HOME_TOP10), -1 } },
  { LGP_GALLERY, LGT_GALLERY, "Layout", { AJ_FUNDO_DIN, AJ_FUNDO_DIN_COR, AJ_PREVIA_TITULO, -1 } },
  { LGP_GALLERY, LGT_GALLERY, "Fileiras", { AJ_FIL_ORDEM, AJ_GAL_ITENS_FILEIRA, AJ_GAL_FIL_TITULOS, P(PIECE_POSITION), -1 } },
  { LGP_GALLERY, LGT_GALLERY, "Nos cartazes", { AJ_GAL_NOTAS_HOME, AJ_GAL_SELO_VISTO, AJ_GAL_OCULTAR_FILMES_VISTOS, AJ_GAL_BORDA_FOCO, AJ_GAL_SOMBRA_FOCO, AJ_GAL_RAIO_DP, -1 } },
  { LGP_GALLERY, LGT_GALLERY, "Continuar assistindo", { P(PIECE_CW_BADGE), P(PIECE_CW_EPISODE), P(PIECE_CW_NUMBER), P(PIECE_CW_BAR), -1 } },
  { LGP_COLLECTIONS, LGT_COLECAO, "Painel lateral", { AJ_COLECAO_PAINEL, P(PIECE_COL_LOGO), P(PIECE_COL_YEAR), P(PIECE_COL_GENRE), P(PIECE_COL_RATING), P(PIECE_COL_SYNOPSIS), P(PIECE_COL_DIRECTOR), P(PIECE_COL_CAST), -1 } },
  { LGP_COLLECTIONS, LGT_COLECAO, "O que aparece", { AJ_MURAL_TITULOS, AJ_COL_ARTE_CONTA, -1 } },
  { LGP_SEARCH, LGT_SEARCH, "O que aparece", { AJ_BORDA_FOCO_BUSCA, P(PIECE_SEARCH_HEADINGS), P(PIECE_SEARCH_ORIGIN), P(PIECE_SEARCH_TITLE), P(PIECE_SEARCH_MIC), P(PIECE_SEARCH_PLACEHOLDER), P(PIECE_SEARCH_EMPTY), AJ_TRANSP_CELULAR, -1 } },
  { LGP_TITLE, LGT_TITLE, "O que aparece", { AJ_DET_BLUR_NAO_VISTOS, AJ_SINOPSE_COMPLETA, AJ_ADDON_LOGO, AJ_TRANSP_SINOPSE, -1 } },
  { LGP_TITLE, LGT_TITLE, "Informações do título", { P(PIECE_TITLE_LOGO), P(PIECE_TITLE_SYNOPSIS), P(PIECE_TITLE_GENRE), P(PIECE_TITLE_YEAR), P(PIECE_TITLE_DURATION), P(PIECE_TITLE_RATINGS), P(PIECE_TITLE_CAST), -1 } },
  { LGP_TITLE, LGT_TITLE, "Trailers", { AJ_DET_TRAILER_AUTO, AJ_DET_LOGO_TRAILER, AJ_TRAILER_ASPECTO, P(PIECE_TITLE_TRAILERS), P(PIECE_TITLE_RELATED), AJ_DET_REL_FORMA, P(PIECE_TITLE_STUDIOS), P(PIECE_TITLE_COLLECTION), P(PIECE_TITLE_DETAILS), P(PIECE_TITLE_QUOTES), P(PIECE_TITLE_FACTS), -1 } },
  { LGP_TITLE, LGT_AMOSTRA, "Episódios do título", { P(PIECE_EPCARD_SYNOPSIS), P(PIECE_TITLE_SEASONSUM), P(PIECE_TITLE_CHART), P(PIECE_EP_LABEL), P(PIECE_EP_DURATION), P(PIECE_EP_DATE), P(PIECE_EP_UNAIRED), P(PIECE_EP_WATCHED), P(PIECE_EP_PROGRESS), -1 } },
  { LGP_PREVIEW, LGT_AMOSTRA, "O que aparece", { AJ_PREVIA_TITULO, P(PIECE_PREVIEW_LOGO), P(PIECE_PREVIEW_SYNOPSIS), P(PIECE_PREVIEW_GENRE), P(PIECE_PREVIEW_YEAR), P(PIECE_PREVIEW_DURATION), P(PIECE_PREVIEW_RATINGS), -1 } },
  { LGP_ACTOR, LGT_AMOSTRA, "O que aparece", { AJ_ATOR_VISTA, AJ_ATOR_ANO, P(PIECE_ACTOR_PHOTO), P(PIECE_ACTOR_NAME), P(PIECE_ACTOR_TITLE), -1 } },
  { LGP_SOURCES, LGT_AMOSTRA, "O que aparece", { P(PIECE_SRC_SIZE), P(PIECE_SRC_LANGS), P(PIECE_SRC_TABS), P(PIECE_SRC_CACHE), P(PIECE_SRC_PACK), AJ_FONTES_TRANSP, -1 } },
  { LGP_CONTEXT, LGT_AMOSTRA, "O que aparece", { AJ_TRANSP_CONTEXTO, -1 } },
  { LGP_PLAYER, LGT_PLAYER_SUB, "Legenda", { AJ_LEG1_TAMANHO, AJ_LEG1_FONTE, AJ_LEG1_COR, AJ_LEG1_OPACIDADE, AJ_LEG1_FUNDO, AJ_LEG1_POSICAO, -1 } },
  { LGP_PLAYER, LGT_PLAYER_SUB, "Borda da legenda", { AJ_LEG1_BORDA, AJ_LEG1_COR_BORDA, AJ_LEG1_NEGRITO, AJ_LEG_CONTORNO_COR, AJ_LEG1_RESTAURAR, -1 } },
  { LGP_PLAYER, LGT_PLAYER, "Player", { AJ_PROPORCAO_PADRAO, AJ_BRILHO_PLAYER, AJ_HDR_UI, AJ_SEEKR_FITA, -1 } },
  { LGP_PLAYER, LGT_PLAYER, "Elementos do player", { P(PIECE_PLR_TITLE), P(PIECE_PLR_EPLINE), P(PIECE_PLR_TIME), P(PIECE_PLR_BUFFER), P(PIECE_PLR_CAPS), P(PIECE_PLR_BTNLABEL), P(PIECE_PLR_SKIP), P(PIECE_PLAYER_FORMAT), P(PIECE_PLAYER_CODEC), -1 } },
  { LGP_PLAYER, LGT_AMOSTRA, "Neste episódio", { AJ_TRANSP_ELENCO, -1 } },
  { LGP_PLAYER, LGT_AMOSTRA, "Áudio e legendas", { P(PIECE_TRK_VOLUME), P(PIECE_TRK_SPEED), P(PIECE_TRK_FACE), P(PIECE_TRK_COUNT), P(PIECE_TRACK_DETAIL), AJ_TRANSP_FAIXAS, -1 } },
  { LGP_PLAYER, LGT_AMOSTRA, "Episódios no player", { P(PIECE_EPL_PROGRESS), P(PIECE_EPL_WATCHED), P(PIECE_EPL_KICKER), P(PIECE_EPL_PLAYING), P(PIECE_EPL_TITLE), P(PIECE_EPL_SEASONS), P(PIECE_EPL_HINT), P(PIECE_EPISODES_DATE), P(PIECE_EPISODES_SYNOPSIS), P(PIECE_EPISODES_COUNT), AJ_TRANSP_EPISODIOS, -1 } },
  { LGP_PLAYER, LGT_AMOSTRA, "Próximo episódio", { P(PIECE_NX_CHIP), P(PIECE_NX_COUNTDOWN), P(PIECE_NX_HINT), P(PIECE_NEXT_DATE), P(PIECE_NEXT_SYNOPSIS), AJ_TRANSP_PROXIMO, -1 } },
  { LGP_PLAYER, LGT_AMOSTRA, "Tela de pausa", { P(PIECE_PAUSE_OVERLAY), P(PIECE_PAUSE_KICKER), P(PIECE_PAUSE_EPISODE), P(PIECE_PAUSE_META), P(PIECE_PAUSE_BAR), P(PIECE_PAUSE_RATING), -1 } },
  { LGP_MENU, LGT_MENU, "Layout", { AJ_MENU_TOPO, AJ_MENU_GALERIA, AJ_MENU_ESPACO_PCT, P(PIECE_MENU_NAME), P(PIECE_PROFILE_ACTION), AJ_TRANSP_MENU, -1 } },
  { LGP_CLOCK, LGT_AMOSTRA, "O que aparece", { P(PIECE_CLOCK), P(PIECE_WIN_LINE), P(PIECE_WIN_REMAIN), P(PIECE_WIN_BAR), P(PIECE_PILL_END), P(PIECE_PILL_SPEED), AJ_TRANSP_PILULA, AJ_TRANSP_AVISOS, AJ_TRANSP_SALVOS, -1 } },
  { LGP_LOOK, LGT_MENU, "Vidro", { AJ_VIDRO, AJ_VIDRO_CONTORNO, AJ_VIDRO_OPAC, AJ_VIDRO_FOSCO, AJ_VIDRO_QUALIDADE, AJ_BOLHA_TRANSP, -1 } },
  { LGP_LOOK, LGT_POSTERS, "Letra e profundidade", { AJ_FONTE_UI, AJ_PROF, AJ_PROF_BRILHO, -1 } },
  { LGP_LOOK, LGT_POSTERS, "Cartaz em foco", { AJ_BORDA_FOCO, AJ_SOMBRA_FOCO, AJ_GRAD_CLASSICO, AJ_EXPANDIR, AJ_EXPANDIR_ATRASO, -1 } },
  { LGP_LIBRARY, LGT_LIBRARY, "Cartazes", { AJ_BIB_ESPACO, P(PIECE_LIB_NAMES), P(PIECE_LIB_COUNT), P(PIECE_LIB_HINT), -1 } },
  { LGP_CATALOGS, LGT_SEARCH, "Busca", { AJ_BUSCA_CATALOGOS, -1 } },
  { LGP_CATALOGS, LGT_BANNER, "Tela de descanso", { AJ_DESCANSO_CATALOGOS, -1 } },
  { LGP_PERF, LGT_ROWS, "Opções", { AJ_RESOLUCAO, AJ_GPU_EFEITOS, AJ_AMPLIACAO_ALGO, AJ_AMPLIACAO_NITIDEZ, AJ_QUALIDADE_IMG, AJ_NAV_RAPIDA, AJ_TEX_MB, AJ_ESPACO, AJ_FPS_UI, AJ_DIAGNOSTICO, -1 } },
};
#define LG_N (int)(sizeof LG / sizeof *LG)
// The performance page is last and has its own guide (Settings > Guia de desempenho): the layout guide stops before it.
#define LG_N_LAYOUT (LG_N - 1)

// Options edited in the guide: they leave the Settings screen (not TELA[], which
// still feeds the phone page).
static int lgMovida(int op) {
  for (int g = 0; g < LG_N; g++)
    for (int i = 0; i < LG_MAX && LG[g].ops[i] >= 0; i++)
      if (LG[g].ops[i] == op) return 1;
  return 0;
}
// The Settings line that opens the guide where a moved option lives.
static int lgEntradaDe(int op) {
  for (int g = 0; g < LG_N; g++)
    for (int i = 0; i < LG_MAX && LG[g].ops[i] >= 0; i++)
      if (LG[g].ops[i] == op) return LG[g].pagina == LGP_PERF ? AJ_DESEMPENHO_GUIA : AJ_LG_TUDO;
  return op;
}

static struct {
  int aberto, grupo, linha, escopo;   // grupo -1 = the page list; escopo -1 = all pages
  int fim;                            // the page's closing card
  int vis[LG_MAX], nvis;              // the listed options of the group (lgRecalc)
  int tela, vista;                    // preview now set up (-1 = none)
  int okSegurado; Uint32 okDesde;
  int res, itens, galItens;           // as the guide found them: restart notice
} lg = { .tela = -1 };

static int lgLimite(void) { return lg.escopo == LGP_PERF ? LG_N : LG_N_LAYOUT; }
int layoutguide_open_now(void) { return lg.aberto; }
void layoutguide_open(int page) { lgAbrir(page); }

static int lgModal(void) { return teclado_aberto() || riscoFolha || hcAberta || filAberta; }
// An option that cannot do anything in the layout in use (the stage backdrop and the hero shadow in Padrao) is not
// listed, instead of sitting there greyed out; options that are grey for any other reason stay listed.
// Sections fed only by TMDB: without the key (or with TMDB off) they cannot appear, so their line is grey and says why.
static int lgSemTmdb(PieceId p) { return (p == PIECE_TITLE_COLLECTION || p == PIECE_TITLE_STUDIOS) && !ajustes_tmdb_ligado(); }
// The side panel's pieces do nothing while the panel is off.
static int lgSemPainel(PieceId p) { return p >= PIECE_COL_POSTER && p <= PIECE_COL_CAST && !ajustes_colecao_painel(); }
// Lines that cannot do anything right now: listed, grey. The audio codec is part of the video and audio format line.
static int lgCinzaPeca(PieceId p) { return lgSemTmdb(p) || lgSemPainel(p) || (p == PIECE_PLAYER_CODEC && !piece_on(PIECE_PLAYER_FORMAT)) ||
                                        (p >= PIECE_PREVIEW_LOGO && p <= PIECE_PREVIEW_RATINGS && !ajustes_previa_titulo()); }
static int lgPeca(int op) { return op >= LG_PECA; }
// The Gallery page edits the Gallery's copy of a piece that has one; a piece the layout does not hold is not listed.
static PieceId lgPecaId(int op, int pagina) { return (PieceId)removeguide_piece_for(op - LG_PECA, pagina == LGP_GALLERY); }
static int lgOculta(int op) {
  if (lgPeca(op)) return !removeguide_piece_offered(op - LG_PECA, lg.grupo >= 0 && LG[lg.grupo].pagina == LGP_GALLERY);
  return (op == AJ_HERO_CHEIO && inativa(op)) || (op == AJ_HERO_SOMBRA_PCT && ajustes_hero_ligado() && inativa(op)); }
// The listed options of the group in use, built once per frame / group change / setting change (not per line).
static void lgRecalc(void) {
  lg.nvis = 0;
  if (lg.grupo < 0) return;
  for (int i = 0; i < LG_MAX && LG[lg.grupo].ops[i] >= 0; i++) if (!lgOculta(LG[lg.grupo].ops[i])) lg.vis[lg.nvis++] = LG[lg.grupo].ops[i];
}
static int lgOpVis(int k) { return k >= 0 && k < lg.nvis ? lg.vis[k] : -1; }   // the k-th listed option, -1 past the end
static int lgNOps(void) { return lg.nvis; }
// A group whose options are all unlisted right now has nothing to show: the guide steps over it.
static int lgGrupoVazio(int g) {
  for (int i = 0; i < LG_MAX && LG[g].ops[i] >= 0; i++) if (!lgOculta(LG[g].ops[i])) return 0;
  return 1;
}
// The nearest group in direction dir (+1/-1) with something to show, within the guide's range; -1 = none.
static int lgVizinho(int g, int dir) {
  for (g += dir; g >= 0 && g < lgLimite(); g += dir) if (!lgGrupoVazio(g)) return g;
  return -1;
}
static int lgPrimeiro(int pagina) {
  for (int g = 0; g < LG_N; g++) if (LG[g].pagina == pagina && !lgGrupoVazio(g)) return g;
  for (int g = 0; g < LG_N; g++) if (LG[g].pagina == pagina) return g;
  return 0;
}

// "Save current UI preferences" (Settings): every option the guides edit, every piece, the row order and, through
// sizes_keep, every size. "Restore this page" in both guides reads it back and is only listed while it exists.
// Lines: o<option> <value> (options are append-only, so the number holds), p<piece key> <0|1>, then the rows file.
#define UI_SALVO "ui-salva.txt"
static int uiTem = -1;   // is there a saved copy; -1 = not looked yet (asked for on every frame of a card)
static int uiSalva(void) {
  if (uiTem < 0) { char *t = dados_ler(UI_SALVO); uiTem = t != NULL; free(t); }
  return uiTem;
}
int ajustes_ui_salvar(void) {
  char *fil = fil_copia(), *t;
  size_t cap = 32768 + (fil ? strlen(fil) : 0), n = 0;
  int ok = 0;
  if ((t = malloc(cap))) {
    for (int op = 0; op < AJ_N && n < cap; op++) if (lgMovida(op)) n += (size_t)snprintf(t + n, cap - n, "o%d %d\n", op, valor[op]);
    for (int p = 0; p < PIECE_COUNT && n < cap; p++) n += (size_t)snprintf(t + n, cap - n, "p%s %d\n", piece_key((PieceId)p), piece_on((PieceId)p));
    if (fil && n < cap) n += (size_t)snprintf(t + n, cap - n, "=fileiras\n%s", fil);
    ok = n < cap && sizes_keep() && dados_gravar(UI_SALVO, t);
  }
  free(t); free(fil);
  if (ok) uiTem = 1;
  return ok;
}
static void uiSalvarPedido(void) {
  if (uiSalva() && sairArmado != AJ_SALVAR_UI) { sairArmado = AJ_SALVAR_UI; return; }   // the card asks before overwriting
  sairArmado = 0;
  uxNotificar(ajustes_ui_salvar() ? "Preferências de interface salvas." : "Não foi possível salvar. O valor anterior foi mantido.");
}
static int uiLer(const char *t, char tipo, const char *chave, int *v) {
  size_t n = strlen(chave);
  for (; t && *t; t = strchr(t, '\n'), t = t ? t + 1 : NULL)
    if (*t == tipo && !strncmp(t + 1, chave, n) && t[n + 1] == ' ') { *v = atoi(t + n + 2); return 1; }
  return 0;
}
static void lgRestaurar(void) {
  int pagina = LG[lg.grupo].pagina, v;
  char *t = dados_ler(UI_SALVO), *fil, *agora;
  if (!t) return;
  if ((fil = strstr(t, "\n=fileiras\n"))) { *fil = 0; fil += 11; }
  for (int g = 0; g < LG_N; g++) {
    if (LG[g].pagina != pagina) continue;
    for (int i = 0; i < LG_MAX && LG[g].ops[i] >= 0; i++) {
      int op = LG[g].ops[i];
      if (lgPeca(op)) { PieceId p = lgPecaId(op, pagina); if (uiLer(t, 'p', piece_key(p), &v)) piece_set(p, v); continue; }
      // The row limit lives in the rows file, restored below.
      char k[16];
      snprintf(k, sizeof k, "%d", op);
      if (op != AJ_FIL_LIMITE && uiLer(t, 'o', k, &v) && valor[op] != v) definirValorDireto(op, v);
    }
  }
  if ((pagina == LGP_BANNER || pagina == LGP_ROWS || pagina == LGP_GALLERY) && fil) {   // row order, banner catalogs, row limit
    agora = fil_copia();
    if (!agora || strcmp(agora, fil)) {
      fil_repor(fil);
      valor[AJ_FIL_LIMITE] = fil_limite_gravado();
      sync_proteger_ajustes_locais();
    }
    free(agora);
  }
  free(t);
  uxNotificar("Página restaurada.");
}

static void lgDesmontar(void) {
  if (lg.tela < 0) return;
  if (lgEhHome(lg.tela)) { cat_amostra_vistos(NULL, NULL); home_definir_vista(lg.vista); }
  if (lg.tela == LGT_TITLE) detail_fechar_seco();
  if (lg.tela == LGT_PLAYER_SUB) player_amostra_legenda(0);
  if (lg.tela == LGT_LIBRARY) bibclean_amostra(0);
  if (lg.tela == LGT_COLECAO) vertudo_fechar_seco();
  if (lg.tela == LGT_AMOSTRA) { sizeguide_embutir_fim(); size_previa(SIZE_NONE, 1.0f); }
  if (cat_em_amostra()) { cat_amostra_episodios(NULL, 0); cat_amostra(NULL, 0, NULL, 0); }
  menu_fechar();
  trailer_fechar();
  lg.tela = -1;
}
static void lgMontar(int tela) {
  if (tela == lg.tela) return;
  if ((tela == LGT_STAGE && lg.tela == LGT_POSTERS) || (tela == LGT_POSTERS && lg.tela == LGT_STAGE)) { lg.tela = tela; return; }   // same Home, only the focus differs
  lgDesmontar();
  lg.tela = tela;
  if (!cat_n()) sizeguide_amostra_catalogo();   // the user's content; made-up only when there is none
  if (lgEhHome(tela)) {
    lg.vista = home_vista();
    home_definir_vista(tela == LGT_GALLERY);
  }
  if (tela == LGT_TITLE && cat_n()) {
    int i = sizeguide_titulo(0);
    const CatItem *c = cat_item(i);
    HomeItem hi = { .indice = i, .rect = { 0, 0, NV_TELA_BASE_W, NV_TELA_BASE_H },
                    .titulo = c->titulo, .genero = c->genero, .meta = c->meta };
    detail_abrir(&hi);
    detail_amostra_previa(0);   // this page is about the full title page
  }
  if (tela == LGT_SEARCH) busca_iniciar();
  if (tela == LGT_LIBRARY) bibclean_amostra(1);
  if (tela == LGT_COLECAO) vertudo_amostra_colecao();
  if (tela == LGT_PLAYER_SUB) { player_leg_estilo_carregar(); player_amostra_legenda(1); }
}

// Transparency lines are sliders, 0 (solid) to 100 (gone).
#define LG_BARRA_W 180.0f
static int lgTransp(int op) { return op == AJ_BOLHA_TRANSP || op == AJ_FONTES_TRANSP || (op >= AJ_TRANSP_CONTEXTO && op <= AJ_TRANSP_MENU); }

// The preview in use: the stage backdrop line shows the Home focused on a Stage row, whatever the group's own screen.
static int lgTela(void) {
  int op = lg.fim ? -1 : lgOpVis(lg.linha);
  if (op == AJ_PALCO_FUNDO && !inativa(AJ_PALCO_FUNDO)) return LGT_STAGE;
  if (op == AJ_HERO_ARTE_DIF && !inativa(AJ_HERO_ARTE_DIF)) return ajustes_cw_ligado() ? LGT_ROWS : LGT_POSTERS;   // the landscape cards it changes
  if (op == AJ_VIDRO_CONTORNO) return LGT_POSTERS;   // the outline of rows and cards: a poster row in focus
  if (lgTransp(op) && op != AJ_BOLHA_TRANSP && op != AJ_TRANSP_MENU) return LGT_AMOSTRA;   // a panel's transparency: that panel
  return LG[lg.grupo].tela;
}
static void lgFechar(void) {
  lgDesmontar();
  fil_confirmar_limite();
  lg.aberto = 0;
  lg.okSegurado = 0;
  if (valor[AJ_RESOLUCAO] != lg.res)
    uxNotificar("Feche e abra o Nuvio para a nova resolução valer.");
  else if (valor[AJ_ITENS_FILEIRA] > lg.itens || valor[AJ_GAL_ITENS_FILEIRA] > lg.galItens)
    uxNotificar("Feche e abra o Nuvio para ver mais itens por fileira.");
}

// Closing the performance guide brings back the layout guide's page list (the guides run in that order).
static void lgFecharEVoltar(void) {
  int perf = lg.escopo == LGP_PERF;
  lgFechar();
  if (perf) lgAbrir(-1);
}

static void lgEntrar(int grupo, int linha) {
  lg.grupo = grupo; lg.linha = linha; lg.fim = 0;
  lgRecalc();
}
static void lgAbrir(int pagina) {
  player_descartar_retido();   // the previews use the player's state
  lg.aberto = 1; lg.grupo = -1; lg.linha = 0; lg.fim = 0; lg.okSegurado = 0; lg.escopo = -1;
  lg.res = valor[AJ_RESOLUCAO]; lg.itens = valor[AJ_ITENS_FILEIRA]; lg.galItens = valor[AJ_GAL_ITENS_FILEIRA];
  if (pagina >= 0) { lg.escopo = pagina; lgEntrar(lgPrimeiro(pagina), 0); }
}

// Closing card lines: adjust sizes (when the page has any), next page or finish, restore.
enum { LGF_TAMANHOS, LGF_SEGUIR, LGF_RESTAURAR };
static int lgFimLinhas(int l[4]) {
  int n = 0;
  if (LG[lg.grupo].pagina != LGP_PERF && sizeguide_page_has_steps(LG[lg.grupo].pagina + 1)) l[n++] = LGF_TAMANHOS;
  l[n++] = LGF_SEGUIR; if (uiSalva()) l[n++] = LGF_RESTAURAR;
  return n;
}

static void lgSeguir(void) {
  int pagina = LG[lg.grupo].pagina;
  if (lg.fim) {
    int nx = lg.escopo < 0 ? lgVizinho(lg.grupo, 1) : -1;
    if (nx >= 0) lgEntrar(nx, 0);
    else lgFecharEVoltar();
    return;
  }
  { int nx = lgVizinho(lg.grupo, 1);
    if (nx >= 0 && LG[nx].pagina == pagina) lgEntrar(nx, 0);
    else { lg.fim = 1; lg.linha = 0; } }
}
static void lgVoltar(void) {
  if (lg.grupo < 0) { lgFechar(); return; }
  if (lg.fim) { lg.fim = 0; lg.linha = 0; return; }
  { int pv = lgVizinho(lg.grupo, -1);
    if (pv >= 0 && (lg.escopo < 0 || LG[pv].pagina == lg.escopo)) { lgEntrar(pv, 0); return; } }
  if (lg.escopo == LGP_PERF) lgFechar();   // Back leaves the guide; only finishing it brings the page list back
  else { lg.linha = lg.escopo < 0 ? 0 : lg.escopo + 1; lg.grupo = -1; }
}

// The lines that open something instead of changing a value.
static int lgAcao(int op) { return !lgPeca(op) && OPCOES[op].tipo == OP_ACAO; }
static void lgAbrirAcao(int op) {
  if (lgPeca(op) || inativa(op)) return;
  if (op == AJ_FIL_ORDEM) {
    filAberta = 1; filFoco = 0; filCampo = 0; filPegou = 0; filTopo = 0; filAba = 0; filNaBarra = 0; filAviso[0] = 0;
    fil_normalizar();
    emEdicao = 0;
  } else if (op == AJ_DIAGNOSTICO) { lgFechar(); pediuDiagnostico = 1; }   // the test screen replaces the guide
  else if (op == AJ_HERO_CATALOGOS) hcAbrir();
  else if (op == AJ_BUSCA_CATALOGOS) hcAbrirModo(2);
  else if (op == AJ_DESCANSO_CATALOGOS) hcAbrirModo(1);
  else if (op == AJ_LEG1_RESTAURAR) {
    if (player_leg_estilo_restaurar()) { ajLegendaEspelhar(); sync_proteger_ajustes_locais(); }
    else uxNotificar("Não foi possível salvar. O valor anterior foi mantido.");
  }
}

static void lgMudar(int dir) {
  int op;
  if (lg.grupo < 0) return;   // the page list has nothing to change
  if (lg.fim || lg.linha >= lgNOps()) return;
  op = lgOpVis(lg.linha);
  if (lgPeca(op)) { PieceId p = lgPecaId(op, LG[lg.grupo].pagina); if (!lgCinzaPeca(p)) { piece_set(p, !piece_on(p)); lgRecalc(); } return; }   // either arrow flips it
  if (lgAcao(op)) { if (dir > 0) lgAbrirAcao(op); return; }
  if (inativa(op)) return;
  if (lgTransp(op) && (dir < 0 ? valor[op] <= 0 : valor[op] >= 100)) return;
  if (op == AJ_BRILHO_PLAYER) dir = -dir;   // the list runs 100% down to 50%: right is brighter
  if (op == AJ_BRILHO_PLAYER || op == AJ_VIDRO_OPAC) {   // ordered scales stop at both ends instead of looping
    int i = (op == AJ_BRILHO_PLAYER ? ajustes_brilho_player() : valor[op]) + dir;
    if (i < 0 || i >= nValores(op)) return;
  }
  riscoSemFolha = 1;
  mudarValor(op, dir);
  riscoSemFolha = 0;
  // The collection page reads its layout and side panel when it opens, so open the sample again with the new value.
  if (lg.tela == LGT_COLECAO && vertudo_aberta() && op == AJ_COLECAO_PAINEL)
    vertudo_amostra_colecao();
  lgRecalc();   // a setting can hide or show another
}

// OK on the focused line.
static void lgOk(void) {
  if (lg.grupo < 0) {
    if (lg.linha == 0) { lg.escopo = -1; lgEntrar(lgPrimeiro(LG[0].pagina), 0); }
    else { lg.escopo = lg.linha - 1; lgEntrar(lgPrimeiro(lg.escopo), 0); }
    return;
  }
  if (lg.fim) {
    int l[4];
    lgFimLinhas(l);
    if (l[lg.linha] == LGF_TAMANHOS) { lgDesmontar(); sizeguide_open_group(LG[lg.grupo].pagina + 1); lg.linha = 0; }
    else if (l[lg.linha] == LGF_SEGUIR) lgSeguir();
    else lgRestaurar();
    return;
  }
  { int n = lgNOps(), op = lgOpVis(lg.linha);
    if (lg.linha < n && lgAcao(op)) lgAbrirAcao(op);
    else if (lg.linha == n && uiSalva()) lgRestaurar();
    else lgSeguir(); }
}

static int lgTotalLinhas(void) {
  int l[4];
  if (lg.grupo < 0) return LGP_N;   // Tudo + the pages, without performance
  return lg.fim ? lgFimLinhas(l) : lgNOps() + 1 + uiSalva();   // options, restore (with a saved copy), next
}

void layoutguide_event(const SDL_Event *e) {
  SDL_Keycode k;
  if (lgModal()) { ajustes_evento(e); return; }
  if (!e || (e->type != SDL_KEYDOWN && e->type != SDL_KEYUP)) return;
  k = e->key.keysym.sym;
  if (k == SDLK_RETURN || k == SDLK_KP_ENTER) {
    if (e->type == SDL_KEYDOWN) { if (!lg.okSegurado) { lg.okSegurado = 1; lg.okDesde = SDL_GetTicks(); } return; }
    if (!lg.okSegurado) return;   // the release of the press that opened the guide
    lg.okSegurado = 0;
    if (SDL_GetTicks() - lg.okDesde >= NV_HOLD_MS) lgFecharEVoltar(); else lgOk();
    return;
  }
  if (e->type != SDL_KEYDOWN) return;
  fil_confirmar_limite();
  if (k == SDLK_ESCAPE || k == SDLK_AC_BACK || k == SDLK_BACKSPACE || k == SDLK_DELETE) lgVoltar();
  else if (k == SDLK_UP && lg.linha > 0) lg.linha--;
  else if (k == SDLK_DOWN && lg.linha + 1 < lgTotalLinhas()) lg.linha++;
  else if (k == SDLK_LEFT) lgMudar(-1);
  else if (k == SDLK_RIGHT) lgMudar(1);
}

void layoutguide_update(float dt, Uint32 now) {
  lgRecalc();
  if (lg.grupo >= 0 && !lg.fim && lg.linha >= lgTotalLinhas()) lg.linha = lgTotalLinhas() - 1;   // a setting hid options under the focus
  if (lg.grupo < 0) { lgDesmontar(); return; }
  lgMontar(lgTela());
  if (lg.tela == LGT_SEARCH) { busca_amostra_foco(1, 0); busca_atualizar(dt, now); }
  if (lgEhHome(lg.tela)) {
    if (lg.tela == LGT_MENU) menu_abrir(); else menu_fechar();
    { int op = lg.fim ? -1 : lgOpVis(lg.linha), fil = lg.tela == LGT_ROWS ? 1 : lg.tela == LGT_STAGE ? 2 : 0;
      // Ratings are drawn on the Continue cards and the counter on a Stage row: the preview goes to the row that shows the line.
      if (op == AJ_NOTAS_HOME || op == AJ_GAL_NOTAS_HOME || (lgPeca(op) && (op - LG_PECA == PIECE_HOME_RATINGS || (op - LG_PECA >= PIECE_CW_BADGE && op - LG_PECA <= PIECE_CW_BAR_GAL)))) fil = 1;
      home_amostra_foco(lg.tela == LGT_BANNER, fil); }
    home_atualizar(dt, now);
    menu_atualizar(dt, now);
  }
  if (lg.tela == LGT_TITLE && detail_aberto()) {
    int op = lg.fim ? -1 : lgOpVis(lg.linha), parte = 0;   // the section the line in focus belongs to
    if (lgPeca(op)) {
      int p = op - LG_PECA;
      parte = p == PIECE_TITLE_CAST ? 1 : p == PIECE_TITLE_DETAILS ? 2 : p == PIECE_TITLE_RELATED ? 4 : p == PIECE_TITLE_TRAILERS ? 5 :
              p == PIECE_TITLE_STUDIOS ? 6 : p == PIECE_TITLE_COLLECTION ? 7 : p == PIECE_TITLE_QUOTES || p == PIECE_TITLE_FACTS ? 8 : 0;
    }
    if (cat_em_amostra()) seriefrases_amostra();
    if (op == AJ_DET_REL_FORMA) parte = 4;
    if (cat_em_amostra()) extras_amostra();   // made-up cast, studios, collection and quotes, so every section is there to look at
    detail_amostra_foco(parte);
    detail_atualizar(dt, now);
  }
  if (lg.tela == LGT_LIBRARY) bibclean_update(dt, now);
  if (lg.tela == LGT_COLECAO && vertudo_aberta()) vertudo_atualizar(dt, now);
  if (lg.tela == LGT_AMOSTRA) {   // the sample screen of the piece in focus (the first one, on the closing card)
    int op = lgOpVis(lg.fim || lg.linha >= lgNOps() ? 0 : lg.linha);
    // A player panel sized wide ran under this card: its preview alone is kept to its half of the screen.
    { float w; size_get(SIZE_EPISODES, &w, 0, 0); size_previa(SIZE_EPISODES, fminf(1.0f, 860.0f / w)); }
    if (lgPeca(op)) sizeguide_embutir((SizeId)removeguide_piece_look(op - LG_PECA), op - LG_PECA);
    else if (op == AJ_FONTES_TRANSP) sizeguide_embutir(SIZE_SOURCES, -1);
    else if (op == AJ_ATOR_VISTA || op == AJ_ATOR_ANO) sizeguide_embutir(SIZE_ACTOR, -1);
    else if (op == AJ_PREVIA_TITULO) sizeguide_embutir(SIZE_PREVIEW_LEFT, -1);
    else for (int i = 0; i < PAINEL_TRANSP_N; i++)   // a panel's transparency: show that panel
      if (PAINEL_TRANSP[i].op == op) { sizeguide_embutir(PAINEL_TRANSP[i].id, -1); break; }
    sizeguide_update(dt, now);
  }
}

// Mouse: hovering focuses a line; a click on an option steps it forward, on any
// other line it is OK.
static void lgPonteiroFoco(int linha, int b) { (void)b; lg.linha = linha; }
static void lgPonteiroClique(int linha, int b) {
  (void)b;
  lg.linha = linha;
  if (lg.grupo >= 0 && !lg.fim && linha < lgNOps()) lgMudar(1);
  else lgOk();
}

static void lgTexto(TxtEstilo estilo, const char *s, int cinza, float x, float y, float larg) {
  txt_desenhar_alpha(txt_linha_corta(estilo, s, cinza, cinza, cinza, 255, larg), x, y, 1.0f);
}

// The Gallery page says "Galeria" in its title: its options do not repeat it ("... (Galeria)" / "... (Gallery)").
static const char *lgSemGaleria(const char *r) {
  static char b[160];
  char *p;
  if (LG[lg.grupo].pagina != LGP_GALLERY) return r;
  snprintf(b, sizeof b, "%s", i18n(r));
  if ((p = strstr(b, " (Galeria)")) || (p = strstr(b, " (Gallery)"))) *p = 0;
  return b;
}
// Why the focused line shows no change in the preview, or NULL.
static const char *lgNota(void) {
  if (lg.grupo >= 0 && !lg.fim && lgOpVis(lg.linha) == P(PIECE_SRC_LANGS) && stream_n() > 0 && !stream_tem_idiomas())
    return "Estas fontes não informam idiomas: nada muda aqui.";
  return NULL;
}
// What line i of the card says: the name, the value (or ""), and its grey.
static void lgLinha(int i, const int *l, const char **rotulo, const char **val, int *cinza) {
  *val = ""; *cinza = 235;
  if (lg.grupo < 0) *rotulo = i == 0 ? "Tudo" : lgPagina(i - 1);
  else if (lg.fim) *rotulo = l[i] == LGF_TAMANHOS ? "Guia de tamanhos desta tela" :
                             l[i] == LGF_RESTAURAR ? "Restaurar esta página" :
                             lg.escopo < 0 && lg.grupo + 1 < LG_N ? "Próxima página" : "Terminar";
  else if (i < lgNOps()) {
    int op = lgOpVis(i);
    if (lgPeca(op)) {
      PieceId p = lgPecaId(op, LG[lg.grupo].pagina);
      *rotulo = piece_name(p); *val = lgSemTmdb(p) ? "Falta a chave do TMDB" : piece_on(p) ? "Mostrando" : "Escondido";
      if (lgCinzaPeca(p)) *cinza = 110;
      return;
    }
    *rotulo = lgSemGaleria(rotuloOpcao(op));
    *val = lgAcao(op) ? "OK ›" : textoValor(op);
    if (inativa(op)) *cinza = 110;
  } else *rotulo = i == lgNOps() && uiSalva() ? "Restaurar esta página" : "Continuar";
}

// WHERE THE CARD GOES: not over what is being edited. Each preview screen has a region that matters (the banner,
// the rows, the subtitle...); the card takes the screen corner that overlaps it least and slides there.
// shortcut: the regions are fixed guesses per screen and layout, upgrade if a preview ever reports its real rect.
// Sample screens whose content sits low (title, player, pause...): the card goes up; the side panels leave the left free.
static int lgAmostraAlta(void) {
  int op = lg.grupo >= 0 ? lgOpVis(lg.fim || lg.linha >= lgNOps() ? 0 : lg.linha) : -1;
  SizeId l = lgPeca(op) ? (SizeId)removeguide_piece_look(op - LG_PECA) : SIZE_NONE;
  return l != SIZE_SOURCES && l != SIZE_TRACKS && l != SIZE_EPISODES && l != SIZE_SIDE_PANELS && l != SIZE_WINDOW && l != SIZE_CLOCK && l != SIZE_EPISODE_CAST;
}
// The pill, its windows and the "in this episode" panel open at the top right: the card drops to the bottom left, clear of them.
static int lgAmostraNoTopo(void) {
  int op = lg.grupo >= 0 ? lgOpVis(lg.fim || lg.linha >= lgNOps() ? 0 : lg.linha) : -1;
  SizeId l = lgPeca(op) ? (SizeId)removeguide_piece_look(op - LG_PECA) : SIZE_NONE;
  return lg.tela == LGT_AMOSTRA && (l == SIZE_WINDOW || l == SIZE_CLOCK || l == SIZE_EPISODE_CAST);
}
// The collection page (its side panel is on the right): the card stays on the left, off what it edits.
static int lgAmostraColecao(void) {
  int op = lg.grupo >= 0 ? lgOpVis(lg.fim || lg.linha >= lgNOps() ? 0 : lg.linha) : -1;
  return lg.tela == LGT_COLECAO || (lg.tela == LGT_AMOSTRA && lgPeca(op) && removeguide_piece_look(op - LG_PECA) == SIZE_COLLECTION);
}
static GfxRect lgAlvo(void) {
  int pad = ajustes_home_layout() == HOME_LAYOUT_PADRAO;
  switch (lg.tela) {
    case LGT_BANNER: case LGT_STAGE: return pad ? (GfxRect){ 0, 0, NV_TELA_BASE_W, 540 } : (GfxRect){ 0, 0, NV_TELA_BASE_W, 880 };
    case LGT_ROWS: case LGT_POSTERS: return pad ? (GfxRect){ 0, 544, NV_TELA_BASE_W, 536 } : (GfxRect){ 0, 620, NV_TELA_BASE_W, 460 };
    case LGT_GALLERY: return (GfxRect){ 0, 160, NV_TELA_BASE_W, 920 };
    case LGT_TITLE: return (GfxRect){ 0, 420, NV_TELA_BASE_W, 660 };
    case LGT_PLAYER_SUB: return (GfxRect){ 0, 760, NV_TELA_BASE_W, 320 };
    case LGT_PLAYER: return (GfxRect){ 0, 820, NV_TELA_BASE_W, 260 };
    case LGT_MENU: return ajustes_menu_topo() ? (GfxRect){ 0, 0, NV_TELA_BASE_W, 130 } : (GfxRect){ 0, 0, 160, NV_TELA_BASE_H };
    case LGT_SEARCH: return (GfxRect){ 0, 0, 1250, NV_TELA_BASE_H };
    case LGT_AMOSTRA: return lgAmostraAlta() ? (GfxRect){ 0, 520, NV_TELA_BASE_W, 560 } : (GfxRect){ 960, 0, 960, NV_TELA_BASE_H };   // panels sit on the right
    default: return (GfxRect){ 0, 0, NV_TELA_BASE_W, NV_TELA_BASE_H };
  }
}
static float lgSobra(GfxRect a, GfxRect b) {   // overlap area
  float w = fminf(a.x + a.w, b.x + b.w) - fmaxf(a.x, b.x), h = fminf(a.y + a.h, b.y + b.h) - fmaxf(a.y, b.y);
  return w > 0 && h > 0 ? w * h : 0;
}
static void lgLugar(float w, float h, float *x, float *y) {
  static float cx, cy;
  static Uint32 antes;
  static int pronto;
  Uint32 agora = SDL_GetTicks();
  float m = 32.0f, tx = NV_TELA_BASE_W - w - m, ty = m, melhor = 1e30f;
  if (lg.grupo >= 0) {
    GfxRect alvo = lgAlvo();
    const float cand[4][2] = { { NV_TELA_BASE_W - w - m, m }, { NV_TELA_BASE_W - w - m, NV_TELA_BASE_H - h - m }, { m, m }, { m, NV_TELA_BASE_H - h - m } };
    // The scroll dots and arrows sit at the banner's right edge: while that line is in focus the card keeps to the left.
    int doEsq = lg.tela == LGT_BANNER && !lg.fim && lgOpVis(lg.linha) == P(PIECE_HERO_DOTS);
    // A panel's transparency line: the panels that open on the right push the card to the left.
    int op = lgOpVis(lg.fim || lg.linha >= lgNOps() ? 0 : lg.linha);
    if (op == AJ_FONTES_TRANSP || op == AJ_TRANSP_FAIXAS || op == AJ_TRANSP_EPISODIOS || op == AJ_TRANSP_ELENCO ||
        op == AJ_TRANSP_PILULA || op == AJ_TRANSP_AVISOS || op == AJ_TRANSP_SALVOS || op == AJ_TRANSP_CELULAR ||
        op == AJ_TRANSP_CONTEXTO || op == AJ_TRANSP_SINOPSE) { melhor = 0; tx = m; ty = m; }
    else if (lgAmostraNoTopo() || lgAmostraColecao()) { melhor = 0; tx = cand[3][0]; ty = cand[3][1]; }
    else for (int i = doEsq ? 2 : 0; i < 4; i++) {
      float o = lgSobra((GfxRect){ cand[i][0], cand[i][1], w, h }, alvo);
      if (o < melhor - 1.0f) { melhor = o; tx = cand[i][0]; ty = cand[i][1]; }   // ties keep the earlier corner
    }
  }
  if (!pronto || !lg.aberto || agora - antes > 400 || ajustes_animacoes_reduzidas()) { cx = tx; cy = ty; }
  else { float dt = (float)(agora - antes) * 0.001f; cx = anim_mola(cx, tx, dt, 16.0f); cy = anim_mola(cy, ty, dt, 16.0f); }   // same curve as exp(-ms*0.016)
  antes = agora; pronto = 1;
  *x = cx; *y = cy;
}

static void lgCartao(void) {
  const float margem = 32.0f;
  int n = lgTotalLinhas(), l[4] = { 0 };
  const float passo = fminf(50.0f, floorf((NV_TELA_BASE_H - 64.0f - 194.0f) / n));   // the page list fits the screen
  float h = 150.0f + n * passo + (lg.grupo < 0 ? 44.0f : 0.0f), w = 700.0f, colNome = 0, colVal = 0, x, y, meio;
  char b[200];
  if (lg.grupo >= 0) lgFimLinhas(l);
  const char *nota = uxAviso[0] ? uxAviso : lgNota();
  if (nota) w = fminf(fmaxf(w, (float)txt_largura(TXT_PG_FIM, i18n(nota)) + 2 * margem), NV_TELA_BASE_W - 64.0f);
  // The card grows to the longest name and the longest value, so none is cut.
  for (int i = 0; i < n; i++) {
    const char *r, *v; int c;
    lgLinha(i, l, &r, &v, &c);
    colNome = fmaxf(colNome, (float)txt_largura(TXT_PAINEL_ITEM, i18n(r)));
    if (v[0]) colVal = fmaxf(colVal, (float)txt_largura(TXT_PAINEL_ITEM, i18n(v)) +
                             (lg.grupo >= 0 && !lg.fim && i < lgNOps() && lgTransp(lgOpVis(i)) ? LG_BARRA_W + 18.0f : 0.0f));
  }
  if (colNome + colVal + 2 * margem + 48.0f > w) w = fminf(colNome + colVal + 2 * margem + 48.0f, NV_TELA_BASE_W - 64.0f);
  if (lg.grupo >= 0) {   // and to the title ("Page · Group"), which used to be cut
    snprintf(b, sizeof b, "%s · %s", i18n(lgPagina(LG[lg.grupo].pagina)), i18n(lg.fim ? "Pronto" : LG[lg.grupo].titulo));
    w = guia_cartao_larg(w, TXT_PAINEL_TITULO, b);
  }
  lgLugar(w, h, &x, &y);
  meio = x + margem + colNome + 24.0f;
  ponteiro_camada();
  ajustes_ui_ilha((GfxRect){ x, y, w, h }, 28.0f, 1);
  if (lg.grupo < 0) lgTexto(TXT_PAINEL_TITULO, i18n("Guia de layout"), 245, x + 32, y + 24, w - 64);
  else {
    snprintf(b, sizeof b, "%s · %s", i18n(lgPagina(LG[lg.grupo].pagina)), i18n(lg.fim ? "Pronto" : LG[lg.grupo].titulo));
    lgTexto(TXT_PAINEL_TITULO, b, 245, x + 32, y + 24, w - 64);
  }
  for (int i = 0; i < n; i++) {
    float ry = y + 88.0f + i * passo;
    const char *rotulo, *val; int cinza;
    lgLinha(i, l, &rotulo, &val, &cinza);
    if (i == lg.linha) plrui_linha_foco((GfxRect){ x + 16, ry, w - 32, passo - 4 }, 16.0f, 1.0f);
    lgTexto(TXT_PAINEL_ITEM, i18n(rotulo), cinza, x + 32, ry + 9, val[0] ? colNome + 8.0f : w - 64);
    if (val[0]) {
      float vx = meio;
      if (lg.grupo >= 0 && !lg.fim && i < lgNOps() && lgTransp(lgOpVis(i))) {
        float ar, ag, ab, k = valor[lgOpVis(i)] / 100.0f;
        ajustes_acento(&ar, &ag, &ab);
        gfx_cor((GfxRect){ vx, ry + 19.0f, LG_BARRA_W, 8.0f }, 0.5f, 1, 1, 1, .18f);
        if (k > 0.0f) gfx_cor((GfxRect){ vx, ry + 19.0f, LG_BARRA_W * (k > 1.0f ? 1.0f : k), 8.0f }, 0.5f, ar, ag, ab, 1.0f);
        vx += LG_BARRA_W + 18.0f;
      }
      lgTexto(TXT_PAINEL_ITEM, i18n(val), cinza, vx, ry + 9, x + w - 32 - vx);
    }
    ponteiro_alvo(x + 16, ry, w - 32, passo - 4, lgPonteiroFoco, lgPonteiroClique, i, 0);
  }
  if (nota) lgTexto(TXT_PG_FIM, i18n(nota), 220, x + 32, y + h - 72, w - 64);
  lgTexto(TXT_PG_FIM, i18n("OK longo termina"), 150, x + 32, y + h - 40, w - 64);
  guiaok_barra(x + 32, y + h - 12, w - 64, lg.okSegurado, lg.okDesde);
}

void layoutguide_draw(Uint32 now) {
  if (lgModal() && !(filAberta && lg.grupo >= 0 && !teclado_aberto())) { ajustes_desenhar(now); return; }
  if (lg.grupo < 0) {
    ajustes_desenhar(now);
    gfx_cor((GfxRect){ 0, 0, NV_TELA_BASE_W, NV_TELA_BASE_H }, 0, 0, 0, 0, .35f);
  } else {
    gfx_cor((GfxRect){ 0, 0, NV_TELA_BASE_W, NV_TELA_BASE_H }, 0, .05f, .05f, .06f, 1);
    if (lg.tela == LGT_SEARCH) busca_desenhar(now);
    else if (lg.tela == LGT_LIBRARY) bibclean_amostra_desenhar(now);
    else if (lg.tela == LGT_AMOSTRA) sizeguide_draw(now);
    else if (lg.tela == LGT_COLECAO) { if (vertudo_aberta()) vertudo_desenhar(now); }
    else if (lg.tela == LGT_TITLE) { if (detail_aberto()) detail_desenhar(now); }
    else if (lg.tela == LGT_PLAYER_SUB || lg.tela == LGT_PLAYER) {
      gfx_osd_mult = player_osd_brilho();
      player_amostra_desenhar(now, sizeguide_titulo(0), lg.tela == LGT_PLAYER);
      gfx_osd_mult = 1.0f;
    } else if (lg.tela >= 0) { home_desenhar(now); menu_desenhar(now); }
  }
  if (filAberta) { ponteiro_camada(); ESCALA_REAL_INI(); desenhaFileiras(); ESCALA_REAL_FIM(); return; }
  lgCartao();
}
