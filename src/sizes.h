// The size list: one entry per resizable element, in px on the 1920x1080 canvas.
// Nothing global multiplies these. Playback panels only for now; the size guide
// and its file come next (redesign-plan.md).
#ifndef NV_SIZES_H
#define NV_SIZES_H

typedef enum {
  SIZE_NONE,
  SIZE_SOURCES, SIZE_TRACKS, SIZE_EPISODES, SIZE_WINDOW,
  SIZE_CLOCK, SIZE_PAUSE_PILL,
  // Pages and their parts: factor only (row / design), no box.
  SIZE_SEARCH, SIZE_SEARCH_KEYS, SIZE_SEARCH_POSTERS, SIZE_SEARCH_GAP,
  SIZE_SEARCH_CARD_TEXT, SIZE_SEARCH_ROWS, SIZE_SEARCH_HEADING_GAP,
  SIZE_HOME, SIZE_HOME_POSTERS, SIZE_HOME_ROWS, SIZE_HOME_TITLES, SIZE_HOME_CONTINUE, SIZE_HOME_LOGO, SIZE_HOME_DETAILS,
  SIZE_HOME_HEADINGS, SIZE_HOME_CARD_TEXT, SIZE_HOME_SYNOPSIS, SIZE_HOME_BUTTON, SIZE_HOME_HEADING_GAP,
  SIZE_GALLERY, SIZE_GALLERY_POSTERS, SIZE_GALLERY_ROWS, SIZE_GALLERY_TITLES, SIZE_GALLERY_HEADINGS, SIZE_GALLERY_CARD_TEXT, SIZE_GALLERY_HEADING_GAP,
  SIZE_TITLE, SIZE_TITLE_EPISODES,
  SIZE_TITLE_LOGO, SIZE_TITLE_SYNOPSIS, SIZE_TITLE_BUTTONS, SIZE_TITLE_INFO, SIZE_TITLE_CAST, SIZE_TITLE_CAST_NAMES, SIZE_TITLE_SECTIONS,
  SIZE_TITLE_EPISODE_TEXT, SIZE_TITLE_SEASONS,
  SIZE_PLAYER, SIZE_NEXT_EPISODE, SIZE_PAUSE_SCREEN, SIZE_POPUPS, SIZE_SIDE_PANELS, SIZE_MENU, SIZE_MENU_ICONS,
  SIZE_SETTINGS,   // the Settings page: its text and elements (ajustes_tamanho_ajustes)
  SIZE_ACTOR, SIZE_EPISODE_CAST,   // appended: saved sizes.txt files are keyed by name
  SIZE_LIBCLEAN,   // "Limpar biblioteca" page: poster width
  SIZE_COLLECTION, // collection page: poster width
  SIZE_COLLECTION_LOGO, SIZE_COLLECTION_DETAILS, SIZE_COLLECTION_SYNOPSIS, SIZE_COLLECTION_CREDITS, SIZE_COLLECTION_TITLE, SIZE_COLLECTION_PANEL,   // its side panel
  SIZE_TITLE_EPISODES_STD,   // episode card width in the Standard layout
  SIZE_GALLERY_MARGIN,       // px from the window edge to where the Gallery posters start
  SIZE_SAVED, SIZE_NOTICES, SIZE_PHONE,   // split from SIZE_SIDE_PANELS (now the synopsis reader only)
  // Side margins per page (size_margin). The Gallery's left one is SIZE_GALLERY_MARGIN.
  SIZE_HOME_LEFT, SIZE_HOME_RIGHT, SIZE_GALLERY_RIGHT,
  SIZE_SEARCH_LEFT, SIZE_SEARCH_RIGHT, SIZE_TITLE_LEFT,
  SIZE_TITLE_RIGHT, SIZE_ACTOR_LEFT, SIZE_ACTOR_RIGHT,
  SIZE_COLLECTION_LEFT, SIZE_COLLECTION_RIGHT, SIZE_LIBCLEAN_LEFT,
  SIZE_LIBCLEAN_RIGHT, SIZE_PLAYER_LEFT, SIZE_PLAYER_RIGHT,
  // Text-only size of the panels whose own size is one step (size_text_k).
  SIZE_TEXT_POPUPS, SIZE_TEXT_EPISODE_CAST, SIZE_TEXT_SIDE_PANELS, SIZE_TEXT_SAVED, SIZE_TEXT_NOTICES,
  SIZE_TEXT_PHONE, SIZE_TEXT_WINDOW, SIZE_TEXT_MENU,
  SIZE_GALLERY_TOP, SIZE_COLLECTION_TOP,   // the line where the content starts
  SIZE_TEXT_ACTOR, SIZE_ACTOR_ROWS,        // the person page's text and the gap between its poster rows
  SIZE_TEXT_SETTINGS,
  SIZE_SEARCH_KB,                          // the search keyboard: width and height, in percent (SIZE_SEARCH_KEYS is the box)
  SIZE_MENU_LEFT,                          // the side menu's distance from the screen edge (size_margin)
  // The preview card over a Home row: its own element sizes, text inset and card side margin (size_margin).
  SIZE_PREVIEW_LOGO, SIZE_PREVIEW_BUTTONS, SIZE_PREVIEW_SYNOPSIS, SIZE_PREVIEW_INFO, SIZE_PREVIEW_LEFT, SIZE_PREVIEW_CARD,
  SIZE_COUNT
} SizeId;

// w, h: the box (0 = follows its contents). row: the unit that sets text size.
void size_set(SizeId id, float w, float h, float row);   // clamped to the entry's limits
void size_get(SizeId id, float *w, float *h, float *row);

// A page's side margin: px added to the page's own edge (negative: outwards).
float size_margin(SizeId id);

// The element being drawn, so its material can have its own transparency. enter returns the one before.
SizeId size_panel_enter(SizeId id);
SizeId size_panel(void);
// A panel's text-only multiplier: glyphs grow or shrink, the panel's box does not. 1 = untouched.
float size_text_k(SizeId panel);

// Canvas px per design px of the element's contents.
float size_factor(SizeId id);
// Shrinks one element on screen by k without changing its size; SIZE_NONE clears it.
void size_previa(SizeId id, float k);
// Box panels whose height follows the contents until one is chosen (design px, clock strip included).
void size_drawn(SizeId id, float h);
float size_fixed_height(SizeId id);   // 0 = follows the contents
void size_freeze(SizeId id);
float size_row_max(SizeId id);        // the largest row the box's width holds
// The one file per device: only what the user changed, keyed by name.
void sizes_load(const char *dir);   // forgets what was chosen, then reads <dir>/sizes.txt
int  sizes_save(void);              // 0 = not written (unreadable file, or no room)
// The saved copy ("Save current UI preferences"), beside sizes.txt. Restoring one element puts the saved choice back.
int  sizes_keep(void);              // 0 = not written
int  sizes_kept(void);              // 1 = there is a saved copy
void sizes_restore(SizeId id);
// What a draw call inside a layer scaled by gfx_escala_ui() multiplies by.
float size_k(SizeId id);
// The box in the element's own design px, never larger than the screen.
float size_width(SizeId id);
float size_height(SizeId id);

#endif
