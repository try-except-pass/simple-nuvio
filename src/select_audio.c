// Audio selector (R6-R9, R23).
#include "select.h"
#include "audioinfo.h"
#include "linguas.h"
#include <string.h>
#include <strings.h>

// The label says it is a commentary ("Commentary", "Commentaire", "Kommentar", "Comentario").
static int saysCommentary(const char *s) {
  for (; s && *s; s++)
    if (!strncasecmp(s, "comment", 7) || !strncasecmp(s, "coment", 6) || !strncasecmp(s, "komment", 7)) return 1;
  return 0;
}
static int commentary(const SelTrack *t) {
  return t->commentary || saysCommentary(t->t.rotulo) || saysCommentary(t->name);
}

static int quality(const AudioCand *t) {
  static const char *const Q[] = { "MP2", "MP3", "Vorbis", "Opus", "AAC", "AC-3", "DTS", "E-AC-3",
                                   "DTS-HD", "PCM", "FLAC", "DTS-HD MA", "MLP", "TrueHD" };
  const char *name = audioinfo_codec(t->codec);
  int i;
  for (i = (int)(sizeof Q / sizeof *Q) - 1; i >= 0; i--) if (!strcmp(name, Q[i])) return i + 1;
  return 0;
}

void sel_audio(const SelAudioIn *in, SelAudioOut *out) {
  int i, best = -1, bestKey = -1;
  out->index = -1;
  out->why = SEL_AUDIO_DEFAULT;
  // R23: the track picked by hand wins when the stream has it
  if (in->remembered && in->n > 0 && in->n <= 64) {
    AudioCand c[64];
    int origin;
    for (i = 0; i < in->n; i++) c[i] = in->tracks[i].t;
    i = audioesc_escolher_binge(c, in->n, in->remembered, in->binge, NULL, NULL, NULL, &origin);
    if (i >= 0) { out->index = i; out->why = SEL_AUDIO_REMEMBERED; return; }
  }
  if (!in->originalLang || ling_vaga(in->originalLang)) { out->why = SEL_AUDIO_UNKNOWN; return; }
  for (i = 0; i < in->n; i++) {
    const SelTrack *t = &in->tracks[i];
    int key, keepsVideo;
    if (!t->t.pode || commentary(t) || !ling_mesma(t->t.idioma, in->originalLang)) continue;
    // R7: video beats audio; then channels, then codec; ties keep file order
    keepsVideo = !(in->dolbyVision && in->dvDropsTrueHd && !strcmp(audioinfo_codec(t->t.codec), "TrueHD"));
    key = keepsVideo * 10000 + t->t.canais * 100 + quality(&t->t);
    if (key > bestKey) { best = i; bestKey = key; }
  }
  if (best < 0) {
    // R9: a track with no language tag gets the benefit of the doubt, as in the source selector
    for (i = 0; i < in->n; i++) {
      const SelTrack *t = &in->tracks[i];
      if (t->t.pode && !commentary(t) && ling_vaga(t->t.idioma)) {
        out->index = i; out->why = SEL_AUDIO_UNKNOWN; return;
      }
    }
    out->why = SEL_AUDIO_MISSING;
    return;
  }
  out->index = best;
  out->why = SEL_AUDIO_ORIGINAL;
}
