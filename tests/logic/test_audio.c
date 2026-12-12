#include "select.h"
#include "t.h"

static SelTrack tr[8];
static SelAudioIn in;
static SelAudioOut out;

static void setup(const char *original) {
  memset(tr, 0, sizeof tr);
  memset(&in, 0, sizeof in);
  in.tracks = tr; in.originalLang = original; in.binge = "";
}
static void track(const char *lang, const char *codec, const char *label, int channels) {
  SelTrack *t = &tr[in.n];
  t->t.idioma = lang; t->t.codec = codec; t->t.rotulo = label; t->t.canais = channels;
  t->t.pode = 1; t->t.numero = ++in.n;
}
static void go(void) { sel_audio(&in, &out); }

static void R6_plays_the_original_language(void) {
  setup("ja");
  track("por", "eac3", "Portuguese", 6);
  track("eng", "eac3", "English", 6);
  track("jpn", "aac", "Japanese", 2);
  go();
  CHECK_EQ(out.index, 2); CHECK_EQ(out.why, SEL_AUDIO_ORIGINAL);
}

static void R6_original_covers_any_region_of_the_language(void) {
  setup("pt");
  track("en", "eac3", "English", 6);
  track("pt-BR", "eac3", "Portuguese", 6);
  go();
  CHECK_EQ(out.index, 1);
}

static void R7_best_original_the_device_can_play(void) {
  setup("en");
  track("en", "ac3", "English 5.1", 6);
  track("en", "truehd", "English TrueHD 7.1", 8);
  track("en", "eac3", "English 7.1", 8);
  go();
  CHECK_EQ(out.index, 1);
  tr[1].t.pode = 0;
  go();
  CHECK_EQ(out.index, 2);
}

static void R7_commentary_named_in_the_file(void) {
  setup("en");
  track("en", "truehd", "English", 8);
  track("en", "ac3", "English", 2);
  tr[0].name = "Director commentary";
  go();
  CHECK_EQ(out.index, 1);
}

static void R7_never_a_commentary(void) {
  setup("en");
  track("en", "truehd", "Director's Commentary", 8);
  track("en", "ac3", "English 2.0", 2);
  go();
  CHECK_EQ(out.index, 1);
  tr[0].t.rotulo = "English"; tr[0].commentary = 1;
  go();
  CHECK_EQ(out.index, 1);
}

static void R7_video_beats_audio_keeps_dolby_vision(void) {
  setup("en");
  track("en", "truehd", "TrueHD Atmos 7.1", 8);
  track("en", "eac3", "E-AC-3 5.1", 6);
  in.dolbyVision = 1; in.dvDropsTrueHd = 1;
  go();
  CHECK_EQ(out.index, 1);
  in.dvDropsTrueHd = 0;
  go();
  CHECK_EQ(out.index, 0);
  in.dvDropsTrueHd = 1; in.dolbyVision = 0;
  go();
  CHECK_EQ(out.index, 0);
  in.dolbyVision = 1; in.n = 1;
  go();
  CHECK_EQ(out.index, 0);   // nothing else to use
}

static void R8_unknown_original_leaves_the_default_and_says_so(void) {
  setup("");
  track("it", "ac3", "Italian", 6);
  go();
  CHECK_EQ(out.index, -1); CHECK_EQ(out.why, SEL_AUDIO_UNKNOWN);
}

static void R9_no_original_track_is_reported(void) {
  setup("en");
  track("it", "ac3", "Italian", 6);
  go();
  CHECK_EQ(out.index, -1); CHECK_EQ(out.why, SEL_AUDIO_MISSING);
}

static void R23_hand_picked_track_wins_over_original(void) {
  AudioLembrada m = { "pt", "A_EAC3", "Portuguese", 6, 1, "group-a" };
  setup("en");
  track("por", "eac3", "Portuguese", 6);
  track("eng", "truehd", "English", 8);
  in.remembered = &m; in.binge = "group-b";   // another release: matched by language
  go();
  CHECK_EQ(out.index, 0); CHECK_EQ(out.why, SEL_AUDIO_REMEMBERED);
  tr[0].t.idioma = "ita"; tr[0].t.rotulo = "Italian";
  go();
  CHECK_EQ(out.index, 1); CHECK_EQ(out.why, SEL_AUDIO_ORIGINAL);
}

static void R23_same_release_gives_back_the_exact_track(void) {
  AudioLembrada m = { "ja", "A_AAC", "Japanese AAC 2.0", 2, 2, "group-a" };
  setup("ja");
  track("ja", "aac", "Japanese AAC 2.0", 2);
  track("ja", "aac", "Japanese AAC 2.0", 2);   // the commentary, under the same label
  in.remembered = &m; in.binge = "group-a";
  go();
  CHECK_EQ(out.index, 1); CHECK_EQ(out.why, SEL_AUDIO_REMEMBERED);
  in.binge = "";   // the track number means nothing outside its release
  go();
  CHECK_EQ(out.index, 0);
}

static void R9_only_dubs_is_missing(void) {
  setup("ja");
  track("por", "eac3", "Portuguese", 6);
  track("eng", "eac3", "English", 6);
  go();
  CHECK_EQ(out.index, -1); CHECK_EQ(out.why, SEL_AUDIO_MISSING);
}

static void R8_placeholder_original_counts_as_unknown(void) {
  static const char *const vague[] = { "xx", "zxx" };
  for (int k = 0; k < 2; k++) {
    setup(vague[k]);
    track("por", "eac3", "Portuguese", 6);
    go();
    CHECK_EQ(out.index, -1); CHECK_EQ(out.why, SEL_AUDIO_UNKNOWN);
  }
}

static void R9_untagged_track_gets_the_benefit_of_the_doubt(void) {
  setup("en");
  track("por", "eac3", "Portuguese", 6);
  track("", "ac3", "Commentary", 2);
  track(NULL, "ac3", "Track 3", 2);
  track("", "ac3", "Track 4", 6);
  go();
  CHECK_EQ(out.index, 2); CHECK_EQ(out.why, SEL_AUDIO_UNKNOWN);
}

int main(void) {
  RUN(R6_plays_the_original_language);
  RUN(R6_original_covers_any_region_of_the_language);
  RUN(R7_best_original_the_device_can_play);
  RUN(R7_commentary_named_in_the_file);
  RUN(R7_never_a_commentary);
  RUN(R7_video_beats_audio_keeps_dolby_vision);
  RUN(R8_unknown_original_leaves_the_default_and_says_so);
  RUN(R9_no_original_track_is_reported);
  RUN(R23_hand_picked_track_wins_over_original);
  RUN(R23_same_release_gives_back_the_exact_track);
  RUN(R9_only_dubs_is_missing);
  RUN(R8_placeholder_original_counts_as_unknown);
  RUN(R9_untagged_track_gets_the_benefit_of_the_doubt);
  return T_END("audio");
}
