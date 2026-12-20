// LG self-update: which release is newer, and which package address may be installed.
#include "atualizacao_regras.h"
#include "t.h"

static void newer_versions_only(void) {
  CHECK(maisNova("2.2.1", "2.2.0"));
  CHECK(maisNova("2.10.0", "2.9.9"));
  CHECK(maisNova("3.0", "2.99.99"));
  CHECK(!maisNova("2.2.0", "2.2.0"));
  CHECK(!maisNova("2.1.10", "2.2.0"));   // the release already on GitHub when 2.2.0 ships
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
  RUN(only_this_repos_package_is_installed);
  return T_END("update");
}
