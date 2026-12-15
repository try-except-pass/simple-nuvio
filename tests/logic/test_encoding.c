// Source text must be real UTF-8: a UTF-8 file read once as Latin-1/cp1252 and saved again shows as
// "OK â€º" on screen. The signs of that are C1 control characters (U+0080..U+009F) and a Latin lead
// letter (Â Ã â) followed by what used to be its continuation byte.
#include "t.h"
#include "utf8limpo.h"
#include <dirent.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int dirty(const unsigned char *s, size_t n) {
  for (size_t i = 0; i + 2 < n; i++) {
    if (s[i] == 0xC2 && s[i + 1] >= 0x80 && s[i + 1] <= 0x9F) return 1;                    // C1 control
    if ((s[i] == 0xC3 && (s[i + 1] == 0x82 || s[i + 1] == 0x83)) && s[i + 2] == 0xC2) return 1;   // "Â·", "Ã©"
    if (s[i] == 0xC3 && s[i + 1] == 0xA2 && s[i + 2] == 0xE2) return 1;                    // "â€..." (cp1252)
  }
  return 0;
}

static int scan(const char *dir) {
  DIR *d = opendir(dir);
  struct dirent *e;
  int bad = 0;
  if (!d) return 0;
  while ((e = readdir(d))) {
    size_t L = strlen(e->d_name);
    char path[512];
    FILE *f;
    unsigned char *buf;
    long n;
    if (!((L > 2 && (!strcmp(e->d_name + L - 2, ".c") || !strcmp(e->d_name + L - 2, ".h"))) || (L > 4 && !strcmp(e->d_name + L - 4, ".inc")))) continue;
    snprintf(path, sizeof path, "%s/%s", dir, e->d_name);
    f = fopen(path, "rb");
    if (!f) continue;
    fseek(f, 0, SEEK_END); n = ftell(f); fseek(f, 0, SEEK_SET);
    buf = malloc((size_t)n + 1);
    if (buf && fread(buf, 1, (size_t)n, f) == (size_t)n && dirty(buf, (size_t)n)) { printf("  double-encoded text in %s\n", path); bad++; }
    free(buf); fclose(f);
  }
  closedir(d);
  return bad;
}

static void no_source_file_holds_double_encoded_text(void) {
  CHECK_EQ(scan("src"), 0);
  CHECK_EQ(scan("src/win"), 0);
}

// "\x" takes every hex digit after it, so the strings are split: "\xc3" "\xa7" "o" is c3 a7 'o'.
static void a_string_cut_in_the_middle_of_a_character_loses_only_the_broken_part(void) {
  char out[64];
  const char *ok = "A" "\xc3\xa7" "\xc3\xa3" "o " "\xe2\x80\xba";                 // a valid "Ação ›"
  CHECK(utf8_limpo(ok, out, sizeof out) == ok);                                    // valid: returned as it is
  CHECK_EQ(strcmp(utf8_limpo("Hero " "\xe2\x80", out, sizeof out), "Hero "), 0);   // the arrow cut after two bytes
  CHECK_EQ(strcmp(utf8_limpo("a" "\xc3" "z" "\xff" "!", out, sizeof out), "az!"), 0);   // a lone lead byte, a byte never in UTF-8
  CHECK_EQ(strcmp(utf8_limpo("\xc3\xa7" "\xc3", out, sizeof out), "\xc3\xa7"), 0);
}

static void a_string_too_long_for_the_buffer_is_cut_at_a_character_and_marked(void) {
  char out[16];
  // Invalid (the first byte), so it is copied; far too long for 16 bytes.
  const char *r = utf8_limpo("\xff" "aaaaaaaa" "\xc3\xa7" "\xc3\xa7" "\xc3\xa7" "zzzz", out, sizeof out);
  CHECK(r == out);
  CHECK(strlen(out) < sizeof out);
  CHECK_EQ(strcmp(out + strlen(out) - 3, "\xe2\x80\xa6"), 0);   // "..." as one character at the end, not a silent cut
  { char again[16]; CHECK(utf8_limpo(out, again, sizeof again) == out); }   // what came out is valid UTF-8
}

int main(void) {
  RUN(no_source_file_holds_double_encoded_text);
  RUN(a_string_cut_in_the_middle_of_a_character_loses_only_the_broken_part);
  RUN(a_string_too_long_for_the_buffer_is_cut_at_a_character_and_marked);
  return T_END("encoding");
}
