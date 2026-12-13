// The app's lists handed to the subtitle selector (select.h).
#ifndef NV_SUBPICK_H
#define NV_SUBPICK_H
#include "addons.h"
#include "select.h"
#include <stdint.h>

typedef struct {
  const char *original, *sub1, *sub2;
  const char *const *embLang;   // built-in tracks of the playing file
  const int *embType;           // LING_LEG_*, may be NULL
  int nEmb;
  const Legenda *add;           // add-on subtitles, in add-on order
  int nAdd;
  const char *media;            // file name or URL of what plays
  const uint64_t *synced;       // add-on subtitles seen to sync with this file
  int nSynced;
  const uint64_t *failed;       // add-on subtitles that did not download or sync
  int nFailed;
  uint64_t damaged;             // loads, but the text is broken
  int remembered;               // index of the title's remembered subtitle, -1 = none (R23)
  int rememberedDelayMs;        // and its delay
  int searches, searching;
} SubPick;

// Index of the subtitle to show: 0..nEmb-1 built-in, nEmb+i add-on, -1 none.
// `out` (may be NULL) gets the notices.
int subpick(const SubPick *p, SelSubOut *out);
#endif
