// The removal guide's list: one entry per small piece of a screen that can be hidden.
// A piece that already has a setting flips that setting; the rest are kept in one
// file per device, hidden.txt.
#ifndef NV_PIECES_H
#define NV_PIECES_H

typedef enum {
  PIECE_HOME_HEADINGS, PIECE_HOME_TYPE, PIECE_CARD_NAMES, PIECE_HOME_RATINGS,
  // Home, then its Gallery twin right after it (piece_on_view).
  PIECE_POSITION, PIECE_POSITION_GAL,
  PIECE_CW_BADGE, PIECE_CW_BADGE_GAL,
  PIECE_CW_EPISODE, PIECE_CW_EPISODE_GAL,
  PIECE_CW_NUMBER, PIECE_CW_NUMBER_GAL,
  PIECE_CW_BAR, PIECE_CW_BAR_GAL,
  PIECE_HERO_LOGO, PIECE_HERO_STATUS, PIECE_HERO_GENRE, PIECE_HERO_YEAR, PIECE_HERO_DURATION,
  PIECE_HERO_AGE, PIECE_HERO_RATING, PIECE_HERO_SYNOPSIS,
  PIECE_GAL_HEADINGS, PIECE_GAL_RATINGS,
  PIECE_TITLE_LOGO, PIECE_TITLE_SYNOPSIS, PIECE_TITLE_GENRE, PIECE_TITLE_YEAR, PIECE_TITLE_DURATION,
  PIECE_TITLE_RATINGS, PIECE_TITLE_CAST, PIECE_TITLE_NOTES, PIECE_TITLE_DETAILS,
  PIECE_EPCARD_SYNOPSIS,
  PIECE_MENU_META, PIECE_PROFILE_ACTION,
  PIECE_PLAYER_FORMAT, PIECE_PLAYER_CODEC,
  PIECE_TRACK_DETAIL,
  PIECE_EPISODES_DATE, PIECE_EPISODES_SYNOPSIS, PIECE_EPISODES_COUNT,
  PIECE_NEXT_DATE, PIECE_NEXT_SYNOPSIS,
  PIECE_PAUSE_OVERLAY, PIECE_PAUSE_KICKER, PIECE_PAUSE_EPISODE, PIECE_PAUSE_META,
  PIECE_CLOCK,
  PIECE_COUNT
} PieceId;

int  piece_on(PieceId id);
// For a piece with a Gallery twin: `gallery` picks the twin.
static inline int piece_on_view(PieceId id, int gallery) { return piece_on((PieceId)(id + (gallery ? 1 : 0))); }
void piece_set(PieceId id, int on);   // saved at once
const char *piece_name(PieceId id);   // Portuguese: goes through i18n()
void pieces_load(const char *dir);    // forgets what was hidden, then reads <dir>/hidden.txt

#endif
