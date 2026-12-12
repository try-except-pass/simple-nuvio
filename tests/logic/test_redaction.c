// No secrets in logs: the two places that rewrite a line before it leaves the app.
#include "logrede.h"
#include "rede.h"
#include "t.h"

#define KEY "fakefakefakefakefakefakefakefake1234"

static void secrets_add_on_link_is_redacted_in_the_url_log(void) {
  char out[512];
  rede_url_log("https://addon.test/" KEY "/stream/movie/tt1.json?apikey=" KEY, out, sizeof out);
  CHECK(!strstr(out, KEY));
}
static void secrets_password_and_token_are_cut_from_the_log_page(void) {
  char line[512];
  snprintf(line, sizeof line, "get https://me:hunter2pass@addon.test/%s/manifest.json token %s", KEY, KEY);
  logrede_limpar(line);
  CHECK(!strstr(line, KEY)); CHECK(!strstr(line, "hunter2pass"));
}

int main(void) {
  RUN(secrets_add_on_link_is_redacted_in_the_url_log);
  RUN(secrets_password_and_token_are_cut_from_the_log_page);
  return T_END("redaction");
}
