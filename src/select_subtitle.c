// Subtitle selector and the level of a stream (R10-R12, R16-R23).
#include "select.h"
#include "linguas.h"
#include <string.h>
#include <ctype.h>

int sel_forced_only(const SelContext *c) {
  return c->originalLang && !ling_vaga(c->originalLang) && c->sub1 && ling_nivel(c->sub1, c->sub1) &&
         ling_mesma(c->originalLang, c->sub1);
}

// 0 = first language, 1 = second, -1 = neither. *exact as in R21.
static int language(const SelContext *c, const SelSub *s, int *exact) {
  int n = ling_nivel(s->lang, c->sub1), second = 0;
  if (!n) { n = ling_nivel(s->lang, c->sub2); second = 1; }
  if (exact) *exact = n == 2;
  return n ? second : -1;
}

// Letters and digits of a file name, without its extension.
static size_t key(const char *name, char *out, size_t tam) {
  const char *dot = strrchr(name, '.');
  size_t n = dot && strlen(dot) <= 5 ? (size_t)(dot - name) : strlen(name), k = 0;
  for (size_t j = 0; j < n && k + 1 < tam; j++)
    if (isalnum((unsigned char)name[j])) out[k++] = (char)tolower((unsigned char)name[j]);
  out[k] = 0;
  return k;
}

// "Probably in sync" (R10): same file name as the release, or confirmed on a
// stream of the same length. Unproven clues.
static int probably(const SelContext *c, int i, const SelSub *s) {
  const SelStream *st = &c->streams[i];
  int k, u;
  if (s->name && st->filename) {   // under 12 characters a name proves nothing
    char a[512], b[512];
    if (key(s->name, a, sizeof a) >= 12 && (key(st->filename, b, sizeof b), !strcmp(a, b))) return 1;
  }
  if (st->durationMs <= 0 || !s->id || !s->id[0]) return 0;
  for (k = 0; k < c->n; k++) {
    const SelStream *o = &c->streams[k];
    long d = o->durationMs - st->durationMs;
    if (k == i || o->durationMs <= 0 || d > 100 || d < -100) continue;
    for (u = 0; u < o->nSubs; u++)
      if (!o->subs[u].embedded && o->subs[u].check == SEL_SUB_SYNCED &&
          o->subs[u].id && !strcmp(o->subs[u].id, s->id)) return 1;
  }
  return 0;
}

// Within a level and a language: exact tag, then plain before SDH, then built-in first.
static int detail(const SelSub *s, int exact) {
  return (exact ? 0 : 1) * 4 + (s->sdh ? 1 : 0) * 2 + (s->embedded ? 0 : 1);
}

// Ranking of one subtitle: smaller is better, -1 = not usable. A damaged one of
// the first language goes before any of the second (R18).
static int rank(const SelContext *c, int i, int u, int *level) {
  const SelSub *s = &c->streams[i].subs[u];
  int forced = sel_forced_only(c), exact, lang, step, group;
  if (s->check == SEL_SUB_NOFIT || s->check == SEL_SUB_FAILED) return -1;
  lang = language(c, s, &exact);
  if (lang < 0) return -1;
  if (forced ? (lang != 0 || !(s->forced || s->signsOnly)) : (s->forced || s->signsOnly)) return -1;
  if (s->check == SEL_SUB_SYNCED || (s->embedded && s->check == SEL_SUB_UNTESTED)) step = 0;
  else if (s->check == SEL_SUB_UNTESTED && probably(c, i, s)) step = 1;
  else step = 2;
  if (level) *level = 1 + step * 2 + lang;
  // groups: sound ones by level; then damaged first language; damaged second
  group = s->check == SEL_SUB_DAMAGED ? (lang == 0 ? 1 : 3) : 0;
  // a damaged first-language one also beats a sound second-language one
  if (s->check != SEL_SUB_DAMAGED && lang == 1) {
    for (int k = 0; k < c->streams[i].nSubs; k++) {
      const SelSub *o = &c->streams[i].subs[k];
      int e;
      if (language(c, o, &e) == 0 && !o->forced && !o->signsOnly &&
          o->check != SEL_SUB_NOFIT && o->check != SEL_SUB_FAILED && o->check != SEL_SUB_DAMAGED)
        return (1 + step * 2 + lang) * 8 + detail(s, exact);
    }
    group = 2;
  }
  return group * 100 + (1 + step * 2 + lang) * 8 + detail(s, exact);
}

static int best(const SelContext *c, int i, int *level) {
  const SelStream *st = &c->streams[i];
  int u, pick = -1, key = 0, lv;
  for (u = 0; u < st->nSubs; u++) {
    int k = rank(c, i, u, &lv);
    if (k >= 0 && (pick < 0 || k < key)) { pick = u; key = k; if (level) *level = lv; }
  }
  return pick;
}

int sel_stream_level(const SelContext *c, int i, int *exact) {
  int level = SEL_L_NONE, u;
  if (exact) *exact = 0;
  if (i < 0 || i >= c->n || sel_forced_only(c)) return SEL_L_NONE;
  u = best(c, i, &level);
  if (u < 0 || c->streams[i].subs[u].check == SEL_SUB_DAMAGED) return SEL_L_NONE;
  if (exact) language(c, &c->streams[i].subs[u], exact);
  return level;
}

// Every subtitle of the wanted languages, on every stream, failed the sync test.
static int allFailed(const SelContext *c) {
  int i, u, any = 0;
  for (i = 0; i < c->n; i++)
    for (u = 0; u < c->streams[i].nSubs; u++) {
      const SelSub *s = &c->streams[i].subs[u];
      if (language(c, s, NULL) < 0 || s->forced || s->signsOnly) continue;
      if (s->check != SEL_SUB_NOFIT) return 0;
      any = 1;
    }
  return any;
}

void sel_subtitle(const SelSubIn *in, SelSubOut *out) {
  const SelContext *c = &in->c;
  const SelStream *st;
  int u, level = SEL_L_NONE, wanted = 0;
  memset(out, 0, sizeof *out);
  out->index = -1;
  out->level = SEL_L_NONE;
  if (in->current < 0 || in->current >= c->n) return;
  st = &c->streams[in->current];
  // R23: the remembered one, without ranking, while it still works
  if (in->rememberedId && in->rememberedId[0])
    for (u = 0; u < st->nSubs; u++) {
      const SelSub *s = &st->subs[u];
      if (!s->id || strcmp(s->id, in->rememberedId) || s->check == SEL_SUB_FAILED) continue;
      out->index = u;
      out->delayMs = in->rememberedDelayMs;
      rank(c, in->current, u, &out->level);
      return;
    }
  u = best(c, in->current, &level);
  if (u >= 0) {
    out->index = u;
    out->level = level;
    out->unconfirmed = !sel_forced_only(c) && level >= SEL_L_MAIN_UNTESTED && !in->searching;
    return;
  }
  if (sel_forced_only(c)) return;
  for (u = 0; u < st->nSubs; u++)
    if (language(c, &st->subs[u], NULL) >= 0 && !st->subs[u].forced && !st->subs[u].signsOnly) wanted = 1;
  out->searchAgain = !wanted && ((c->sub1 && ling_nivel(c->sub1, c->sub1)) ||
                                 (c->sub2 && ling_nivel(c->sub2, c->sub2))) && in->searches < SEL_SEARCH_MAX;
  out->allFailed = wanted && !in->searching && allFailed(c);
}
