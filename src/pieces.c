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
  [PIECE_HOME_HEADINGS]  = { "filTitulosLocal",          1, 1, "Início: títulos das fileiras" },
  [PIECE_HOME_TYPE]      = { "catalogTypeSuffixEnabled", 1, 1, "Início: filme ou série no título da fileira" },
  [PIECE_CARD_NAMES]     = { "posterLabelsEnabled",      1, 1, "Início e Galeria: nomes nos cartazes" },
  [PIECE_HOME_RATINGS]   = { "homeImdbRatingsVisibility",1, 1, "Início: notas nos cartões" },
  [PIECE_POSITION]       = { "position",       0, 0, "Início: contador da fileira" },
  [PIECE_POSITION_GAL]   = { "position_gal",   0, 0, "Galeria: contador da fileira" },
  [PIECE_CW_BADGE]       = { "cw_badge",       0, 0, "Início: tempo restante no cartão" },
  [PIECE_CW_BADGE_GAL]   = { "cw_badge_gal",   0, 0, "Galeria: tempo restante no cartão" },
  [PIECE_CW_EPISODE]     = { "cw_episode",     0, 0, "Início: nome do episódio no cartão" },
  [PIECE_CW_EPISODE_GAL] = { "cw_episode_gal", 0, 0, "Galeria: nome do episódio no cartão" },
  [PIECE_CW_NUMBER]      = { "cw_number",      0, 0, "Início: temporada e episódio no cartão" },
  [PIECE_CW_NUMBER_GAL]  = { "cw_number_gal",  0, 0, "Galeria: temporada e episódio no cartão" },
  [PIECE_CW_BAR]         = { "cw_bar",         0, 0, "Início: barra de progresso no cartão" },
  [PIECE_CW_BAR_GAL]     = { "cw_bar_gal",     0, 0, "Galeria: barra de progresso no cartão" },
  [PIECE_HERO_LOGO]      = { "hero_logo",      0, 0, "Início: logo do destaque" },
  [PIECE_HERO_STATUS]    = { "hero_status",    0, 0, "Início: linha de continuar do destaque" },
  [PIECE_HERO_GENRE]     = { "heroGeneroLocal",   1, 1, "Início: gênero do destaque" },
  [PIECE_HERO_YEAR]      = { "heroAnoLocal",      1, 1, "Início: ano do destaque" },
  [PIECE_HERO_DURATION]  = { "heroDuracaoLocal",  1, 1, "Início: duração do destaque" },
  [PIECE_HERO_AGE]       = { "hero_age",       0, 0, "Início: classificação do destaque" },
  [PIECE_HERO_RATING]    = { "heroNotasLocal",    1, 1, "Início: nota do destaque" },
  [PIECE_HERO_SYNOPSIS]  = { "heroSinopseLocal",  1, 1, "Início: sinopse do destaque" },
  [PIECE_GAL_HEADINGS]   = { "galeriaFilTitulosLocal",  1, 1, "Galeria: títulos das fileiras" },
  [PIECE_GAL_RATINGS]    = { "galeriaNotasHomeLocal",   1, 1, "Galeria: notas nos cartões" },
  [PIECE_TITLE_LOGO]     = { "title_logo",     0, 0, "Página do título: logo" },
  [PIECE_TITLE_SYNOPSIS] = { "title_synopsis", 0, 0, "Página do título: sinopse" },
  [PIECE_TITLE_GENRE]    = { "title_genre",    0, 0, "Página do título: gêneros" },
  [PIECE_TITLE_YEAR]     = { "title_year",     0, 0, "Página do título: ano" },
  [PIECE_TITLE_DURATION] = { "title_duration", 0, 0, "Página do título: duração" },
  [PIECE_TITLE_RATINGS]  = { "title_ratings",  0, 0, "Página do título: notas na linha" },
  [PIECE_TITLE_CAST]     = { "title_cast",     0, 0, "Página do título: elenco" },
  [PIECE_TITLE_NOTES]    = { "title_notes",    0, 0, "Página do título: seção de notas" },
  [PIECE_TITLE_DETAILS]  = { "title_details",  0, 0, "Página do título: detalhes" },
  [PIECE_EPCARD_SYNOPSIS]= { "epcard_synopsis",0, 0, "Página do título: sinopse do episódio" },
  [PIECE_MENU_META]      = { "menu_meta",      0, 0, "Menu de opções: linha de informações" },
  [PIECE_PROFILE_ACTION] = { "profile_action", 0, 0, "Menu lateral: \"Trocar de perfil\"" },
  [PIECE_PLAYER_FORMAT]  = { "plrFormatoLocal", 1, 4, "Player: formato do vídeo e do áudio" },
  [PIECE_PLAYER_CODEC]   = { "plrCodecLocal",   1, 1, "Player: codec de áudio" },
  [PIECE_TRACK_DETAIL]   = { "track_detail",   0, 0, "Áudio e legendas: segunda linha" },
  [PIECE_EPISODES_DATE]  = { "episodes_date",  0, 0, "Painel de episódios: data e duração" },
  [PIECE_EPISODES_SYNOPSIS] = { "episodes_synopsis", 0, 0, "Painel de episódios: sinopse" },
  [PIECE_EPISODES_COUNT] = { "episodes_count", 0, 0, "Painel de episódios: contador" },
  [PIECE_NEXT_DATE]      = { "next_date",      0, 0, "Próximo episódio: data e duração" },
  [PIECE_NEXT_SYNOPSIS]  = { "next_synopsis",  0, 0, "Próximo episódio: sinopse" },
  [PIECE_PAUSE_OVERLAY]  = { "pauseOverlayEnabled", 1, 1, "Tela e pílula de pausa" },
  [PIECE_PAUSE_KICKER]   = { "pause_kicker",   0, 0, "Tela de pausa: \"Você está assistindo\"" },
  [PIECE_PAUSE_EPISODE]  = { "pause_episode",  0, 0, "Tela de pausa: linha do episódio" },
  [PIECE_PAUSE_META]     = { "pause_meta",     0, 0, "Tela de pausa: ano e duração" },
  [PIECE_CLOCK]          = { "relogioTelaLocal", 1, 1, "Pílula do relógio" },
};

static char file[600], other[2048];   // other: lines of a newer build, kept
static unsigned char hidden[PIECE_COUNT];
static int before[PIECE_COUNT];       // a setting's value + 1 before the guide hid it (0 = none)
static int noSave;

const char *piece_name(PieceId id) { return LIST[id].name; }

int piece_on(PieceId id) {
  const Piece *p = &LIST[id];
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
