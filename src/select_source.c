// Source selector (R1-R5, R8, R9, R12-R15, R19, R20, R23-R26).
#include "select.h"
#include "linguas.h"
#include <string.h>

// 1 = one of the comma-separated tags is the original language, or names none.
static int hasOriginal(const char *tags, const char *original) {
  char tag[64];
  while (*tags) {
    size_t n;
    while (*tags == ' ') tags++;
    n = strcspn(tags, ",+/|;");
    if (n && n < sizeof tag) {
      memcpy(tag, tags, n);
      tag[n] = 0;
      for (size_t k = n; k && tag[k - 1] == ' '; k--) tag[k - 1] = 0;
      if (ling_vaga(tag) || ling_mesma(tag, original)) return 1;
    }
    tags += n;
    if (*tags) tags++;
  }
  return 0;
}

int sel_stream_audio(const SelContext *c, int i) {
  const SelStream *s = &c->streams[i];
  const char *tags;
  if (!c->originalLang || ling_vaga(c->originalLang)) return 1;   // R8
  tags = s->addonAudio && s->addonAudio[0] ? s->addonAudio : s->fileAudio;
  if (!tags) return -1;
  // a file read with no language tags gets the benefit of the doubt
  return tags[0] ? hasOriginal(tags, c->originalLang) : 1;
}

static int inList(const SelSourceIn *in, int i) {
  const SelStream *s = &in->c.streams[i];
  return i >= (in->picked > 0 ? in->picked : 0) &&                       // R5
         !s->notice && !s->uncached && !s->torrentOnly && !s->filtered;  // R1
}
// R25, R26: a last resort. The hand-picked one never is.
static int lastResort(const SelSourceIn *in, int i) {
  return i != in->picked && (in->c.streams[i].left || in->c.streams[i].otherTitle);
}

// Under a third of the title's running time: a clip, or another title's file (R3).
static int tooShort(const SelSourceIn *in, int i) {
  const SelStream *s = &in->c.streams[i];
  return s->durationMs > 0 && in->runtimeSec > 0 && s->durationMs / 1000 < in->runtimeSec / 3;
}
static int broken(const SelSourceIn *in, int i) {
  const SelStream *s = &in->c.streams[i];
  // the playing stream is judged by the player, never by the probe (R3)
  return s->link == SEL_LINK_BROKEN || (s->link == SEL_LINK_NO_ANSWER && i != in->current) || tooShort(in, i);
}

// A last resort is listed only while no other stream works.
static int listed(const SelSourceIn *in, int i) {
  if (!inList(in, i)) return 0;
  if (!lastResort(in, i)) return 1;
  for (int k = 0; k < in->c.n; k++)
    if (k != i && inList(in, k) && !lastResort(in, k) && !broken(in, k)) return 0;
  return 1;
}

static int usable(const SelSourceIn *in, int i) {
  return i >= 0 && i < in->c.n && listed(in, i) && !broken(in, i);
}

// Usable and not known to lack the original audio.
static int candidate(const SelSourceIn *in, int i) {
  return usable(in, i) && sel_stream_audio(&in->c, i) != 0;
}

typedef struct {
  int best, level, exact;   // best stream with original audio, -1 = none
  int pending;              // streams of the window still being checked
  int firstPending;
} Ranking;

// The playing stream plus the next 3 with original audio, 3 more while nothing
// in the window reaches level 4 (R13). Ties go to add-on order (R12, R21).
static void rankStreams(const SelSourceIn *in, Ranking *r, SelSourceOut *out) {
  int size = 3;
  for (;;) {
    int i, taken = 0, more = 0;
    r->best = r->firstPending = -1;
    r->level = SEL_L_NONE + 1;
    r->exact = r->pending = 0;
    out->nCheck = 0;
    for (i = 0; i < in->c.n; i++) {
      int level, exact;
      if (!candidate(in, i)) continue;
      if (i != in->current && taken >= size) { more = 1; continue; }
      if (i != in->current) taken++;
      if (!in->c.streams[i].checked) {
        r->pending++;
        if (r->firstPending < 0) r->firstPending = i;
        if (out->nCheck < SEL_CHECK_MAX) out->check[out->nCheck++] = i;
      }
      if (sel_stream_audio(&in->c, i) != 1) continue;
      level = sel_stream_level(&in->c, i, &exact);
      if (level < r->level || (level == r->level && exact > r->exact)) {
        r->best = i; r->level = level; r->exact = exact;
      }
    }
    if (r->pending || !more || r->level <= SEL_L_SECOND_PROBABLY) return;
    size += 3;
  }
}

// No check still running can change the answer.
static int settled(const Ranking *r) {
  return !r->pending || (r->best >= 0 && r->level == SEL_L_MAIN_SYNCED && r->exact && r->firstPending > r->best);
}

static void to(SelSourceOut *out, int action, int index, int level) {
  out->action = action;
  out->index = index;
  out->level = level;
}

// Keep or start the playing stream and check it.
static void play(const SelSourceIn *in, SelSourceOut *out, int action, int index) {
  to(out, action, index, sel_stream_level(&in->c, index, NULL));
  if (!in->c.streams[index].checked) out->check[out->nCheck++] = index;
}

// R20: original audio only, in list order; no levels.
static void listOrder(const SelSourceIn *in, SelSourceOut *out) {
  int i;
  if (sel_stream_audio(&in->c, in->current) == 1) return;
  for (i = 0; i < in->c.n && out->nCheck < SEL_CHECK_MAX; i++) {
    int audio;
    if (!candidate(in, i)) continue;
    audio = sel_stream_audio(&in->c, i);
    if (audio == 1 && !out->nCheck) { to(out, SEL_SWITCH, i, SEL_L_NONE); return; }
    out->check[out->nCheck++] = i;
  }
  out->searching = out->nCheck > 0;
}

// R25: the best stream already found to have the original audio and a subtitle that fits, else the next one in the
// list, going round. After them those the probe got no answer from (a slow debrid link does that too, and the person
// asked), then the last resorts. SEL_KEEP = there is no other.
static int askedTier(const SelSourceIn *in, int i) {
  if (!inList(in, i)) return -1;
  if (broken(in, i) && in->c.streams[i].link != SEL_LINK_NO_ANSWER) return -1;
  return (in->c.streams[i].link == SEL_LINK_NO_ANSWER) + 2 * lastResort(in, i);
}
static void anotherStream(const SelSourceIn *asked, SelSourceOut *out) {
  SelSourceIn in = *asked;
  int k, tier, best = -1, bestLevel = SEL_L_SECOND_PROBABLY + 1;
  in.picked = -1;
  for (tier = 0; tier < 4 && best < 0; tier++) {
    for (k = 1; k < in.c.n; k++) {
      int i = (in.current + k) % in.c.n, level;
      if (askedTier(&in, i) != tier) continue;
      if (!in.c.streams[i].checked || sel_stream_audio(&in.c, i) != 1) continue;
      level = sel_stream_level(&in.c, i, NULL);
      if (level < bestLevel) { best = i; bestLevel = level; }
    }
    for (int audio = 1; audio >= 0 && best < 0; audio--)   // without the original audio only if no other has it
      for (k = 1; k < in.c.n && best < 0; k++) {
        int i = (in.current + k) % in.c.n;
        if (askedTier(&in, i) != tier) continue;
        if (!audio || sel_stream_audio(&in.c, i) != 0) best = i;
      }
  }
  if (best >= 0) play(&in, out, SEL_PLAY, best);
}

void sel_source(const SelSourceIn *in, SelSourceOut *out) {
  long limit = in->limitMs > 0 ? in->limitMs : SEL_LIMIT_MS;
  int i, nBroken = 0, anyOriginal = 0, anyUsable = 0, current = in->current;
  int curAudio, curLevel, timeUp, regain;
  Ranking r;

  memset(out, 0, sizeof *out);
  out->index = -1;
  out->level = SEL_L_NONE;
  out->deadlineMs = in->deadlineMs > 0 ? in->deadlineMs : limit;
  out->originalUnknown = !in->c.originalLang || ling_vaga(in->c.originalLang);

  if (in->askedNext && current >= 0) { anotherStream(in, out); return; }

  for (i = 0; i < in->c.n; i++) {
    if (listed(in, i) && broken(in, i)) nBroken++;
    if (usable(in, i)) anyUsable = 1;
    if (candidate(in, i)) anyOriginal = 1;
  }

  // R3: a link that had played is retried once; the same short file would come back short
  if (current >= 0 && broken(in, current) && !tooShort(in, current) && in->c.streams[current].played && !in->c.streams[current].retried) {
    to(out, SEL_RETRY, current, sel_stream_level(&in->c, current, NULL));
    return;
  }

  // R23: the remembered stream, without ranking, while it works
  if (in->picked < 0 && usable(in, in->remembered)) {
    if (current < 0) { play(in, out, SEL_PLAY, in->remembered); return; }
    if (current == in->remembered) { play(in, out, SEL_KEEP, current); return; }
  }

  if (current < 0 || broken(in, current)) {
    int next = -1;
    if (nBroken >= SEL_BROKEN_MAX || !anyUsable) { out->action = SEL_GIVE_UP; return; }
    if (!anyOriginal) { out->action = SEL_NO_ORIGINAL; return; }   // R9
    if (current < 0) {
      if (in->picked < 0 && usable(in, in->preferred)) next = in->preferred;   // R24
      else for (i = 0; i < in->c.n && next < 0; i++) if (usable(in, i)) next = i;   // R2
    } else {
      for (i = current + 1; i < in->c.n && next < 0; i++) if (candidate(in, i)) next = i;
      for (i = 0; i < current && next < 0; i++) if (candidate(in, i)) next = i;
    }
    play(in, out, SEL_PLAY, next);
    return;
  }

  // R5: a stream picked by hand is never switched away from while it plays; a
  // subtitle picked by hand freezes the stream the same way. Only the playing
  // stream is still checked (its subtitles are searched); a broken link still
  // moves down the list above.
  if ((in->picked >= 0 && current == in->picked) || in->subPicked) {
    out->level = sel_stream_level(&in->c, current, NULL);
    if (!in->subPicked && !in->c.streams[current].checked) out->check[out->nCheck++] = current;
    out->searching = out->nCheck > 0;
    return;
  }

  // the playing one may be unlisted (picked by hand): it is judged on its own audio
  if (!anyOriginal && sel_stream_audio(&in->c, current) == 0) { out->action = SEL_NO_ORIGINAL; return; }
  curAudio = sel_stream_audio(&in->c, current);
  curLevel = sel_stream_level(&in->c, current, NULL);
  out->level = curLevel;
  if (sel_forced_only(&in->c)) { listOrder(in, out); return; }

  timeUp = in->elapsedMs >= out->deadlineMs;
  // R19: the stream cannot deliver what it was chosen for
  regain = curAudio == 1 && in->chosenLevel > 0 && in->c.streams[current].checked && curLevel > in->chosenLevel;

  // R14 used: only the playing stream is still checked
  if (curAudio == 1 && !regain && (in->switched || curLevel == SEL_L_MAIN_SYNCED)) {
    if (!in->c.streams[current].checked) out->check[out->nCheck++] = current;
    out->searching = out->nCheck > 0;
    return;
  }

  rankStreams(in, &r, out);

  if (curAudio == 0) {   // R14: looking for the original audio; the limit never gives up on it
    // The playing file is wrong for certain: one confirmed in sync, with none before it still being checked, is
    // enough. Waiting for the ones after it kept the wrong film on screen 17 s longer (#78).
    int enough = r.level <= SEL_L_SECOND_SYNCED && r.firstPending > r.best;
    if (r.best >= 0 && (settled(&r) || enough || timeUp)) {
      to(out, SEL_SWITCH, r.best, r.level);
    } else if (timeUp) {   // R15: 2 more minutes, and so on
      while (in->elapsedMs >= out->deadlineMs) out->deadlineMs += limit;
    }
  } else if (r.best >= 0 && r.best != current && r.level < curLevel &&
             (regain ? settled(&r)
                     : curAudio == 1 || timeUp ? r.level <= SEL_L_SECOND_PROBABLY && (settled(&r) || timeUp) : 0)) {
    to(out, SEL_SWITCH, r.best, r.level);
    out->regain = regain;
  } else if (timeUp && !regain) {
    out->nCheck = 0;
    if (!in->c.streams[current].checked) out->check[out->nCheck++] = current;
  }
  out->searching = out->nCheck > 0;
}
