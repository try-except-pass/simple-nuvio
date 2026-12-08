// Arabic joined forms (bidi.c): subtitles and titles can be Arabic even though
// the interface is not.
#include "bidi.h"
#include <stdio.h>
#include <string.h>

int main(void) {
  char visual[128];
  // سلام: visual order is meem + joined lam-alef + initial seen.
  if (bidi_visual_utf8("سلام", visual, sizeof visual) != 1 ||
      strcmp(visual, "\uFEE1\uFEFC\uFEB3")) return 1;
  puts("Arabic joined forms: PASS");
  return 0;
}
