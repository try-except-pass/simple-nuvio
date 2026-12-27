#include "subpick.h"
#include "legsync.h"
#include "linguas.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int subpick(const SubPick *p, SelSubOut *out) {
  int nAdd = p->nAdd > 0 ? p->nAdd : 0, n = p->nEmb + nAdd, i, k;
  SelSub *s = calloc((size_t)(n > 0 ? n : 1), sizeof *s);
  char (*id)[20] = calloc((size_t)(n > 0 ? n : 1), sizeof *id);
  SelStream st = { 0 };
  SelSubIn in = { 0 };
  SelSubOut local;
  if (!out) out = &local;
  memset(out, 0, sizeof *out);
  out->index = -1;
  if (!s || !id) { free(s); free(id); return -1; }
  for (i = 0; i < p->nEmb; i++) {
    int t = p->embType ? p->embType[i] : LING_LEG_COMUM;
    snprintf(id[i], sizeof id[i], "e%d", i);
    s[i].id = id[i];
    s[i].lang = p->embLang[i];
    s[i].embedded = 1;
    s[i].forced = t == LING_LEG_FORCADA;
    s[i].signsOnly = t == LING_LEG_LETREIROS;
    s[i].sdh = t == LING_LEG_SDH;
  }
  for (i = 0; i < nAdd; i++) {
    SelSub *u = &s[p->nEmb + i];
    uint64_t h = p->add[i].url[0] ? legsync_hash_url(p->add[i].url) : 0;
    snprintf(id[p->nEmb + i], sizeof id[0], "%016llx", (unsigned long long)h);
    u->id = id[p->nEmb + i];
    u->lang = p->add[i].idioma;
    u->name = p->add[i].arquivo;
    u->sdh = ling_tipo_legenda(u->name, 0, 0) == LING_LEG_SDH;   // only the file name can tell
    if (!h) u->check = SEL_SUB_FAILED;
    else if (h == p->damaged) u->check = SEL_SUB_DAMAGED;
    else for (k = 0; k < p->nSynced; k++)
      if (h == p->synced[k]) u->check = SEL_SUB_SYNCED;
    for (k = 0; k < p->nFailed; k++)
      if (h == p->failed[k] && h != p->damaged) u->check = SEL_SUB_FAILED;
  }
  st.filename = p->media ? p->media : "";
  st.addonAudio = "";
  st.subs = s;
  st.nSubs = n;
  in.c.streams = &st;
  in.c.n = 1;
  in.c.originalLang = p->original ? p->original : "";
  in.c.sub1 = p->sub1;
  in.c.sub2 = p->sub2;
  in.rememberedId = p->remembered >= 0 && p->remembered < n ? id[p->remembered] : NULL;
  in.rememberedDelayMs = p->rememberedDelayMs;
  in.searches = p->searches;
  in.searching = p->searching;
  sel_subtitle(&in, out);
  free(s); free(id);
  return out->index;
}
