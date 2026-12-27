#include "world.h"
#include "subpick.h"
#include "legsync.h"
#include "subfetch.h"
#include "linguas.h"
#include <string.h>

static World w;
static SelSubIn in;
static SelSubOut out;

static void setup(const char *original, const char *sub1, const char *sub2) {
  world(&w, 2, original, sub1, sub2);
  memset(&in, 0, sizeof in);
  w.s[0].checked = 1;
}
static void go(void) { in.c = w.c; sel_subtitle(&in, &out); }

static void R10_levels_go_confirmed_probably_untested_main_before_second(void) {
  // add-on order is the reverse of the wanted order
  static const char *lang[6] = { "fr", "de", "fr", "de", "fr", "de" };
  int want[6] = { SEL_L_MAIN_SYNCED, SEL_L_SECOND_SYNCED, SEL_L_MAIN_PROBABLY,
                  SEL_L_SECOND_PROBABLY, SEL_L_MAIN_UNTESTED, SEL_L_SECOND_UNTESTED };
  SelSub *u[6];
  setup("en", "de", "fr");
  w.s[0].filename = "Show.S01E01.WEB.mkv";
  u[5] = addSub(&w, 0, "u2", lang[0], SEL_SUB_UNTESTED);
  u[4] = addSub(&w, 0, "u1", lang[1], SEL_SUB_UNTESTED);
  u[3] = addSub(&w, 0, "p2", lang[2], SEL_SUB_UNTESTED); u[3]->name = "show s01e01 web.srt";
  u[2] = addSub(&w, 0, "p1", lang[3], SEL_SUB_UNTESTED); u[2]->name = "show s01e01 web.srt";
  u[1] = addSub(&w, 0, "c2", lang[4], SEL_SUB_SYNCED);
  u[0] = addSub(&w, 0, "c1", lang[5], SEL_SUB_SYNCED);
  for (int k = 0; k < 6; k++) {
    go();
    CHECK(out.index >= 0 && &w.subs[0][out.index] == u[k]);
    CHECK_EQ(out.level, want[k]);
    u[k]->check = SEL_SUB_NOFIT;
  }
}

static void R10_full_built_in_track_counts_as_confirmed(void) {
  setup("en", "es", "pt-BR");
  addSub(&w, 0, "a", "es", SEL_SUB_UNTESTED);
  addSub(&w, 0, "e", "spa", SEL_SUB_UNTESTED)->embedded = 1;
  go();
  CHECK_EQ(out.index, 1); CHECK_EQ(out.level, SEL_L_MAIN_SYNCED);
}

static void R10_probably_same_length_as_a_confirmed_stream(void) {
  setup("en", "fr", "de");
  w.s[0].durationMs = 5400000; w.s[1].durationMs = 5400050;
  addSub(&w, 0, "a", "fr", SEL_SUB_UNTESTED);
  addSub(&w, 1, "a", "fr", SEL_SUB_SYNCED);
  go();
  CHECK_EQ(out.level, SEL_L_MAIN_PROBABLY);
  w.s[1].durationMs = 5401000;
  go();
  CHECK_EQ(out.level, SEL_L_MAIN_UNTESTED);
}

static void R11_subtitle_that_did_not_fit_is_discarded(void) {
  setup("en", "pt-PT", "en");
  addSub(&w, 0, "a", "pt-PT", SEL_SUB_NOFIT);
  addSub(&w, 0, "b", "en", SEL_SUB_UNTESTED);
  go();
  CHECK_EQ(out.index, 1);
}

static void R12_tie_built_in_first_then_add_on_order(void) {
  setup("en", "fr", "de");
  addSub(&w, 0, "a", "fr", SEL_SUB_SYNCED);
  addSub(&w, 0, "b", "fr", SEL_SUB_SYNCED);
  go();
  CHECK_EQ(out.index, 0);
  addSub(&w, 0, "e", "fr", SEL_SUB_UNTESTED)->embedded = 1;
  go();
  CHECK_EQ(out.index, 2);
}

static void R12_signs_only_is_not_a_full_subtitle(void) {
  SelSub *s;
  setup("ja", "en", "es");
  s = addSub(&w, 0, "e", "en", SEL_SUB_UNTESTED); s->embedded = 1; s->signsOnly = 1;
  addSub(&w, 0, "a", "en", SEL_SUB_UNTESTED);
  go();
  CHECK_EQ(out.index, 1); CHECK_EQ(out.level, SEL_L_MAIN_UNTESTED);
}

static void R16_unconfirmed_notice_when_nothing_reaches_1_to_4(void) {
  setup("en", "fr", "de");
  addSub(&w, 0, "a", "fr", SEL_SUB_UNTESTED);
  in.searching = 1;
  go();
  CHECK(!out.unconfirmed);
  in.searching = 0;
  go();
  CHECK_EQ(out.index, 0); CHECK(out.unconfirmed);
  w.subs[0][0].check = SEL_SUB_SYNCED;
  go();
  CHECK(!out.unconfirmed);
}

static void R17_best_guess_is_shown_at_once(void) {
  setup("en", "pt-PT", "en");
  w.s[0].checked = 0;
  addSub(&w, 0, "a", "en", SEL_SUB_UNTESTED);
  addSub(&w, 0, "b", "pt-PT", SEL_SUB_UNTESTED);
  in.searching = 1;
  go();
  CHECK_EQ(out.index, 1);
}

static void R18_failed_download_goes_to_the_next(void) {
  setup("en", "fr", "de");
  addSub(&w, 0, "a", "fr", SEL_SUB_FAILED);
  addSub(&w, 0, "b", "fr", SEL_SUB_UNTESTED);
  go();
  CHECK_EQ(out.index, 1);
}

static void R18_damaged_main_beats_second_language_and_none(void) {
  setup("en", "fr", "de");
  addSub(&w, 0, "a", "de", SEL_SUB_SYNCED);
  addSub(&w, 0, "b", "fr", SEL_SUB_DAMAGED);
  go();
  CHECK_EQ(out.index, 1);
  w.s[0].nSubs = 1; w.subs[0][0].lang = "fr"; w.subs[0][0].check = SEL_SUB_DAMAGED;
  go();
  CHECK_EQ(out.index, 0);
  addSub(&w, 0, "c", "fr", SEL_SUB_UNTESTED);
  go();
  CHECK_EQ(out.index, 1);   // a sound one of the same language comes first
}

static void R18_nothing_found_searches_again_up_to_6_times(void) {
  setup("en", "fr", "de");
  addSub(&w, 0, "a", "it", SEL_SUB_UNTESTED);
  go();
  CHECK_EQ(out.index, -1); CHECK(out.searchAgain);
  in.searches = 5; go(); CHECK(out.searchAgain);
  in.searches = 6; go(); CHECK(!out.searchAgain);
}

static void R18_every_subtitle_failing_sync_plays_without_and_says_so(void) {
  setup("en", "fr", "de");
  addSub(&w, 0, "a", "fr", SEL_SUB_NOFIT);
  addSub(&w, 0, "b", "de", SEL_SUB_NOFIT);
  addSub(&w, 1, "a", "fr", SEL_SUB_UNTESTED);
  w.s[1].addonAudio = "en";
  go();
  CHECK_EQ(out.index, -1); CHECK(!out.allFailed);
  w.subs[1][0].check = SEL_SUB_NOFIT;
  go();
  CHECK_EQ(out.index, -1); CHECK(out.allFailed); CHECK(!out.searchAgain);
}

static void R20_original_is_main_language_gives_forced_only(void) {
  SelSub *f;
  setup("pt", "pt-PT", "en");
  w.s[0].addonAudio = "pt";
  addSub(&w, 0, "a", "pt-PT", SEL_SUB_SYNCED);
  go();
  CHECK_EQ(out.index, -1); CHECK(!out.searchAgain); CHECK(!out.unconfirmed);
  f = addSub(&w, 0, "f", "por", SEL_SUB_UNTESTED); f->embedded = 1; f->forced = 1;
  go();
  CHECK_EQ(out.index, 1);
}

static void R21_exact_beats_general_at_the_same_level(void) {
  setup("en", "pt-PT", "en");
  addSub(&w, 0, "a", "por", SEL_SUB_UNTESTED);
  addSub(&w, 0, "b", "pt-PT", SEL_SUB_UNTESTED);
  go();
  CHECK_EQ(out.index, 1);
  w.subs[0][0].check = SEL_SUB_SYNCED;   // but a better level beats exactness
  go();
  CHECK_EQ(out.index, 0);
}

static void R21_brazilian_is_no_match_for_european_and_the_reverse(void) {
  setup("en", "pt-PT", "es");
  addSub(&w, 0, "a", "pob", SEL_SUB_SYNCED);
  addSub(&w, 0, "b", "es", SEL_SUB_UNTESTED);
  go();
  CHECK_EQ(out.index, 1);
  w.c.sub1 = "pt-BR";
  go();
  CHECK_EQ(out.index, 0);
}

static void R22_a_hand_pick_does_not_stop_later_results(void) {
  setup("en", "fr", "de");
  addSub(&w, 0, "a", "fr", SEL_SUB_UNTESTED);
  addSub(&w, 0, "b", "fr", SEL_SUB_UNTESTED);
  go();
  CHECK_EQ(out.index, 0);
  w.subs[0][1].check = SEL_SUB_SYNCED;
  go();
  CHECK_EQ(out.index, 1);
}

static void R23_remembered_subtitle_and_delay_reused_without_ranking(void) {
  setup("en", "fr", "de");
  addSub(&w, 0, "a", "fr", SEL_SUB_SYNCED);
  addSub(&w, 0, "b", "de", SEL_SUB_UNTESTED);
  in.rememberedId = "b"; in.rememberedDelayMs = -1500;
  go();
  CHECK_EQ(out.index, 1); CHECK_EQ(out.delayMs, -1500); CHECK(!out.unconfirmed);
  w.subs[0][1].check = SEL_SUB_FAILED;
  go();
  CHECK_EQ(out.index, 0); CHECK_EQ(out.delayMs, 0);
}

// The app's lists: built-in tracks first, then add-on ones, matched by URL hash.
static void R12_app_lists_keep_their_places(void) {
  static Legenda add[2];
  const char *emb[1] = { "fra" };
  uint64_t failed;
  SubPick p = { .original = "en", .sub1 = "pt", .sub2 = "", .embLang = emb, .nEmb = 1,
                .add = add, .nAdd = 2, .media = "", .remembered = -1 };
  snprintf(add[0].url, sizeof add[0].url, "http://x/a.srt");
  snprintf(add[1].url, sizeof add[1].url, "http://x/b.srt");
  snprintf(add[0].idioma, sizeof add[0].idioma, "por");
  snprintf(add[1].idioma, sizeof add[1].idioma, "por");
  CHECK_EQ(subpick(&p, NULL), 1);
  failed = legsync_hash_url(add[0].url);
  p.failed = &failed; p.nFailed = 1;
  CHECK_EQ(subpick(&p, NULL), 2);
}

// A release from the field: three untagged-region Portuguese add-on subtitles, one named like the file.
static SubPick grandTour(void) {
  static Legenda add[4];
  static const char *lang[4] = { "por", "por", "por", "eng" };
  const char *release = "The.Grand.Tour.S01E01.Eurocrash.Part.One.1080p.WEB-DL.DDP5.1.H.264-NTb.mkv";
  SubPick p = { .original = "en", .sub1 = "pt-BR", .sub2 = "", .add = add, .nAdd = 4,
                .media = release, .remembered = -1 };
  for (int i = 0; i < 4; i++) {
    snprintf(add[i].url, sizeof add[i].url, "http://x/%d.srt", i);
    snprintf(add[i].idioma, sizeof add[i].idioma, "%s", lang[i]);
  }
  snprintf(add[2].arquivo, sizeof add[2].arquivo,
           "The.Grand.Tour.S01E01.Eurocrash.Part.One.1080p.WEB-DL.DDP5.1.H.264-NTb.srt");
  return p;
}

static void R10_same_file_name_is_probably_in_sync(void) {
  SubPick p = grandTour();
  CHECK_EQ(subpick(&p, NULL), 2);
  p.media = "https://rd.example/d/AbC123xYz";   // a link that names no release
  CHECK_EQ(subpick(&p, NULL), 0);
}

static void R18_failed_add_on_subtitle_gives_the_next(void) {
  SubPick p = grandTour();
  uint64_t failed = legsync_hash_url(p.add[0].url);
  p.media = "https://rd.example/d/AbC123xYz";
  p.failed = &failed; p.nFailed = 1;
  CHECK_EQ(subpick(&p, NULL), 1);
}

static void plain_before_sdh(void) {
  SelSub *sdh, *plain;
  setup("en", "pt-PT", "es");
  sdh = addSub(&w, 0, "e0", "pt-PT", SEL_SUB_UNTESTED); sdh->embedded = 1; sdh->sdh = 1;
  go();
  CHECK_EQ(out.index, 0);                    // the only one there is
  plain = addSub(&w, 0, "e1", "pt-PT", SEL_SUB_UNTESTED); plain->embedded = 1;
  go();
  CHECK_EQ(out.index, 1);
  plain->embedded = 0;                       // from an add-on and not checked: being in sync matters more
  go();
  CHECK_EQ(out.index, 0);
  plain->check = SEL_SUB_SYNCED;
  go();
  CHECK_EQ(out.index, 1);
  plain->lang = "es";                        // the second language does not beat the first
  go();
  CHECK_EQ(out.index, 0);
}

static void sdh_is_known_by_the_kind_and_by_the_file_name(void) {
  static const char *const emb[2] = { "pt-BR", "pt-BR" };
  static const int kind[2] = { LING_LEG_SDH, LING_LEG_COMUM };
  SubPick p = grandTour(), f = { .original = "en", .sub1 = "pt-BR", .sub2 = "", .embLang = emb, .embType = kind,
                                 .nEmb = 2, .media = "", .remembered = -1 };
  Legenda add[2];
  CHECK_EQ(subpick(&f, NULL), 1);
  memcpy(add, p.add, sizeof add);
  snprintf(add[0].arquivo, sizeof add[0].arquivo, "Some.Film.2020.WEB.SDH.srt");
  snprintf(add[1].arquivo, sizeof add[1].arquivo, "Some.Film.2020.WEB.srt");
  p.add = add; p.nAdd = 2; p.media = "https://rd.example/d/AbC123xYz";
  CHECK_EQ(subpick(&p, NULL), 1);
}

static void server_error_notice_is_not_a_subtitle(void) {
  const char *notice = "WEBVTT\n\nheader\n00:00:01.000 --> 02:00:00.000\n&gt;&gt;OpenSubtitles v3+ v0.0.4&lt;&lt;\nerror getting sub, Sub ID:6266441\n";
  const char *forced = "1\n00:10:01,000 --> 00:10:04,000\nMoscow, 1986\n";
  CHECK_EQ(sub_is_notice(notice, (long)strlen(notice)), 1);
  CHECK_EQ(sub_is_notice(forced, (long)strlen(forced)), 0);   // a short but real one
  forced = "1\n00:10:01,000 --> 00:10:04,000\nMISSION FAILED\n\n2\n00:11:01,000 --> 00:11:04,000\nTRY AGAIN\n";
  CHECK_EQ(sub_is_notice(forced, (long)strlen(forced)), 0);
  notice = "{\"error\":\"file not found\"}";
  CHECK_EQ(sub_is_notice(notice, (long)strlen(notice)), 1);
  CHECK_EQ(sub_is_notice(NULL, 0), 0);
}

static void found_message_shows_on_every_millisecond(void) {
  for (unsigned t = 5000; t < 5010; t++) {   // even times used to remove it at once
    LegSyncPil p;
    LegSyncVisao v;
    char text[200];
    memset(&p, 0, sizeof p); memset(&v, 0, sizeof v);
    v.fase = LEGSYNC_ACEITA; v.autoFase = 2;
    p.estado = LEGSYNC_PIL_PROCURANDO; p.rastreia = 1; p.desde = 1;
    CHECK_EQ(legsync_pil_passo(&p, &v, t, text, sizeof text) & LEGSYNC_PIL_ZERAR, 0);
    CHECK_EQ(p.estado, LEGSYNC_PIL_APLICADA);
  }
}

static void found_message_waits_until_it_can_be_seen(void) {
  LegSyncPil p;
  LegSyncVisao v;
  char text[200];
  memset(&p, 0, sizeof p); memset(&v, 0, sizeof v);
  v.fase = LEGSYNC_ACEITA; v.autoFase = 2;
  p.estado = LEGSYNC_PIL_PROCURANDO; p.rastreia = 1; p.desde = 1;
  // ten seconds behind the opening screen
  for (unsigned t = 1000; t < 11000; t += 100) {
    legsync_pil_hold(&p, 0, t);
    CHECK_EQ(legsync_pil_passo(&p, &v, t, text, sizeof text) & LEGSYNC_PIL_ZERAR, 0);
  }
  CHECK_EQ(p.estado, LEGSYNC_PIL_APLICADA);
  // on screen: it stays its full time from here, then goes
  legsync_pil_hold(&p, 1, 11000);
  CHECK_EQ(legsync_pil_passo(&p, &v, 13000, text, sizeof text) & LEGSYNC_PIL_ZERAR, 0);
  legsync_pil_hold(&p, 1, 15000);
  CHECK_EQ(legsync_pil_passo(&p, &v, 15000, text, sizeof text) & LEGSYNC_PIL_ZERAR, LEGSYNC_PIL_ZERAR);
}

int main(void) {
  RUN(found_message_shows_on_every_millisecond);
  RUN(found_message_waits_until_it_can_be_seen);
  RUN(server_error_notice_is_not_a_subtitle);
  RUN(R12_app_lists_keep_their_places);
  RUN(R10_same_file_name_is_probably_in_sync);
  RUN(plain_before_sdh);
  RUN(sdh_is_known_by_the_kind_and_by_the_file_name);
  RUN(R18_failed_add_on_subtitle_gives_the_next);
  RUN(R10_levels_go_confirmed_probably_untested_main_before_second);
  RUN(R10_full_built_in_track_counts_as_confirmed);
  RUN(R10_probably_same_length_as_a_confirmed_stream);
  RUN(R11_subtitle_that_did_not_fit_is_discarded);
  RUN(R12_tie_built_in_first_then_add_on_order);
  RUN(R12_signs_only_is_not_a_full_subtitle);
  RUN(R16_unconfirmed_notice_when_nothing_reaches_1_to_4);
  RUN(R17_best_guess_is_shown_at_once);
  RUN(R18_failed_download_goes_to_the_next);
  RUN(R18_damaged_main_beats_second_language_and_none);
  RUN(R18_nothing_found_searches_again_up_to_6_times);
  RUN(R18_every_subtitle_failing_sync_plays_without_and_says_so);
  RUN(R20_original_is_main_language_gives_forced_only);
  RUN(R21_exact_beats_general_at_the_same_level);
  RUN(R21_brazilian_is_no_match_for_european_and_the_reverse);
  RUN(R22_a_hand_pick_does_not_stop_later_results);
  RUN(R23_remembered_subtitle_and_delay_reused_without_ranking);
  return T_END("subtitle");
}
