// LG self-update: which release is newer, and which package address may be installed.
#include <string.h>
#include "atualizacao_regras.h"
#include "t.h"

static void newer_versions_only(void) {
  CHECK(maisNova("2.2.1", "2.2.0"));
  CHECK(maisNova("2.10.0", "2.9.9"));
  CHECK(maisNova("3.0", "2.99.99"));
  CHECK(!maisNova("2.2.0", "2.2.0"));
  CHECK(!maisNova("2.1.10", "2.2.0"));   // the release already on GitHub when 2.2.0 ships
}

// GitHub's answer for release v2.1.10, as sent to the app (parts nothing reads left out).
static const char REPLY[] =
  "{\"tag_name\":\"v2.1.10\",\"assets\":[{\"url\":\"https://api.github.com/repos/try-except-pass/nuvio-native-le"
  "gacy-PT-PT/releases/assets/686333649\",\"id\":686333649,\"node_id\":\"RA_kwDOVWRYIM4o6J7R\",\"name\":\"space.n"
  "uvio.native.legacy_2.1.10_arm.ipk\",\"label\":\"\",\"content_type\":\"application/octet-stream\",\"state\":\"upl"
  "oaded\",\"size\":62934920,\"digest\":\"sha256:e82ddea61fc1cc8af6cc0b4d2a00b55b981e5957ce0e33fe68ae207aea5b"
  "486e\",\"download_count\":5,\"created_at\":\"2026-10-28T21:02:25Z\",\"updated_at\":\"2026-10-28T21:02:52Z\",\"br"
  "owser_download_url\":\"https://github.com/try-except-pass/nuvio-native-legacy-PT-PT/releases/download/"
  "v2.1.10/space.nuvio.native.legacy_2.1.10_arm.ipk\"}]}";

static void the_package_and_its_checksum_come_out_of_a_real_reply(void) {
  char url[512], sha[80];
  CHECK(acharIpk(REPLY, url, sizeof url, sha, sizeof sha, AT_SUFIXO));
  CHECK(!strcmp(url, "https://github.com/try-except-pass/nuvio-native-legacy-PT-PT/releases/download/v2.1.10/space.nuvio.native.legacy_2.1.10_arm.ipk"));
  CHECK(!strcmp(sha, "e82ddea61fc1cc8af6cc0b4d2a00b55b981e5957ce0e33fe68ae207aea5b486e"));
  CHECK(anexoConfiavel(url, sha));
}

static void only_this_repos_package_is_installed(void) {
  char h[65];
  memset(h, 'a', 64); h[64] = 0;
  CHECK(anexoConfiavel(AT_BASE "v2.2.1/space.nuvio.native.legacy_2.2.1_arm.ipk", h));
  CHECK(!anexoConfiavel("https://github.com/other/repo/releases/download/v1/x_arm.ipk", h));
  CHECK(!anexoConfiavel("http://example.invalid/x_arm.ipk", h));
  CHECK(!anexoConfiavel(AT_BASE "v1/x';reboot;'_arm.ipk", h));      // would end the shell argument
  CHECK(!anexoConfiavel(AT_BASE "v1/x$(reboot)_arm.ipk", h));
  CHECK(!anexoConfiavel(AT_BASE "../../../../o/r/releases/download/v1/x_arm.ipk", h));
  CHECK(!anexoConfiavel(AT_BASE "v1/x_arm.ipk", ""));
  CHECK(!anexoConfiavel(AT_BASE "v1/x_arm.ipk", "abc"));
  h[10] = 'Z';
  CHECK(!anexoConfiavel(AT_BASE "v1/x_arm.ipk", h));
}

int main(void) {
  RUN(newer_versions_only);
  RUN(the_package_and_its_checksum_come_out_of_a_real_reply);
  RUN(only_this_repos_package_is_installed);
  return T_END("update");
}
