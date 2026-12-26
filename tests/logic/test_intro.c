#include "t.h"
#include "intro.h"
#include <stdlib.h>
#include <time.h>
#include <SDL2/SDL.h>
#undef main

static const char *mainReply, *backupReply;
static int asked;
static int fetch(const char *url, char **body, int *status) {
  const char *r = strstr(url, "api.introdb.app") ? backupReply : strstr(url, "theintrodb") ? mainReply : NULL;
  *body = r ? strdup(r) : NULL;
  *status = r ? 200 : 404;
  if (strstr(url, "api.introdb.app")) asked++;
  return *status;
}

#define BACKUP(id, seg) "{\"imdb_id\":\"" id "\",\"media_type\":\"tv\",\"is_movie\":false," \
  "\"season\":2,\"episode\":1," seg "}"

// Opens an episode with these replies and says whether the skip button shows at `pos`.
static int button(const char *id, const char *main, const char *backup, double pos) {
  double end; int type, i, shown = 0;
  mainReply = main; backupReply = backup;
  asked = 0;
  intro_pedir(id, 2, 1);
  intro_definir_duracao(3600, 0);
  for (i = 0; i < 40 && !shown; i++) { SDL_Delay(10); shown = intro_ativo(pos, &end, &type); }
  CHECK(asked > 0);   // the second source was really consulted
  return shown;
}

// Paradise S2E1: only one source had an intro, and it was wrong.
static void one_source_alone_shows_no_button(void) {
  CHECK(!button("tt0000001", "{\"credits\":[{\"start_ms\":3496167,\"end_ms\":null}]}",
                BACKUP("tt0000001", "\"intro\":{\"start_sec\":20,\"end_sec\":59}"), 30));
  CHECK(!button("tt0000002", "{\"intro\":[{\"start_ms\":20000,\"end_ms\":59000}]}", NULL, 30));
  CHECK(intro_creditos_seg() == 0);
}
static void sources_that_disagree_show_no_button(void) {
  CHECK(!button("tt0000003", "{\"intro\":[{\"start_ms\":20000,\"end_ms\":59000}]}",
                BACKUP("tt0000003", "\"intro\":{\"start_sec\":40,\"end_sec\":79}"), 45));
}
static void two_sources_that_agree_show_it(void) {
  CHECK(button("tt0000004", "{\"intro\":[{\"start_ms\":20000,\"end_ms\":59000}]}",
               BACKUP("tt0000004", "\"intro\":{\"start_sec\":22,\"end_sec\":61}"), 30));
}
static void chapters_in_the_file_show_it(void) {
  IntroTrecho cap = { 20, 59, INTRO_ABERTURA, 0 };
  double end; int type;
  CHECK(!button("tt0000005", NULL, BACKUP("tt0000005", "\"intro\":{\"start_sec\":300,\"end_sec\":340}"), 30));
  intro_definir_capitulos(&cap, 1);
  CHECK(intro_ativo(30, &end, &type));
}
static void aniskip_needs_a_length_to_compare(void) {
  const char *j = "{\"results\":[{\"interval\":{\"startTime\":10,\"endTime\":100},\"skipType\":\"op\",\"episodeLength\":1440}]}";
  IntroTrecho v[4];
  CHECK_EQ(intro_extrair_aniskip(j, 1440, v, 4), 1); CHECK_EQ(v[0].unsure, 0);
  CHECK_EQ(intro_extrair_aniskip(j, 0, v, 4), 1); CHECK_EQ(v[0].unsure, 1);
}
static void credits_need_no_second_source(void) {
  button("tt0000006", "{\"credits\":[{\"start_ms\":3496167,\"end_ms\":null}]}", NULL, 30);
  CHECK(intro_creditos_seg() > 3490);
}

int main(void) {
  intro_definir_buscador(fetch);
  RUN(one_source_alone_shows_no_button);
  RUN(sources_that_disagree_show_no_button);
  RUN(two_sources_that_agree_show_it);
  RUN(chapters_in_the_file_show_it);
  RUN(aniskip_needs_a_length_to_compare);
  RUN(credits_need_no_second_source);
  return T_END("intro");
}
