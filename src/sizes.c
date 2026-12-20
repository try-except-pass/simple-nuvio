#include "sizes.h"
#include "gfx.h"
#include "layout.h"
#include <errno.h>
#include <stdio.h>
#include <string.h>

typedef struct { float def, min, max; } Range;
typedef struct {
  const char *name;
  Range w, h, row;
  float rowDesign, wDesign;   // row and narrowest width the contents were drawn for
} Entry;

// Defaults: NuvioDesktop's sizes where it has the element (redesign-prep/sizes.md).
static const Entry LIST[SIZE_COUNT] = {
  [SIZE_SOURCES]    = { "sources",      { 616, 360, 1200 }, { 1080, 360, 1080 }, { 84, 48, 140 }, 112,  620 },
  [SIZE_TRACKS]     = { "tracks",       { 540, 320, 1100 }, { 1080, 360, 1080 }, { 66, 40, 110 },  88,  540 },
  [SIZE_EPISODES]   = { "episodes",     { 616, 360, 1200 }, { 1080, 360, 1080 }, { 120, 68, 200 }, 160,  620 },
  [SIZE_WINDOW]   = { "window",       { 0, 0, 0 },       { 0, 0, 0 },        { 500, 280, 660 }, 414,    0 },
  [SIZE_CLOCK]      = { "clock",        { 0, 0, 0 }, { 0, 0, 0 },                { 64, 32, 112 },  56,    0 },
  [SIZE_PAUSE_PILL] = { "pause",        { 0, 0, 0 }, { 0, 0, 0 },                { 84, 34, 168 },  56,    0 },
  // Pages: the defaults are what a fresh install showed before (text 120%).
  [SIZE_SEARCH]         = { "search",         { 0, 0, 0 }, { 0, 0, 0 }, { 30, 16, 32 },  25, 0 },
  [SIZE_SEARCH_KEYS]    = { "search_keys",    { 0, 0, 0 }, { 0, 0, 0 }, { 80.64f, 36, 130 },  56, 0 },
  [SIZE_SEARCH_POSTERS] = { "search_posters", { 0, 0, 0 }, { 0, 0, 0 }, { 252, 120, 360 }, 180, 0 },
  [SIZE_SEARCH_GAP]     = { "search_gap",     { 0, 0, 0 }, { 0, 0, 0 }, { 33.6f, 8, 100 },  56, 0 },
  [SIZE_SEARCH_CARD_TEXT]   = { "search_card_text",   { 0, 0, 0 }, { 0, 0, 0 }, { 30, 16, 60 }, 30, 0 },
  [SIZE_SEARCH_ROWS]        = { "search_rows",        { 0, 0, 0 }, { 0, 0, 0 }, { 17,  4, 80 }, 17, 0 },
  [SIZE_SEARCH_HEADING_GAP] = { "search_heading_gap", { 0, 0, 0 }, { 0, 0, 0 }, { 24,  1, 80 }, 24, 0 },
  [SIZE_HOME_HEADING_GAP]   = { "home_heading_gap",   { 0, 0, 0 }, { 0, 0, 0 }, { 24,  1, 80 }, 24, 0 },
  [SIZE_GALLERY_HEADINGS]   = { "gallery_headings",   { 0, 0, 0 }, { 0, 0, 0 }, { 30, 16, 60 }, 30, 0 },
  [SIZE_GALLERY_CARD_TEXT]  = { "gallery_card_text",  { 0, 0, 0 }, { 0, 0, 0 }, { 30, 16, 60 }, 30, 0 },
  [SIZE_GALLERY_HEADING_GAP]= { "gallery_heading_gap",{ 0, 0, 0 }, { 0, 0, 0 }, { 24,  1, 80 }, 24, 0 },
  [SIZE_HOME]           = { "home",           { 0, 0, 0 }, { 0, 0, 0 }, {  30,  22,  37 },  25, 0 },
  [SIZE_HOME_POSTERS]   = { "home_posters",   { 0, 0, 0 }, { 0, 0, 0 }, { 154.8f, 80, 320 }, 212, 0 },
  [SIZE_HOME_ROWS]      = { "home_rows",      { 0, 0, 0 }, { 0, 0, 0 }, { 40, 8, 160 },  80, 0 },
  [SIZE_HOME_TITLES]    = { "home_titles",    { 0, 0, 0 }, { 0, 0, 0 }, { 24, 4, 72 },  24, 0 },
  [SIZE_HOME_CONTINUE]  = { "home_continue",  { 0, 0, 0 }, { 0, 0, 0 }, { 445.2f, 170, 508 }, 318, 0 },
  [SIZE_HOME_LOGO]      = { "home_logo",      { 0, 0, 0 }, { 0, 0, 0 }, { 380, 180, 570 }, 380, 0 },
  [SIZE_HOME_DETAILS]   = { "home_details",   { 0, 0, 0 }, { 0, 0, 0 }, { 34.5f, 14, 46 },  23, 0 },
  [SIZE_HOME_HEADINGS] = { "home_headings", { 0, 0, 0 }, { 0, 0, 0 }, { 30, 16, 60 },  30, 0 },
  [SIZE_HOME_CARD_TEXT] = { "home_card_text", { 0, 0, 0 }, { 0, 0, 0 }, { 30, 16, 60 },  30, 0 },
  [SIZE_HOME_SYNOPSIS] = { "home_synopsis", { 0, 0, 0 }, { 0, 0, 0 }, { 30, 16, 60 },  30, 0 },
  [SIZE_HOME_BUTTON] = { "home_button", { 0, 0, 0 }, { 0, 0, 0 }, { 30, 16, 60 },  30, 0 },
  [SIZE_GALLERY]        = { "gallery",        { 0, 0, 0 }, { 0, 0, 0 }, { 30, 16, 37 },  25, 0 },
  [SIZE_GALLERY_POSTERS]= { "gallery_posters",{ 0, 0, 0 }, { 0, 0, 0 }, { 154.8f, 80, 320 }, 212, 0 },
  [SIZE_GALLERY_ROWS]   = { "gallery_rows",   { 0, 0, 0 }, { 0, 0, 0 }, { 40, 8, 160 },  80, 0 },
  [SIZE_GALLERY_TITLES] = { "gallery_titles", { 0, 0, 0 }, { 0, 0, 0 }, { 12, 4, 72 },  24, 0 },
  [SIZE_GALLERY_MARGIN] = { "gallery_margin", { 0, 0, 0 }, { 0, 0, 0 }, { 96, 32, 240 }, 96, 0 },
  [SIZE_HOME_LEFT] = { "home_left", { 0, 0, 0 }, { 0, 0, 0 }, { 96, 48, 400 }, 96, 0 },
  [SIZE_HOME_RIGHT] = { "home_right", { 0, 0, 0 }, { 0, 0, 0 }, { 96, 48, 400 }, 96, 0 },
  [SIZE_GALLERY_RIGHT] = { "gallery_right", { 0, 0, 0 }, { 0, 0, 0 }, { 96, 48, 400 }, 96, 0 },
  [SIZE_SEARCH_LEFT] = { "search_left", { 0, 0, 0 }, { 0, 0, 0 }, { 96, 48, 400 }, 96, 0 },
  [SIZE_SEARCH_RIGHT] = { "search_right", { 0, 0, 0 }, { 0, 0, 0 }, { 96, 48, 400 }, 96, 0 },
  [SIZE_TITLE_LEFT] = { "title_left", { 0, 0, 0 }, { 0, 0, 0 }, { 96, 48, 400 }, 96, 0 },
  [SIZE_TITLE_RIGHT] = { "title_right", { 0, 0, 0 }, { 0, 0, 0 }, { 96, 48, 400 }, 96, 0 },
  [SIZE_ACTOR_LEFT] = { "actor_left", { 0, 0, 0 }, { 0, 0, 0 }, { 96, 48, 400 }, 96, 0 },
  [SIZE_ACTOR_RIGHT] = { "actor_right", { 0, 0, 0 }, { 0, 0, 0 }, { 96, 48, 400 }, 96, 0 },
  [SIZE_COLLECTION_LEFT] = { "collection_left", { 0, 0, 0 }, { 0, 0, 0 }, { 96, 48, 400 }, 96, 0 },
  [SIZE_COLLECTION_RIGHT] = { "collection_right", { 0, 0, 0 }, { 0, 0, 0 }, { 96, 48, 400 }, 96, 0 },
  [SIZE_LIBCLEAN_LEFT] = { "libclean_left", { 0, 0, 0 }, { 0, 0, 0 }, { 96, 48, 400 }, 96, 0 },
  [SIZE_LIBCLEAN_RIGHT] = { "libclean_right", { 0, 0, 0 }, { 0, 0, 0 }, { 96, 48, 400 }, 96, 0 },
  [SIZE_PLAYER_LEFT] = { "player_left", { 0, 0, 0 }, { 0, 0, 0 }, { 96, 48, 400 }, 96, 0 },
  [SIZE_PLAYER_RIGHT] = { "player_right", { 0, 0, 0 }, { 0, 0, 0 }, { 96, 48, 400 }, 96, 0 },
  [SIZE_TITLE]          = { "title",          { 0, 0, 0 }, { 0, 0, 0 }, {  30,  22,  37 },  25, 0 },
  [SIZE_TITLE_EPISODES] = { "title_episodes", { 0, 0, 0 }, { 0, 0, 0 }, { 512, 300, 800 }, 640, 0 },
  [SIZE_TITLE_EPISODES_STD] = { "title_episode_cards", { 0, 0, 0 }, { 0, 0, 0 }, { 420, 300, 640 }, 420, 0 },   // card width, Standard layout
  [SIZE_TITLE_LOGO] = { "title_logo", { 0, 0, 0 }, { 0, 0, 0 }, { 30, 16, 60 },  30, 0 },
  [SIZE_TITLE_SYNOPSIS] = { "title_synopsis", { 0, 0, 0 }, { 0, 0, 0 }, { 30, 16, 60 },  30, 0 },
  [SIZE_TITLE_BUTTONS] = { "title_buttons", { 0, 0, 0 }, { 0, 0, 0 }, { 30, 16, 60 },  30, 0 },
  [SIZE_TITLE_INFO] = { "title_info", { 0, 0, 0 }, { 0, 0, 0 }, { 30, 16, 60 },  30, 0 },
  [SIZE_TITLE_CAST] = { "title_cast", { 0, 0, 0 }, { 0, 0, 0 }, { 30, 16, 60 },  30, 0 },
  [SIZE_TITLE_CAST_NAMES] = { "title_cast_names", { 0, 0, 0 }, { 0, 0, 0 }, { 30, 16, 60 },  30, 0 },
  [SIZE_TITLE_EPISODE_TEXT] = { "title_episode_text", { 0, 0, 0 }, { 0, 0, 0 }, { 30, 16, 60 },  30, 0 },
  [SIZE_TITLE_SEASONS] = { "title_seasons", { 0, 0, 0 }, { 0, 0, 0 }, { 30, 16, 60 },  30, 0 },
  [SIZE_TITLE_SECTIONS] = { "title_sections", { 0, 0, 0 }, { 0, 0, 0 }, { 30, 16, 60 },  30, 0 },
  [SIZE_PLAYER]         = { "player",         { 0, 0, 0 }, { 0, 0, 0 }, { 30, 16, 36 },  25, 0 },
  [SIZE_NEXT_EPISODE]   = { "next_episode",   { 1416, 840, 1800 }, { 370, 276, 720 }, { 30, 16, 36 },  25, 900 },
  [SIZE_PAUSE_SCREEN]   = { "pause_screen",   { 0, 0, 0 }, { 0, 0, 0 }, { 30, 16, 36 },  25, 0 },
  [SIZE_POPUPS]         = { "popups",         { 0, 0, 0 }, { 0, 0, 0 }, { 30, 16, 36 },  25, 0 },
  [SIZE_SIDE_PANELS]    = { "side_panels",    { 0, 0, 0 }, { 0, 0, 0 }, { 30, 16, 36 },  25, 0 },
  [SIZE_SAVED]          = { "saved_panel",    { 0, 0, 0 }, { 0, 0, 0 }, { 30, 16, 36 },  25, 0 },
  [SIZE_NOTICES]        = { "notices",        { 0, 0, 0 }, { 0, 0, 0 }, { 30, 16, 36 },  25, 0 },
  [SIZE_PHONE]          = { "phone_panel",    { 0, 0, 0 }, { 0, 0, 0 }, { 30, 16, 36 },  25, 0 },
  [SIZE_MENU]           = { "menu",           { 0, 0, 0 }, { 0, 0, 0 }, { 33.75f, 16, 45 }, 25, 0 },
  [SIZE_MENU_ICONS]     = { "menu_icons",     { 0, 0, 0 }, { 0, 0, 0 }, { 28.8f, 14, 40 },  24, 0 },
  [SIZE_SETTINGS]       = { "settings",       { 0, 0, 0 }, { 0, 0, 0 }, { 30, 21, 36 },  30, 0 },
  [SIZE_ACTOR]          = { "actor",          { 0, 0, 0 }, { 0, 0, 0 }, { 212, 120, 320 }, 212, 0 },   // the poster width
  [SIZE_EPISODE_CAST]   = { "episode_cast",   { 0, 0, 0 }, { 0, 0, 0 }, { 25, 14, 40 },  25, 0 },
  [SIZE_COLLECTION]     = { "collection",     { 0, 0, 0 }, { 0, 0, 0 }, { 248, 140, 340 }, 248, 0 },   // poster width
  [SIZE_COLLECTION_LOGO]     = { "collection_logo",     { 0, 0, 0 }, { 0, 0, 0 }, { 30, 16, 60 }, 30, 0 },
  [SIZE_COLLECTION_DETAILS]  = { "collection_details",  { 0, 0, 0 }, { 0, 0, 0 }, { 30, 16, 60 }, 30, 0 },
  [SIZE_COLLECTION_SYNOPSIS] = { "collection_synopsis", { 0, 0, 0 }, { 0, 0, 0 }, { 30, 16, 60 }, 30, 0 },
  [SIZE_COLLECTION_CREDITS]  = { "collection_credits",  { 0, 0, 0 }, { 0, 0, 0 }, { 30, 16, 60 }, 30, 0 },
  [SIZE_COLLECTION_TITLE]    = { "collection_title",    { 0, 0, 0 }, { 0, 0, 0 }, { 30, 16, 60 }, 30, 0 },
  [SIZE_COLLECTION_PANEL]    = { "collection_panel",    { 0, 0, 0 }, { 0, 0, 0 }, { 336, 240, 640 }, 336, 0 },   // the side panel width
  [SIZE_TEXT_POPUPS]          = { "popups_text", { 0, 0, 0 }, { 0, 0, 0 }, { 30, 24, 39 }, 30, 0 },
  [SIZE_TEXT_EPISODE_CAST]    = { "episode_cast_text", { 0, 0, 0 }, { 0, 0, 0 }, { 30, 24, 39 }, 30, 0 },
  [SIZE_TEXT_SIDE_PANELS]     = { "side_panels_text", { 0, 0, 0 }, { 0, 0, 0 }, { 30, 24, 39 }, 30, 0 },
  [SIZE_TEXT_SAVED]           = { "saved_panel_text", { 0, 0, 0 }, { 0, 0, 0 }, { 30, 24, 39 }, 30, 0 },
  [SIZE_TEXT_NOTICES]         = { "notices_text", { 0, 0, 0 }, { 0, 0, 0 }, { 30, 24, 39 }, 30, 0 },
  [SIZE_TEXT_PHONE]           = { "phone_panel_text", { 0, 0, 0 }, { 0, 0, 0 }, { 30, 24, 39 }, 30, 0 },
  [SIZE_TEXT_WINDOW]          = { "window_text", { 0, 0, 0 }, { 0, 0, 0 }, { 30, 24, 39 }, 30, 0 },
  [SIZE_TEXT_MENU]            = { "menu_text", { 0, 0, 0 }, { 0, 0, 0 }, { 30, 24, 39 }, 30, 0 },
  [SIZE_GALLERY_TOP]    = { "gallery_top",    { 0, 0, 0 }, { 0, 0, 0 }, { 150,  54, 406 }, 150, 0 },
  [SIZE_COLLECTION_TOP] = { "collection_top", { 0, 0, 0 }, { 0, 0, 0 }, { 270, 174, 462 }, 270, 0 },
  [SIZE_TEXT_ACTOR]     = { "actor_text",     { 0, 0, 0 }, { 0, 0, 0 }, { 30, 24, 39 }, 30, 0 },
  [SIZE_ACTOR_ROWS]     = { "actor_rows",     { 0, 0, 0 }, { 0, 0, 0 }, { 36,  4, 132 }, 36, 0 },
  [SIZE_TEXT_SETTINGS]  = { "settings_text",  { 0, 0, 0 }, { 0, 0, 0 }, { 30, 24, 39 }, 30, 0 },
  [SIZE_SEARCH_KB]      = { "search_keyboard", { 100, 60, 180 }, { 100, 60, 150 }, { 30, 30, 30 }, 30, 0 },
  [SIZE_MENU_LEFT]      = { "menu_left",      { 0, 0, 0 }, { 0, 0, 0 }, { 96, 48, 288 }, 96, 0 },
  [SIZE_PREVIEW_LOGO]     = { "preview_logo",     { 0, 0, 0 }, { 0, 0, 0 }, { 30, 16, 60 },  30, 0 },
  [SIZE_PREVIEW_BUTTONS]  = { "preview_buttons",  { 0, 0, 0 }, { 0, 0, 0 }, { 30, 16, 60 },  30, 0 },
  [SIZE_PREVIEW_SYNOPSIS] = { "preview_synopsis", { 0, 0, 0 }, { 0, 0, 0 }, { 30, 16, 60 },  30, 0 },
  [SIZE_PREVIEW_INFO]     = { "preview_info",     { 0, 0, 0 }, { 0, 0, 0 }, { 30, 16, 60 },  30, 0 },
  [SIZE_PREVIEW_LEFT]     = { "preview_left",     { 0, 0, 0 }, { 0, 0, 0 }, { 96, 48, 400 }, 96, 0 },
  [SIZE_PREVIEW_CARD]     = { "preview_card",     { 0, 0, 0 }, { 0, 0, 0 }, { 96, 48, 266 }, 96, 0 },
  [SIZE_LIBCLEAN]       = { "libclean",       { 0, 0, 0 }, { 0, 0, 0 }, { 210, 120, 330 }, 210, 0 },   // poster width
};

static struct { float w, h, row; } chosen[SIZE_COUNT];   // 0 = the default

static float pick(float v, Range r) {
  if (v <= 0.0f) return r.def;
  return v < r.min ? r.min : v > r.max ? r.max : v;
}

void size_set(SizeId id, float w, float h, float row) {
  if (id <= SIZE_NONE || id >= SIZE_COUNT) return;
  chosen[id].w = w; chosen[id].h = h; chosen[id].row = row;
}

void size_get(SizeId id, float *w, float *h, float *row) {
  const Entry *e = &LIST[id];
  float vw = pick(chosen[id].w, e->w), vh = pick(chosen[id].h, e->h);
  // A box cannot be larger than the screen, less the island's margins.
  float mw = NV_TELA_BASE_W - 2.0f * NV_ILHA_MARGEM_D * gfx_escala_ui();
  float mh = NV_TELA_BASE_H - 2.0f * NV_ILHA_Y * gfx_escala_ui();
  if (w) *w = vw > mw ? mw : vw;
  if (h) *h = vh > mh ? mh : vh;
  if (row) *row = pick(chosen[id].row, e->row);
}

// A preview-only shrink of one element (the layout guide): the box and its contents
// together, the chosen size untouched.
static SizeId previaId;
static float previaK = 1.0f;
void size_previa(SizeId id, float k) { previaId = id; previaK = k; }

float size_margin(SizeId id) { float v; size_get(id, 0, 0, &v); return v - LIST[id].row.def; }

static SizeId painel;
SizeId size_panel_enter(SizeId id) { SizeId ant = painel; painel = id; return ant; }
SizeId size_panel(void) { return painel; }

float size_text_k(SizeId panel) {
  static const SizeId T[][2] = {
    { SIZE_POPUPS, SIZE_TEXT_POPUPS }, { SIZE_EPISODE_CAST, SIZE_TEXT_EPISODE_CAST }, { SIZE_SIDE_PANELS, SIZE_TEXT_SIDE_PANELS },
    { SIZE_SAVED, SIZE_TEXT_SAVED }, { SIZE_NOTICES, SIZE_TEXT_NOTICES }, { SIZE_PHONE, SIZE_TEXT_PHONE },
    { SIZE_WINDOW, SIZE_TEXT_WINDOW }, { SIZE_MENU, SIZE_TEXT_MENU }, { SIZE_ACTOR, SIZE_TEXT_ACTOR }, { SIZE_SETTINGS, SIZE_TEXT_SETTINGS },
  };
  for (unsigned i = 0; i < sizeof T / sizeof *T; i++)
    if (T[i][0] == panel) { float row; size_get(T[i][1], 0, 0, &row); return row / 30.0f; }
  return 1.0f;
}

static float fator(SizeId id) {
  const Entry *e;
  float w, row, f;
  if (id <= SIZE_NONE || id >= SIZE_COUNT) return gfx_escala_ui();
  e = &LIST[id];
  size_get(id, &w, 0, &row);
  f = row / e->rowDesign;
  // Text never resizes the box: it stops growing where the contents would leave it.
  if (e->wDesign > 0.0f && f > w / e->wDesign) f = w / e->wDesign;
  return f;
}

float size_factor(SizeId id) { return id == previaId && id != SIZE_NONE ? fator(id) * previaK : fator(id); }

float size_k(SizeId id) { return size_factor(id) / gfx_escala_ui(); }

float size_width(SizeId id) {
  float w;
  size_get(id, &w, 0, 0);
  return w / fator(id);
}

float size_height(SizeId id) {
  float h;
  size_get(id, 0, &h, 0);
  return h / fator(id);
}

// A box panel follows its contents until a height is chosen; this is what it drew last, screen px.
static float drawn[SIZE_COUNT];
void size_drawn(SizeId id, float h) { drawn[id] = h * fator(id); }
float size_fixed_height(SizeId id) { return chosen[id].h > 0.0f ? size_height(id) : 0.0f; }
// Keeps what is on screen as the chosen height, so later changes start from it.
void size_freeze(SizeId id) { if (chosen[id].h <= 0.0f && drawn[id] > 0.0f) chosen[id].h = drawn[id]; }
float size_row_max(SizeId id) {
  float w;
  size_get(id, &w, 0, 0);
  return LIST[id].wDesign > 0.0f ? (float)(int)(w / LIST[id].wDesign * LIST[id].rowDesign) : LIST[id].row.max;
}

// Names are the file's keys: never rename one.
static char file[600], other[4096];   // other: lines of a newer build, kept
static int noSave;
static int kept = -1;        // is there a saved copy; -1 = not looked yet

void sizes_load(const char *dir) {
  char line[128], name[32];
  float w, h, row;
  FILE *f;
  memset(chosen, 0, sizeof chosen);
  other[0] = 0; noSave = 0; kept = -1;
  snprintf(file, sizeof file, "%s/sizes.txt", dir);
  f = fopen(file, "r");
  if (!f) { noSave = errno != ENOENT; return; }
  while (fgets(line, sizeof line, f)) {
    int i;
    if (line[0] == '\n' || line[0] == '\r') continue;
    if (sscanf(line, "%31s %f %f %f", name, &w, &h, &row) != 4) { noSave = 1; break; }
    for (i = 1; i < SIZE_COUNT && strcmp(name, LIST[i].name); i++) {}
    if (i < SIZE_COUNT) size_set((SizeId)i, w, h, row);
    else if (strlen(other) + strlen(line) < sizeof other) strcat(other, line);
    else { noSave = 1; break; }
  }
  if (ferror(f)) noSave = 1;
  fclose(f);
  // Whole-screen text sizes are no longer offered: an old choice must not stick.
  size_set(SIZE_HOME, 0, 0, 0);
  size_set(SIZE_TITLE, 0, 0, 0);
  size_set(SIZE_GALLERY, 0, 0, 0);
}

static int escrever(const char *path) {
  char tmp[640];
  FILE *f;
  int ok;
  snprintf(tmp, sizeof tmp, "%s.tmp", path);
  f = fopen(tmp, "w");
  if (!f) return 0;
  for (int i = 1; i < SIZE_COUNT; i++)
    if (chosen[i].w > 0 || chosen[i].h > 0 || chosen[i].row > 0)
      fprintf(f, "%s %d %d %d\n", LIST[i].name, (int)(chosen[i].w + .5f), (int)(chosen[i].h + .5f), (int)(chosen[i].row + .5f));   // whole px: no locale decimal mark
  fputs(other, f);
  ok = !ferror(f);
  if (fclose(f)) ok = 0;
  if (ok && rename(tmp, path)) ok = 0;
  if (!ok) remove(tmp);
  return ok;
}

int sizes_save(void) { return !noSave && file[0] && escrever(file); }

static const char *savedPath(void) {
  static char p[620];
  snprintf(p, sizeof p, "%.*s-saved.txt", (int)strlen(file) - 4, file);
  return p;
}
int sizes_keep(void) {
  if (noSave || !file[0] || !escrever(savedPath())) return 0;
  kept = 1;
  return 1;
}
int sizes_kept(void) {
  if (kept < 0 && file[0]) {
    FILE *f = fopen(savedPath(), "r");
    kept = f != NULL;
    if (f) fclose(f);
  }
  return kept > 0;
}
void sizes_restore(SizeId id) {
  char line[128], name[32];
  float w, h, row;
  FILE *f;
  if (id <= SIZE_NONE || id >= SIZE_COUNT || !file[0] || !(f = fopen(savedPath(), "r"))) return;
  size_set(id, 0, 0, 0);   // not in the file = it was the default
  while (fgets(line, sizeof line, f))
    if (sscanf(line, "%31s %f %f %f", name, &w, &h, &row) == 4 && !strcmp(name, LIST[id].name)) size_set(id, w, h, row);
  fclose(f);
}
