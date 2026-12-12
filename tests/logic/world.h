// A small list of streams and their subtitles for the selector tests.
#ifndef NV_WORLD_H
#define NV_WORLD_H
#include "select.h"
#include "t.h"

#define W_STREAMS 12
#define W_SUBS 8

typedef struct {
  SelStream s[W_STREAMS];
  SelSub subs[W_STREAMS][W_SUBS];
  SelContext c;
} World;

// n plain streams: the add-on says nothing, the file has English audio once read.
static void world(World *w, int n, const char *original, const char *sub1, const char *sub2) {
  int i;
  memset(w, 0, sizeof *w);
  for (i = 0; i < n; i++) {
    SelStream *s = &w->s[i];
    s->addonAudio = "en";
    s->filename = "";
    s->subs = w->subs[i];
  }
  w->c.streams = w->s; w->c.n = n;
  w->c.originalLang = original; w->c.sub1 = sub1; w->c.sub2 = sub2;
}

static SelSub *addSub(World *w, int i, const char *id, const char *lang, int check) {
  SelSub *u = &w->subs[i][w->s[i].nSubs++];
  u->id = id; u->lang = lang; u->name = ""; u->check = check;
  return u;
}

// A stream whose checks are finished, with one add-on subtitle.
static void checkedSub(World *w, int i, const char *lang, int check) {
  addSub(w, i, "a", lang, check);
  w->s[i].checked = 1;
  w->s[i].link = SEL_LINK_OK;
}
#endif
