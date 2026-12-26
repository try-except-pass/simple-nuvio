// The actor page keeps the whole filmography: it kept 24 and dropped the rest.
#include <stdarg.h>
#include "pessoa.h"
#include "t.h"
#include <stdio.h>
#include <string.h>

static char body[200000];
static void add(const char *fmt, ...) __attribute__((format(printf, 1, 2)));
static void add(const char *fmt, ...) {
  va_list ap; size_t n = strlen(body);
  va_start(ap, fmt); vsnprintf(body + n, sizeof body - n, fmt, ap); va_end(ap);
}

static void every_credit_is_kept_duplicates_go_and_the_newest_come_first(void) {
  add("{\"name\":\"A\",\"combined_credits\":{\"cast\":[");
  for (int i = 0; i < 100; i++)   // 100 films, popularity i (so the last is the most popular)
    add("%s{\"id\":%d,\"media_type\":\"movie\",\"title\":\"Film %d\",\"popularity\":%d.5,\"release_date\":\"20%02d-01-01\"}",
        i ? "," : "", 1000 + i, i, i, i % 100);
  add(",{\"id\":1005,\"media_type\":\"movie\",\"title\":\"Film 5 again\",\"popularity\":99.9}");   // same title twice
  add(",{\"id\":1005,\"media_type\":\"tv\",\"name\":\"A show with the same id\",\"popularity\":0.1,\"first_air_date\":\"2150-01-01\"}");   // other kind: kept
  add(",{\"id\":8,\"media_type\":\"movie\",\"title\":\"Announced\",\"popularity\":99,\"release_date\":\"\"}");   // no date: dropped
  add(",{\"id\":9,\"media_type\":\"tv\",\"name\":\"Announced too\"}");
  add(",{\"id\":7,\"media_type\":\"movie\",\"popularity\":50}");   // no title: dropped
  add("],\"crew\":[{\"id\":5,\"title\":\"Not an acting credit\"}]}}");
  CHECK_EQ(pessoa_ler_creditos(body), 101);
  CHECK(!strcmp(pessoa_credito_tipo(0), "tv"));    // the newest leads
  CHECK(!strcmp(pessoa_credito_titulo(1), "Film 99"));
  CHECK(!strcmp(pessoa_credito_ano(1), "2099"));
  CHECK(!strcmp(pessoa_credito_titulo(100), "Film 0"));
  CHECK_EQ(pessoa_n_creditos(), 101);
}

static void a_made_up_actor_has_the_asked_credits(void) {
  pessoa_amostra(18);
  CHECK_EQ(pessoa_pronta(), 1);
  CHECK_EQ(pessoa_n_creditos(), 18);
  CHECK(pessoa_nome()[0] != 0);
}

int main(void) {
  RUN(every_credit_is_kept_duplicates_go_and_the_newest_come_first);
  RUN(a_made_up_actor_has_the_asked_credits);
  return T_END("pessoa");
}
