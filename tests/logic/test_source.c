#include "world.h"
#include "sourcepick.h"
#include "inicio.h"
#undef main   // streams.h pulls SDL, which renames it

static World w;
static SelSourceIn in;
static SelSourceOut out;

static void setup(int n) {
  world(&w, n, "en", "pt-PT", "fr");
  memset(&in, 0, sizeof in);
  in.current = in.picked = in.preferred = in.remembered = -1;
  in.runtimeSec = 6000;
}
static void go(void) { in.c = w.c; sel_source(&in, &out); }
static int checks(int i) { int k; for (k = 0; k < out.nCheck; k++) if (out.check[k] == i) return 1; return 0; }

// The player's watchdog asks "how long ago?" in the same millisecond it started.
static void R3_a_stream_just_started_is_not_overdue(void) {
  unsigned t;
  for (t = 1000; t < 1002; t++) CHECK_EQ(t - inicio_carimbo(t), 0);   // even and odd ticks
}

// A debrid link can take longer to answer the probe than to play.
static void R3_probe_silence_does_not_drop_the_playing_stream(void) {
  setup(3);
  in.current = 0; w.s[0].link = SEL_LINK_NO_ANSWER; w.s[1].link = SEL_LINK_NO_ANSWER;
  go();
  CHECK(out.action != SEL_PLAY); CHECK(out.action != SEL_GIVE_UP);
  w.s[0].link = SEL_LINK_BROKEN;   // the player's verdict: move on, past the silent one
  go();
  CHECK_EQ(out.action, SEL_PLAY); CHECK_EQ(out.index, 2);
}

static void R1_skips_notices_uncached_torrent_and_filtered(void) {
  setup(5);
  w.s[0].notice = 1; w.s[1].uncached = 1; w.s[2].torrentOnly = 1; w.s[3].filtered = 1;
  go();
  CHECK_EQ(out.action, SEL_PLAY); CHECK_EQ(out.index, 4);
}

static void R2_plays_first_stream_while_checking_it(void) {
  setup(3);
  go();
  CHECK_EQ(out.action, SEL_PLAY); CHECK_EQ(out.index, 0);
  CHECK(checks(0));
}

static void R2_plays_first_even_if_it_lacks_original_and_others_unknown(void) {
  setup(3);
  w.s[1].addonAudio = w.s[2].addonAudio = "";
  w.s[0].addonAudio = "it";
  go();
  CHECK_EQ(out.action, SEL_PLAY); CHECK_EQ(out.index, 0);
}

static void R3_broken_link_moves_to_next_at_once(void) {
  setup(3);
  in.current = 0; w.s[0].link = SEL_LINK_BROKEN;
  go();
  CHECK_EQ(out.action, SEL_PLAY); CHECK_EQ(out.index, 1);
}

static void R3_partial_video_under_a_third_of_runtime_moves_on(void) {
  setup(3);
  in.current = 0; w.s[0].durationMs = 1999000;
  go();
  CHECK_EQ(out.action, SEL_PLAY); CHECK_EQ(out.index, 1);
  setup(3);
  in.current = 0; w.s[0].durationMs = 2000000;
  go();
  CHECK_EQ(out.action, SEL_KEEP);
}

static void R3_link_that_had_played_is_retried_once(void) {
  setup(3);
  in.current = 0; w.s[0].link = SEL_LINK_BROKEN; w.s[0].played = 1;
  go();
  CHECK_EQ(out.action, SEL_RETRY); CHECK_EQ(out.index, 0);
  w.s[0].retried = 1;
  go();
  CHECK_EQ(out.action, SEL_PLAY); CHECK_EQ(out.index, 1);
}

// #78: the running time arrived after the wrong file had started.
static void R3_a_short_file_that_had_played_is_not_retried(void) {
  setup(3);
  in.current = 0; w.s[0].durationMs = 1541000; w.s[0].played = 1;
  go();
  CHECK_EQ(out.action, SEL_PLAY); CHECK_EQ(out.index, 1);
}

static void R4_gives_up_after_6_broken_links(void) {
  int i;
  setup(8);
  for (i = 0; i < 5; i++) w.s[i].link = SEL_LINK_BROKEN;
  in.current = 4;
  go();
  CHECK_EQ(out.action, SEL_PLAY); CHECK_EQ(out.index, 5);
  w.s[5].link = SEL_LINK_BROKEN; in.current = 5;
  go();
  CHECK_EQ(out.action, SEL_GIVE_UP);
}

static void R5_hand_pick_starts_there_and_only_goes_down(void) {
  setup(6);
  in.picked = 2;
  checkedSub(&w, 0, "pt-PT", SEL_SUB_SYNCED);
  go();
  CHECK_EQ(out.action, SEL_PLAY); CHECK_EQ(out.index, 2);
  CHECK(!checks(0) && !checks(1));
  in.current = 2; checkedSub(&w, 2, "pt-PT", SEL_SUB_UNTESTED);
  in.elapsedMs = 200000;
  go();
  CHECK_EQ(out.action, SEL_KEEP);
  w.s[2].link = SEL_LINK_BROKEN;
  go();
  CHECK_EQ(out.action, SEL_PLAY); CHECK_EQ(out.index, 3);
}

static void R6_addon_audio_language_wins_over_file_tracks(void) {
  setup(2);
  w.s[0].addonAudio = "it"; w.s[0].fileAudio = "en";
  w.s[1].addonAudio = "";   w.s[1].fileAudio = "it,eng";
  in.c = w.c;
  CHECK_EQ(sel_stream_audio(&in.c, 0), 0);
  CHECK_EQ(sel_stream_audio(&in.c, 1), 1);
  w.s[1].fileAudio = NULL;
  CHECK_EQ(sel_stream_audio(&in.c, 1), -1);
}

static void R8_unknown_original_skips_audio_rule_and_says_so(void) {
  setup(3);
  w.c.originalLang = "";
  w.s[0].addonAudio = "it";
  go();
  CHECK_EQ(out.action, SEL_PLAY); CHECK_EQ(out.index, 0); CHECK(out.originalUnknown);
  in.current = 0;
  checkedSub(&w, 0, "pt-PT", SEL_SUB_UNTESTED);
  checkedSub(&w, 1, "pt-PT", SEL_SUB_SYNCED);
  checkedSub(&w, 2, "pt-PT", SEL_SUB_UNTESTED);
  go();
  CHECK_EQ(out.action, SEL_SWITCH); CHECK_EQ(out.index, 1);
}

static void R9_stops_when_no_stream_has_original_audio(void) {
  setup(3);
  w.s[0].addonAudio = w.s[1].addonAudio = w.s[2].addonAudio = "it";
  go();
  CHECK_EQ(out.action, SEL_NO_ORIGINAL);
  in.current = 0;
  go();
  CHECK_EQ(out.action, SEL_NO_ORIGINAL);
}

static void R9_only_counts_from_the_starting_stream_down(void) {
  setup(3);
  w.s[1].addonAudio = w.s[2].addonAudio = "it";
  in.picked = 1;
  go();
  CHECK_EQ(out.action, SEL_NO_ORIGINAL);
}

static void R9_waits_while_some_audio_is_unknown(void) {
  setup(3);
  w.s[0].addonAudio = w.s[1].addonAudio = "it";
  w.s[2].addonAudio = "";
  in.current = 0;
  go();
  CHECK_EQ(out.action, SEL_KEEP);
  CHECK(checks(2));
}

static void R12_streams_tie_goes_to_add_on_order(void) {
  int i;
  setup(4);
  in.current = 0;
  checkedSub(&w, 0, "pt-PT", SEL_SUB_UNTESTED);
  for (i = 1; i < 4; i++) checkedSub(&w, i, "pt-PT", i == 1 ? SEL_SUB_UNTESTED : SEL_SUB_SYNCED);
  go();
  CHECK_EQ(out.action, SEL_SWITCH); CHECK_EQ(out.index, 2);
}

static void R13_checks_playing_stream_plus_next_3_with_original(void) {
  setup(8);
  w.s[1].addonAudio = "it";
  in.current = 0;
  go();
  CHECK_EQ(out.nCheck, 4);
  CHECK(checks(0) && checks(2) && checks(3) && checks(4));
}

static void R13_checks_3_more_while_best_is_level_5_6_or_none(void) {
  int i;
  setup(10);
  in.current = 0;
  checkedSub(&w, 0, "pt-PT", SEL_SUB_UNTESTED);
  checkedSub(&w, 1, "fr", SEL_SUB_UNTESTED);
  checkedSub(&w, 2, "pt-PT", SEL_SUB_UNTESTED);
  checkedSub(&w, 3, "de", SEL_SUB_UNTESTED);
  go();
  CHECK_EQ(out.action, SEL_KEEP);
  CHECK(checks(4) && checks(5) && checks(6) && !checks(7));
  for (i = 4; i < 10; i++) checkedSub(&w, i, "pt-PT", SEL_SUB_UNTESTED);
  go();
  CHECK_EQ(out.nCheck, 0); CHECK_EQ(out.searching, 0);
}

static void R13_stops_searching_at_level_4_or_better(void) {
  int i;
  setup(8);
  in.current = 0;
  for (i = 0; i < 4; i++) checkedSub(&w, i, "pt-PT", SEL_SUB_UNTESTED);
  checkedSub(&w, 0, "pt-PT", SEL_SUB_SYNCED);
  go();
  CHECK_EQ(out.action, SEL_KEEP); CHECK_EQ(out.nCheck, 0); CHECK_EQ(out.searching, 0);
}

static void R14_switches_only_to_a_strictly_better_level_1_to_4(void) {
  int i;
  setup(4);
  in.current = 0;
  for (i = 0; i < 4; i++) checkedSub(&w, i, "pt-PT", SEL_SUB_UNTESTED);
  go();
  CHECK_EQ(out.action, SEL_KEEP);   // only level 5 around: same level, and not 1-4
  w.subs[0][0].lang = "fr";         // playing: level 6; a level 5 is better but not guaranteed
  go();
  CHECK_EQ(out.action, SEL_KEEP);
  w.subs[3][0].check = SEL_SUB_SYNCED;
  go();
  CHECK_EQ(out.action, SEL_SWITCH); CHECK_EQ(out.index, 3); CHECK_EQ(out.level, SEL_L_MAIN_SYNCED);
}

static void R14_only_one_switch(void) {
  setup(4);
  in.current = 0; in.switched = 1;
  checkedSub(&w, 0, "pt-PT", SEL_SUB_UNTESTED);
  checkedSub(&w, 1, "pt-PT", SEL_SUB_SYNCED);
  go();
  CHECK_EQ(out.action, SEL_KEEP);
}

static void R14_without_original_switches_to_best_that_has_it(void) {
  setup(3);
  in.current = 0;
  w.s[0].addonAudio = "it";
  checkedSub(&w, 0, "pt-PT", SEL_SUB_SYNCED);
  checkedSub(&w, 1, "fr", SEL_SUB_UNTESTED);
  checkedSub(&w, 2, "pt-PT", SEL_SUB_UNTESTED);
  go();
  CHECK_EQ(out.action, SEL_SWITCH); CHECK_EQ(out.index, 2);
}

// #78, the Stratos case: a wrong film was kept for 17 s after the right one was confirmed.
static void R14_wrong_audio_leaves_for_the_first_confirmed_stream(void) {
  setup(5);
  in.current = 1; in.elapsedMs = 8500;
  w.s[0].filtered = 1;
  w.s[1].addonAudio = "ja,en"; w.c.originalLang = "el";
  w.s[2].addonAudio = "ru,el"; w.s[3].addonAudio = w.s[4].addonAudio = "";
  checkedSub(&w, 1, "fr", SEL_SUB_NOFIT);
  checkedSub(&w, 2, "fr", SEL_SUB_SYNCED);   // the second language: level 2
  go();
  CHECK_EQ(out.action, SEL_SWITCH); CHECK_EQ(out.index, 2);
  w.s[0].filtered = 0; w.s[0].addonAudio = "";   // one before it is still being checked: wait
  go();
  CHECK_EQ(out.action, SEL_KEEP); CHECK(checks(0));
  w.s[0].filtered = 1; w.subs[2][0].check = SEL_SUB_UNTESTED;   // not confirmed: wait
  go();
  CHECK_EQ(out.action, SEL_KEEP);
}

static void R15_waits_for_checks_before_the_limit(void) {
  setup(4);
  in.current = 0;
  checkedSub(&w, 0, "pt-PT", SEL_SUB_UNTESTED);
  checkedSub(&w, 2, "fr", SEL_SUB_SYNCED);   // level 2; a level 1 may still come
  in.elapsedMs = SEL_LIMIT_MS - 1000;
  go();
  CHECK_EQ(out.action, SEL_KEEP);
  CHECK(checks(1) && checks(3));
}

static void R15_at_the_limit_switches_to_the_best_found(void) {
  setup(4);
  in.current = 0;
  checkedSub(&w, 0, "pt-PT", SEL_SUB_UNTESTED);
  checkedSub(&w, 2, "fr", SEL_SUB_SYNCED);
  in.elapsedMs = SEL_LIMIT_MS;
  go();
  CHECK_EQ(out.action, SEL_SWITCH); CHECK_EQ(out.index, 2);
}

static void R15_allows_another_limit_while_no_original_found(void) {
  setup(3);
  in.current = 0;
  w.s[0].addonAudio = "it";
  w.s[1].addonAudio = w.s[2].addonAudio = "";
  in.elapsedMs = SEL_LIMIT_MS + 1000;
  go();
  CHECK_EQ(out.action, SEL_KEEP); CHECK_EQ(out.deadlineMs, 2 * SEL_LIMIT_MS);
  CHECK(out.nCheck > 0);
}

static void R19_switches_again_when_level_cannot_be_delivered(void) {
  setup(3);
  in.current = 1; in.switched = 1; in.chosenLevel = SEL_L_MAIN_SYNCED; in.elapsedMs = 500000;
  checkedSub(&w, 0, "pt-PT", SEL_SUB_UNTESTED);
  checkedSub(&w, 1, "pt-PT", SEL_SUB_NOFIT);
  checkedSub(&w, 2, "pt-PT", SEL_SUB_SYNCED);
  go();
  CHECK_EQ(out.action, SEL_SWITCH); CHECK_EQ(out.index, 2); CHECK(out.regain);
}

static void R20_original_is_main_language_takes_list_order(void) {
  setup(4);
  w.c.originalLang = "pt"; w.c.sub1 = "pt-BR"; w.c.sub2 = "en";
  w.s[0].addonAudio = "en"; w.s[1].addonAudio = "pt"; w.s[2].addonAudio = "pt"; w.s[3].addonAudio = "pt";
  checkedSub(&w, 2, "pt-BR", SEL_SUB_SYNCED);
  in.current = 0;
  go();
  CHECK_EQ(out.action, SEL_SWITCH); CHECK_EQ(out.index, 1);
  in.current = 1; in.switched = 1;
  go();
  CHECK_EQ(out.action, SEL_KEEP); CHECK_EQ(out.nCheck, 0);
}

static void R23_remembered_stream_is_reused_without_ranking(void) {
  setup(5);
  in.remembered = 3;
  w.s[3].addonAudio = "it";
  go();
  CHECK_EQ(out.action, SEL_PLAY); CHECK_EQ(out.index, 3);
  in.current = 3;
  checkedSub(&w, 0, "pt-PT", SEL_SUB_SYNCED);
  go();
  CHECK_EQ(out.action, SEL_KEEP); CHECK_EQ(out.searching, 0);
}

static void R23_remembered_broken_stream_is_ranked_again(void) {
  setup(5);
  in.remembered = 3; w.s[3].link = SEL_LINK_BROKEN;
  go();
  CHECK_EQ(out.action, SEL_PLAY); CHECK_EQ(out.index, 0);
}

static void R24_next_episode_starts_with_same_addon_and_group(void) {
  setup(6);
  in.preferred = 4;
  go();
  CHECK_EQ(out.action, SEL_PLAY); CHECK_EQ(out.index, 4);
  in.current = 4;
  checkedSub(&w, 4, "pt-PT", SEL_SUB_UNTESTED);
  checkedSub(&w, 0, "pt-PT", SEL_SUB_SYNCED);
  go();
  CHECK_EQ(out.action, SEL_SWITCH); CHECK_EQ(out.index, 0);
}

static void R5_hand_pick_beats_memory_and_next_episode(void) {
  setup(6);
  in.picked = 2; in.remembered = 4; in.preferred = 5;
  go();
  CHECK_EQ(out.action, SEL_PLAY); CHECK_EQ(out.index, 2);
}

static void R6_addon_language_names_are_understood(void) {
  setup(3);
  w.c.originalLang = "pt";
  w.s[0].addonAudio = "English, Portuguese (Brazil)";
  w.s[1].addonAudio = "English";
  w.s[2].addonAudio = "Multi";
  in.c = w.c;
  CHECK_EQ(sel_stream_audio(&in.c, 0), 1);
  CHECK_EQ(sel_stream_audio(&in.c, 1), 0);
  CHECK_EQ(sel_stream_audio(&in.c, 2), 1);
}

// The app's stream as the selector sees it.
static void R1_app_stream_flags_reach_the_selector(void) {
  static Stream s;
  SelStream t;
  snprintf(s.url, sizeof s.url, "http://x/f.mkv");
  snprintf(s.audioIdiomas, sizeof s.audioIdiomas, "en,pt");
  s.filtroLido = 1;
  sourcepick_map(&s, &t);
  CHECK(!t.notice && !t.uncached && !t.torrentOnly && !t.filtered);
  CHECK(!strcmp(t.addonAudio, "en,pt"));
  s.naoVideo = 1; s.foraCache = 1; s.urlP2P = 1;
  sourcepick_map(&s, &t);
  CHECK(t.notice && t.uncached && t.torrentOnly);
}

static void R5_hand_pick_of_a_hidden_stream_is_not_stopped(void) {
  setup(2);
  w.s[0].uncached = 1;
  w.s[1].filtered = 1;
  w.s[0].addonAudio = "en";
  in.picked = 0;
  in.current = 0;
  go();
  CHECK(out.action != SEL_NO_ORIGINAL);
}

// A hand-picked stream that works is never switched, even for a synced
// subtitle elsewhere; only it is checked, so its own subtitles are searched.
static void R5_hand_pick_is_kept_while_it_works(void) {
  setup(4);
  in.picked = 1; in.current = 1;
  checkedSub(&w, 1, "fr", SEL_SUB_UNTESTED);
  checkedSub(&w, 2, "pt-PT", SEL_SUB_SYNCED);
  in.elapsedMs = 200000;
  go();
  CHECK_EQ(out.action, SEL_KEEP);
  CHECK(!checks(2) && !checks(3));
}

// A hand-picked subtitle keeps whatever stream plays, and nothing else is checked.
static void R5_hand_picked_subtitle_keeps_the_stream(void) {
  setup(4);
  in.current = 0; in.subPicked = 1;
  checkedSub(&w, 0, "fr", SEL_SUB_UNTESTED);
  checkedSub(&w, 1, "pt-PT", SEL_SUB_SYNCED);
  in.elapsedMs = 200000;
  go();
  CHECK_EQ(out.action, SEL_KEEP);
  CHECK_EQ(out.nCheck, 0);
}

// ---- R25: OK held, the person wants another stream
static void ask(int current) { in.current = current; in.askedNext = 1; go(); in.askedNext = 0; }

static void R25_goes_to_the_next_one_and_round_the_list(void) {
  setup(3);
  ask(0);
  CHECK_EQ(out.action, SEL_PLAY); CHECK_EQ(out.index, 1);
  ask(2);
  CHECK_EQ(out.action, SEL_PLAY); CHECK_EQ(out.index, 0);
  w.s[1].link = SEL_LINK_BROKEN; w.s[2].notice = 1;
  ask(0);
  CHECK_EQ(out.action, SEL_KEEP);   // nothing else to play
  setup(1);
  ask(0);
  CHECK_EQ(out.action, SEL_KEEP);
}

static void R25_tries_the_silent_ones_after_the_others(void) {
  setup(4);
  w.s[1].link = SEL_LINK_NO_ANSWER; w.s[2].left = 1; w.s[3].link = SEL_LINK_NO_ANSWER;
  ask(0);
  CHECK_EQ(out.index, 1);
  w.s[1].link = SEL_LINK_BROKEN;
  ask(0);
  CHECK_EQ(out.index, 3);   // still before the one that was left
  w.s[3].link = SEL_LINK_BROKEN;
  ask(0);
  CHECK_EQ(out.action, SEL_PLAY); CHECK_EQ(out.index, 2);
}

static void R25_prefers_the_one_already_found_with_a_fitting_subtitle(void) {
  setup(5);
  checkedSub(&w, 0, "pt-PT", SEL_SUB_SYNCED);
  checkedSub(&w, 1, "pt-PT", SEL_SUB_NOFIT);
  checkedSub(&w, 2, "fr", SEL_SUB_SYNCED);
  checkedSub(&w, 3, "pt-PT", SEL_SUB_SYNCED);
  ask(0);
  CHECK_EQ(out.index, 3);
}

static void R25_original_audio_first(void) {
  setup(3);
  w.s[1].addonAudio = "it";
  ask(0);
  CHECK_EQ(out.index, 2);
  w.s[2].link = SEL_LINK_BROKEN;
  ask(0);
  CHECK_EQ(out.action, SEL_PLAY); CHECK_EQ(out.index, 1);
}

static void R25_hand_pick_and_memory_do_not_hold_it_back(void) {
  setup(3);
  in.picked = 2; in.remembered = 2; in.subPicked = 1;
  ask(2);
  CHECK_EQ(out.action, SEL_PLAY); CHECK_EQ(out.index, 0);
}

static void R25_the_stream_left_is_not_chosen_again(void) {
  setup(4);
  w.s[0].left = 1; checkedSub(&w, 0, "pt-PT", SEL_SUB_SYNCED);
  in.remembered = 0;
  go();   // the title is opened again
  CHECK_EQ(out.action, SEL_PLAY); CHECK_EQ(out.index, 1);
  in.current = 1; in.elapsedMs = 200000;
  go();   // a better level is no reason to go back
  CHECK(out.action != SEL_SWITCH || out.index != 0);
  w.s[1].link = SEL_LINK_BROKEN;
  go();
  CHECK_EQ(out.action, SEL_PLAY); CHECK_EQ(out.index, 2);
  w.s[2].link = w.s[3].link = SEL_LINK_BROKEN; in.current = 3;
  go();   // everything else is dead: better than nothing
  CHECK_EQ(out.action, SEL_PLAY); CHECK_EQ(out.index, 0);
}

static void R25_streams_left_do_not_count_as_broken(void) {
  int i;
  setup(9);
  for (i = 0; i < 7; i++) { w.s[i].left = 1; w.s[i].link = SEL_LINK_BROKEN; }
  in.current = 7; w.s[7].link = SEL_LINK_BROKEN;
  go();
  CHECK_EQ(out.action, SEL_PLAY); CHECK_EQ(out.index, 8);
}

// ---- R26: a file that belongs to another title
static int film(const char *file, const char *name, int year) {
  TitleWanted t = { name, year, 0, 0 };
  return othertitle_is(file, &t);
}
static int episode(const char *file, int s, int e) {
  TitleWanted t = { "Show", 2020, s, e };
  return othertitle_is(file, &t);
}

static void R26_another_film_by_its_year(void) {
  CHECK(film("Stratosphere.2014.1080p.WEB-DL.x264.mkv", "Stratos", 2024));
  CHECK(film("Pack/Some Film (1998) [1080p].mkv", "Some Film", 2015));
  CHECK(!film("Stratos.2024.1080p.WEB-DL.x264.mkv", "Stratos", 2024));
  CHECK(!film("Stratos.2025.1080p.WEB-DL.mkv", "Stratos", 2024));        // released a year apart
  CHECK(!film("Le.Fabuleux.Destin.2001.1080p.mkv", "O Fabuloso Destino", 2001));   // another name is no evidence
  CHECK(!film("Stratos.1080p.WEB-DL.mkv", "Stratos", 2024));             // no year
  CHECK(!film("Some.Film.1080p.2160x1080.2019.mkv", "Some Film", 2005)); // after the quality words
  CHECK(!film("", "Some Film", 2005));
  CHECK(!film("Some.Film.1999.mkv", "Some Film", 0));                    // the film's year is not known
}

static void R26_numbers_that_are_not_the_release_year(void) {
  CHECK(!film("Blade.Runner.2049.2017.2160p.mkv", "Blade Runner 2049", 2017));
  CHECK(!film("Blade.Runner.2049.1080p.mkv", "Blade Runner 2049", 2017));
  CHECK(!film("1917.1080p.BluRay.mkv", "1917", 2019));
  CHECK(!film("2012.2009.1080p.mkv", "2012", 2009));
  CHECK(!film("Alien.1979.Remastered.2019.2160p.mkv", "Alien", 1979));
  CHECK(!film("Alien.Remastered.2019.2160p.mkv", "Alien", 1979));
  CHECK(!film("Alien.Collection.1979-1997.1080p.mkv", "Aliens", 1986));
  CHECK(film("Blade.Runner.2049.2017.2160p.mkv", "Blade Runner", 1982));
}

static void R26_another_episode_of_the_season(void) {
  CHECK(episode("Show.S01E02.1080p.mkv", 1, 3));
  CHECK(episode("Show 1x02 720p.mkv", 1, 3));
  CHECK(!episode("Show.S01E03.1080p.mkv", 1, 3));
  CHECK(!episode("show.s01e003.1080p.mkv", 1, 3));
  CHECK(!episode("Show.S02E03.1080p.mkv", 1, 15));        // seasons are numbered differently
  CHECK(!episode("Show.S01E02E03.1080p.mkv", 1, 3));
  CHECK(!episode("Show.S01E02-E03.1080p.mkv", 1, 3));
  CHECK(!episode("Show.S01E02-03.1080p.mkv", 1, 3));
  CHECK(!episode("Show.1280x720.x264.mkv", 1, 3));
  CHECK(!episode("Show - 05.mkv", 1, 3));
}

static void R26_another_title_is_the_last_resort(void) {
  setup(3);
  w.s[0].otherTitle = 1;
  in.remembered = 0;
  go();
  CHECK_EQ(out.action, SEL_PLAY); CHECK_EQ(out.index, 1);
  ask(2);
  CHECK_EQ(out.index, 1);
  setup(2);
  w.s[0].otherTitle = w.s[1].otherTitle = 1;
  go();   // nothing else: the rule may be wrong
  CHECK_EQ(out.action, SEL_PLAY); CHECK_EQ(out.index, 0);
  setup(3);
  w.s[0].otherTitle = 1; in.picked = 0; in.current = 0; in.elapsedMs = 200000;
  checkedSub(&w, 1, "pt-PT", SEL_SUB_SYNCED);
  go();   // picked by hand
  CHECK_EQ(out.action, SEL_KEEP);
}

// The marks through the app's side: kept under the title, dropped by a hand pick.
static void R25_R26_marks_belong_to_the_title(void) {
  static Stream s[3];
  TitleWanted want = { "Some Film", 2015, 0, 0 };
  memset(s, 0, sizeof s);
  for (int i = 0; i < 3; i++) {
    snprintf(s[i].provedor, sizeof s[i].provedor, "AddOn");
    snprintf(s[i].url, sizeof s[i].url, "http://127.0.0.1/%d.mkv", i);
    snprintf(s[i].arquivo, sizeof s[i].arquivo, "Some.Film.%d.1080p.GRP%d.mkv", i == 0 ? 1998 : 2015, i);
    s[i].altura = 1080;
  }
  stream_definir_lista(s, 3);
  sourcepick_about("tt1", &want); sourcepick_begin(-1, -1);
  sourcepick_decide(-1, 0, &out);
  CHECK_EQ(out.action, SEL_PLAY); CHECK_EQ(out.index, 1);
  sourcepick_next(1, 0, &out);
  CHECK_EQ(out.index, 2);
  sourcepick_left(1);
  sourcepick_begin(-1, -1); sourcepick_decide(-1, 0, &out);
  CHECK_EQ(out.index, 2);
  sourcepick_about("tt2", &want); sourcepick_begin(-1, -1); sourcepick_decide(-1, 0, &out);
  CHECK_EQ(out.index, 1);
  sourcepick_about("tt1", &want); sourcepick_begin(-1, -1); sourcepick_manual(1);
  sourcepick_begin(-1, -1); sourcepick_decide(-1, 0, &out);
  CHECK_EQ(out.index, 1);
  sourcepick_begin(0, -1); sourcepick_trust(0); sourcepick_decide(-1, 0, &out);
  CHECK_EQ(out.index, 0);
}

int main(void) {
  RUN(R26_another_film_by_its_year);
  RUN(R26_numbers_that_are_not_the_release_year);
  RUN(R26_another_episode_of_the_season);
  RUN(R26_another_title_is_the_last_resort);
  RUN(R25_R26_marks_belong_to_the_title);
  RUN(R25_goes_to_the_next_one_and_round_the_list);
  RUN(R25_tries_the_silent_ones_after_the_others);
  RUN(R25_prefers_the_one_already_found_with_a_fitting_subtitle);
  RUN(R25_original_audio_first);
  RUN(R25_hand_pick_and_memory_do_not_hold_it_back);
  RUN(R25_the_stream_left_is_not_chosen_again);
  RUN(R25_streams_left_do_not_count_as_broken);
  RUN(R5_hand_pick_is_kept_while_it_works);
  RUN(R5_hand_picked_subtitle_keeps_the_stream);
  RUN(R5_hand_pick_of_a_hidden_stream_is_not_stopped);
  RUN(R1_app_stream_flags_reach_the_selector);
  RUN(R1_skips_notices_uncached_torrent_and_filtered);
  RUN(R2_plays_first_stream_while_checking_it);
  RUN(R2_plays_first_even_if_it_lacks_original_and_others_unknown);
  RUN(R3_broken_link_moves_to_next_at_once);
  RUN(R3_partial_video_under_a_third_of_runtime_moves_on);
  RUN(R3_link_that_had_played_is_retried_once);
  RUN(R3_a_short_file_that_had_played_is_not_retried);
  RUN(R4_gives_up_after_6_broken_links);
  RUN(R5_hand_pick_starts_there_and_only_goes_down);
  RUN(R5_hand_pick_beats_memory_and_next_episode);
  RUN(R6_addon_language_names_are_understood);
  RUN(R6_addon_audio_language_wins_over_file_tracks);
  RUN(R8_unknown_original_skips_audio_rule_and_says_so);
  RUN(R9_stops_when_no_stream_has_original_audio);
  RUN(R9_only_counts_from_the_starting_stream_down);
  RUN(R9_waits_while_some_audio_is_unknown);
  RUN(R12_streams_tie_goes_to_add_on_order);
  RUN(R13_checks_playing_stream_plus_next_3_with_original);
  RUN(R13_checks_3_more_while_best_is_level_5_6_or_none);
  RUN(R13_stops_searching_at_level_4_or_better);
  RUN(R14_switches_only_to_a_strictly_better_level_1_to_4);
  RUN(R14_only_one_switch);
  RUN(R14_without_original_switches_to_best_that_has_it);
  RUN(R14_wrong_audio_leaves_for_the_first_confirmed_stream);
  RUN(R15_waits_for_checks_before_the_limit);
  RUN(R15_at_the_limit_switches_to_the_best_found);
  RUN(R15_allows_another_limit_while_no_original_found);
  RUN(R3_a_stream_just_started_is_not_overdue);
  RUN(R3_probe_silence_does_not_drop_the_playing_stream);
  RUN(R19_switches_again_when_level_cannot_be_delivered);
  RUN(R20_original_is_main_language_takes_list_order);
  RUN(R23_remembered_stream_is_reused_without_ranking);
  RUN(R23_remembered_broken_stream_is_ranked_again);
  RUN(R24_next_episode_starts_with_same_addon_and_group);
  return T_END("source");
}
