#include "pieces.h"
#include "ajustes.h"
#include <errno.h>
#include <stdio.h>
#include <string.h>

typedef struct {
  const char *key;    // the setting's key, or the name in hidden.txt. Never rename.
  int setting;        // 1 = `key` is a setting (ajustes.c)
  int off;            // that setting's value for "hidden"
  const char *name;
} Piece;

static const Piece LIST[PIECE_COUNT] = {
  [PIECE_HOME_HEADINGS]  = { "filTitulosLocal",          1, 1, "Títulos das fileiras" },
  [PIECE_HOME_TYPE]      = { "catalogTypeSuffixEnabled", 1, 1, "Filme ou série no título da fileira" },
  [PIECE_CARD_NAMES]     = { "posterLabelsEnabled",      1, 1, "Início e Galeria: nomes nos cartazes" },
  [PIECE_HOME_RATINGS]   = { "homeImdbRatingsVisibility",1, 1, "Início: notas nos cartões" },
  [PIECE_POSITION]       = { "position",       0, 0, "Contador da fileira" },
  [PIECE_POSITION_GAL]   = { "position_gal",   0, 0, "Contador da fileira" },
  [PIECE_CW_BADGE]       = { "cw_badge",       0, 0, "Tempo restante no cartão" },
  [PIECE_CW_BADGE_GAL]   = { "cw_badge_gal",   0, 0, "Tempo restante no cartão" },
  [PIECE_CW_EPISODE]     = { "cw_episode",     0, 0, "Nome do episódio no cartão" },
  [PIECE_CW_EPISODE_GAL] = { "cw_episode_gal", 0, 0, "Nome do episódio no cartão" },
  [PIECE_CW_NUMBER]      = { "cw_number",      0, 0, "Temporada e episódio no cartão" },
  [PIECE_CW_NUMBER_GAL]  = { "cw_number_gal",  0, 0, "Temporada e episódio no cartão" },
  [PIECE_CW_BAR]         = { "cw_bar",         0, 0, "Barra de progresso no cartão" },
  [PIECE_CW_BAR_GAL]     = { "cw_bar_gal",     0, 0, "Barra de progresso no cartão" },
  [PIECE_HERO_LOGO]      = { "hero_logo",      0, 0, "Logo" },
  [PIECE_HERO_STATUS]    = { "hero_status",    0, 0, "Linha de continuar" },
  [PIECE_HERO_GENRE]     = { "heroGeneroLocal",   1, 1, "Início: gênero do destaque" },
  [PIECE_HERO_YEAR]      = { "heroAnoLocal",      1, 1, "Início: ano do destaque" },
  [PIECE_HERO_DURATION]  = { "heroDuracaoLocal",  1, 1, "Início: duração do destaque" },
  [PIECE_HERO_RATING]    = { "heroNotasLocal",    1, 1, "Início: nota do destaque" },
  [PIECE_HERO_SYNOPSIS]  = { "heroSinopseLocal",  1, 1, "Início: sinopse do destaque" },
  [PIECE_GAL_HEADINGS]   = { "galeriaFilTitulosLocal",  1, 1, "Galeria: títulos das fileiras" },
  [PIECE_GAL_RATINGS]    = { "galeriaNotasHomeLocal",   1, 1, "Galeria: notas nos cartões" },
  [PIECE_PREVIEW_LOGO]     = { "preview_logo",     0, 0, "Logo" },
  [PIECE_PREVIEW_SYNOPSIS] = { "preview_synopsis", 0, 0, "Sinopse" },
  [PIECE_PREVIEW_GENRE]    = { "preview_genre",    0, 0, "Gêneros" },
  [PIECE_PREVIEW_YEAR]     = { "preview_year",     0, 0, "Ano" },
  [PIECE_PREVIEW_DURATION] = { "preview_duration", 0, 0, "Duração" },
  [PIECE_PREVIEW_RATINGS]  = { "preview_ratings",  0, 0, "Notas na linha" },
  [PIECE_TITLE_LOGO]     = { "title_logo",     0, 0, "Logo" },
  [PIECE_TITLE_SYNOPSIS] = { "title_synopsis", 0, 0, "Sinopse" },
  [PIECE_TITLE_GENRE]    = { "title_genre",    0, 0, "Gêneros" },
  [PIECE_TITLE_YEAR]     = { "title_year",     0, 0, "Ano" },
  [PIECE_TITLE_DURATION] = { "title_duration", 0, 0, "Duração" },
  [PIECE_TITLE_RATINGS]  = { "title_ratings",  0, 0, "Notas na linha" },
  [PIECE_TITLE_CAST]     = { "title_cast",     0, 0, "Elenco" },
  [PIECE_TITLE_NOTES]    = { "title_notes",    0, 0, "Página do título: seção de notas" },
  [PIECE_TITLE_DETAILS]  = { "title_details",  0, 0, "Detalhes do Filme" },
  [PIECE_EPCARD_SYNOPSIS]= { "epcard_synopsis",0, 0, "Sinopse do episódio" },
  [PIECE_MENU_META]      = { "menu_meta",      0, 0, "Linha de informações" },
  [PIECE_PROFILE_ACTION] = { "profile_action", 0, 0, "\"Trocar de perfil\"" },
  [PIECE_PLAYER_FORMAT]  = { "plrFormatoLocal", 1, 4, "Formato do vídeo e do áudio" },
  [PIECE_PLAYER_CODEC]   = { "plrCodecLocal",   1, 1, "Codec de áudio" },
  [PIECE_TRACK_DETAIL]   = { "track_detail",   0, 0, "Segunda linha" },
  [PIECE_EPISODES_DATE]  = { "episodes_date",  0, 0, "Data e duração" },
  [PIECE_EPISODES_SYNOPSIS] = { "episodes_synopsis", 0, 0, "Sinopse" },
  [PIECE_EPISODES_COUNT] = { "episodes_count", 0, 0, "Contador" },
  [PIECE_NEXT_DATE]      = { "next_date",      0, 0, "Data e duração" },
  [PIECE_NEXT_SYNOPSIS]  = { "next_synopsis",  0, 0, "Sinopse" },
  [PIECE_PAUSE_OVERLAY]  = { "pauseOverlayEnabled", 1, 1, "Tela e pílula de pausa" },
  [PIECE_PAUSE_KICKER]   = { "pause_kicker",   0, 0, "\"Você está assistindo\"" },
  [PIECE_PAUSE_EPISODE]  = { "pause_episode",  0, 0, "Linha do episódio" },
  [PIECE_PAUSE_META]     = { "pause_meta",     0, 0, "Ano e duração" },
  [PIECE_CLOCK]          = { "relogioTelaLocal", 1, 1, "Pílula do relógio" },
  [PIECE_HERO_DOTS] = { "hero_dots", 0, 0, "Arte de rolagem" },
  [PIECE_HOME_AI] = { "home_ai", 0, 0, "Selo \"IA\" no título da fileira" },
  [PIECE_HOME_SEEALL] = { "home_seeall", 0, 0, "Cartão \"Ver tudo\"" },
  [PIECE_HOME_TOP10] = { "home_top10", 0, 0, "Número do Top 10" },
  [PIECE_HOME_CUTNOTE] = { "home_cutnote", 0, 0, "Início: aviso de fileiras que não cabem" },
  [PIECE_WATCHED_BADGE] = { "seloVistoLocal", 1, 1, "Pôsteres: selo de assistido" },
  [PIECE_MENU_NAME] = { "menu_name", 0, 0, "Nome do perfil" },
  [PIECE_SEARCH_HEADINGS] = { "search_headings", 0, 0, "Títulos dos grupos" },
  [PIECE_SEARCH_ORIGIN] = { "buscaOrigemLocal", 1, 1, "Fonte do resultado" },
  [PIECE_SEARCH_TITLE] = { "search_title", 0, 0, "Título grande do resultado em foco" },
  [PIECE_SEARCH_MIC] = { "micBuscaLocal", 1, 2, "Botão de microfone" },
  [PIECE_SEARCH_PLACEHOLDER] = { "search_placeholder", 0, 0, "Texto de ajuda do campo" },
  [PIECE_SEARCH_EMPTY] = { "search_empty", 0, 0, "Textos de \"nada encontrado\"" },
  [PIECE_TITLE_SEASONSUM] = { "title_seasonsum", 0, 0, "Resumo da temporada" },
  [PIECE_EP_LABEL] = { "ep_label", 0, 0, "\"EPISÓDIO n\" no cartão" },
  [PIECE_EP_REMAINING] = { "ep_remaining", 0, 0, "Página do título: tempo restante do episódio" },
  [PIECE_EP_DURATION] = { "ep_duration", 0, 0, "Duração do episódio" },
  [PIECE_EP_DATE] = { "ep_date", 0, 0, "Data do episódio" },
  [PIECE_EP_UNAIRED] = { "ep_unaired", 0, 0, "\"Não exibido\" e \"Estreia\"" },
  [PIECE_EP_WATCHED] = { "ep_watched", 0, 0, "Selo \"Assistido\" do episódio" },
  [PIECE_EP_PROGRESS] = { "ep_progress", 0, 0, "Barra de progresso do episódio" },
  [PIECE_TITLE_TRAILERS] = { "title_trailers", 0, 0, "Trailers" },
  [PIECE_TITLE_RELATED] = { "title_related", 0, 0, "Recomendações" },
  [PIECE_TITLE_STUDIOS] = { "title_studios", 0, 0, "Estúdios" },
  [PIECE_TITLE_COLLECTION] = { "title_collection", 0, 0, "Coleção" },
  [PIECE_TITLE_QUOTES] = { "title_quotes", 0, 0, "Frases" },
  [PIECE_TITLE_FACTS] = { "title_facts", 0, 0, "Ficha de produção" },
  [PIECE_TITLE_CHART] = { "title_chart", 0, 0, "Página do título: gráfico de progresso" },
  [PIECE_TITLE_AUDIENCE] = { "title_audience", 0, 0, "Página do título: faixas de audiência" },
  [PIECE_TITLE_COMMENTS] = { "title_comments", 0, 0, "Página do título: comentários" },
  [PIECE_CTX_GENRE] = { "ctx_genre", 0, 0, "Gêneros" },
  [PIECE_CTX_RATING] = { "ctx_rating", 0, 0, "Notas" },
  [PIECE_CTX_SYNOPSIS] = { "ctx_synopsis", 0, 0, "Sinopse" },
  [PIECE_SIDE_HEADER] = { "side_header", 0, 0, "Cabeçalho do painel de sinopse" },
  [PIECE_SRC_SIZE] = { "src_size", 0, 0, "Tamanho do arquivo" },
  [PIECE_SRC_LANGS] = { "src_langs", 0, 0, "Idiomas de áudio e legenda" },
  [PIECE_SRC_TABS] = { "src_tabs", 0, 0, "Contagem nas abas" },
  [PIECE_SRC_CACHE] = { "src_cache", 0, 0, "Selo \"Em cache\" e \"Fora do cache\"" },
  [PIECE_SRC_SEEDS] = { "src_seeds", 0, 0, "Fontes: seeds e provedor" },
  [PIECE_SRC_PACK] = { "src_pack", 0, 0, "Selos dos filtros" },
  [PIECE_PLR_TITLE] = { "plr_title", 0, 0, "Logo ou título" },
  [PIECE_PLR_EPLINE] = { "plr_epline", 0, 0, "Linha do episódio ou do filme" },
  [PIECE_PLR_TIME] = { "plr_time", 0, 0, "Tempo decorrido e total" },
  [PIECE_PLR_BUFFER] = { "plr_buffer", 0, 0, "Trecho carregado da barra" },
  [PIECE_PLR_CAPS] = { "plr_caps", 0, 0, "Marcas de abertura e créditos" },
  [PIECE_PLR_BTNLABEL] = { "plr_btnlabel", 0, 0, "Nome do botão em foco" },
  [PIECE_PLR_SKIP] = { "plr_skip", 0, 0, "Botão de pular abertura" },
  [PIECE_PLR_SEEKR] = { "seekrLocal", 1, 1, "Player: miniaturas ao buscar" },
  [PIECE_OPEN_EPISODE] = { "open_episode", 0, 0, "Abertura: linha do episódio" },
  [PIECE_OPEN_ADDON] = { "aberturaAddonLocal", 1, 1, "Abertura: nome do addon" },
  [PIECE_OPEN_WAIT] = { "open_wait", 0, 0, "Abertura: \"Só mais um instante\"" },
  [PIECE_PILL_END] = { "pill_end", 0, 0, "Pílula: hora de término" },
  [PIECE_PILL_SPEED] = { "pill_speed", 0, 0, "Pílula: velocidade" },
  [PIECE_TRK_VOLUME] = { "trk_volume", 0, 0, "Volume" },
  [PIECE_TRK_SPEED] = { "trk_speed", 0, 0, "Velocidade" },
  [PIECE_TRK_FACE] = { "trk_face", 0, 0, "Bolinha do idioma" },
  [PIECE_TRK_COUNT] = { "trk_count", 0, 0, "Contador de faixas" },
  [PIECE_TRK_HINTS] = { "trk_hints", 0, 0, "Áudio e legendas: dicas dos botões" },
  [PIECE_EPL_PROGRESS] = { "epl_progress", 0, 0, "Barra de progresso" },
  [PIECE_EPL_WATCHED] = { "epl_watched", 0, 0, "Marca de assistido" },
  [PIECE_EPL_KICKER] = { "epl_kicker", 0, 0, "\"Episódio n\"" },
  [PIECE_EPL_PLAYING] = { "epl_playing", 0, 0, "\"Reproduzindo agora\"" },
  [PIECE_EPL_TITLE] = { "epl_title", 0, 0, "Título do painel" },
  [PIECE_EPL_SEASONS] = { "epl_seasons", 0, 0, "Contagem por temporada" },
  [PIECE_EPL_HINT] = { "epl_hint", 0, 0, "Dica \"Segure OK\"" },
  [PIECE_NX_CHIP] = { "nx_chip", 0, 0, "Código e duração" },
  [PIECE_NX_COUNTDOWN] = { "nx_countdown", 0, 0, "Contagem regressiva" },
  [PIECE_NX_HINT] = { "nx_hint", 0, 0, "Dicas dos botões" },
  [PIECE_PAUSE_BAR] = { "pause_bar", 0, 0, "Barra e tempos" },
  [PIECE_PAUSE_RATING] = { "pausaNotasLocal", 1, 1, "Nota" },
  [PIECE_WIN_LINE] = { "win_line", 0, 0, "Janela do player: linha do episódio" },
  [PIECE_WIN_REMAIN] = { "win_remain", 0, 0, "Janela do player: minutos restantes" },
  [PIECE_WIN_BAR] = { "win_bar", 0, 0, "Janela do player: barra de progresso" },
  [PIECE_ACTOR_PHOTO] = { "actor_photo", 0, 0, "Foto" },
  [PIECE_ACTOR_NAME] = { "actor_name", 0, 0, "Nome" },
  [PIECE_ACTOR_TITLE] = { "actor_title", 0, 0, "Título em foco" },
  [PIECE_NESTE_ROLE] = { "neste_role", 0, 0, "Personagem" },
  [PIECE_LIB_NAMES] = { "lib_names", 0, 0, "Nome sob o cartaz" },
  [PIECE_LIB_COUNT] = { "lib_count", 0, 0, "Quantos escolhidos" },
  [PIECE_LIB_HINT] = { "lib_hint", 0, 0, "Dica de OK" },
  [PIECE_COL_POSTER] = { "col_poster", 0, 0, "Pôster" },
  [PIECE_COL_LOGO] = { "col_logo", 0, 0, "Logo ou título" },
  [PIECE_COL_YEAR] = { "col_year", 0, 0, "Ano, duração e classificação" },
  [PIECE_COL_GENRE] = { "col_genre", 0, 0, "Gêneros" },
  [PIECE_COL_RATING] = { "col_rating", 0, 0, "Nota" },
  [PIECE_COL_SYNOPSIS] = { "col_synopsis", 0, 0, "Sinopse" },
  [PIECE_COL_DIRECTOR] = { "col_director", 0, 0, "Direção" },
  [PIECE_COL_CAST] = { "col_cast", 0, 0, "Elenco" },
};

static char file[600], other[2048];   // other: lines of a newer build, kept
static unsigned char hidden[PIECE_COUNT];
static int before[PIECE_COUNT];       // a setting's value + 1 before the guide hid it (0 = none)
static int noSave;

const char *piece_name(PieceId id) { return LIST[id].name; }
const char *piece_key(PieceId id) { return LIST[id].key; }

int piece_on(PieceId id) {
  const Piece *p = &LIST[id];
  // Ficha de producao (Wikidata) removida (dono, 22/12): sempre desligada.
  if (id == PIECE_TITLE_FACTS) return 0;
  if (!p->setting) return !hidden[id];
  return ajustes_piece_value(p->key) != p->off;
}

static void save(void) {
  char tmp[620];
  FILE *f;
  int ok;
  if (noSave || !file[0]) return;
  snprintf(tmp, sizeof tmp, "%s.tmp", file);
  f = fopen(tmp, "w");
  if (!f) return;
  for (int i = 0; i < PIECE_COUNT; i++)
    if (hidden[i] || before[i]) fprintf(f, "%s %d\n", LIST[i].key, before[i]);
  fputs(other, f);
  ok = !ferror(f);
  if (fclose(f)) ok = 0;
  if (ok && rename(tmp, file)) ok = 0;
  if (!ok) remove(tmp);
}

void piece_set(PieceId id, int on) {
  const Piece *p = &LIST[id];
  if (!on == !piece_on(id)) return;
  if (!p->setting) hidden[id] = !on;
  else if (!on) {
    before[id] = ajustes_piece_value(p->key) + 1;
    ajustes_piece_define(p->key, p->off);
  } else {
    int v = before[id] ? before[id] - 1 : p->off == 4 ? 2 : 0;   // never hidden here: the default
    if (ajustes_piece_define(p->key, v)) before[id] = 0;
  }
  save();
}

void pieces_load(const char *dir) {
  char line[128], name[64];
  int v;
  FILE *f;
  memset(hidden, 0, sizeof hidden);
  memset(before, 0, sizeof before);
  other[0] = 0; noSave = 0;
  snprintf(file, sizeof file, "%s/hidden.txt", dir);
  f = fopen(file, "r");
  if (!f) { noSave = errno != ENOENT; return; }
  while (fgets(line, sizeof line, f)) {
    int i;
    if (line[0] == '\n' || line[0] == '\r') continue;
    if (sscanf(line, "%63s %d", name, &v) != 2) { noSave = 1; break; }
    for (i = 0; i < PIECE_COUNT && strcmp(name, LIST[i].key); i++) {}
    if (i < PIECE_COUNT) { if (LIST[i].setting) before[i] = v; else hidden[i] = 1; }
    else if (strlen(other) + strlen(line) < sizeof other) strcat(other, line);
    else { noSave = 1; break; }
  }
  if (ferror(f)) noSave = 1;
  fclose(f);
}
