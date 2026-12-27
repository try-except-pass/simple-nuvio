#include "world.h"
#include "legenda.h"
#include "subclean.h"
#include <string.h>

static void is(const char *in, const char *want) {
  char t[768];
  int left;
  snprintf(t, sizeof t, "%s", in);
  left = sub_clean(t);
  if (strcmp(t, want)) printf("  in <%s> got <%s> want <%s>\n", in, t, want);
  CHECK(!strcmp(t, want));
  CHECK_EQ(left, want[0] != 0);
}

static void sounds_in_square_brackets_go(void) {
  is("[door slams]", "");
  is("[door slams]\nWho is there?", "Who is there?");
  is("Hello [sighs] John", "Hello John");
  is("Hello [sighs], John", "Hello, John");
  is("Hello. [sighs]", "Hello.");
  is("[door slams\nin the distance]", "");
  is("- [gasps]\n- Who is there?", "Who is there?");
  is("- Yes. [laughs]\n- [John] No.", "- Yes.\n- No.");
  is("[John]: Come here", "Come here");
  is("Uma [porta a bater] manhã", "Uma manhã");
}
static void names_in_capitals_go(void) {
  is("JOHN: Come here", "Come here");
  is("- JOHN: Come here\n- MARY: No", "- Come here\n- No");
  is("JOÃO: Vem cá", "Vem cá");
  is("ИВАН: Привет", "Привет");
  is("DR. SMITH: Sit down", "Sit down");
  is("MAN 2: Run", "Run");
  is("JOHN:\nCome here", "Come here");
  is("JOHN: [laughs]", "");
  is("JOHN [on phone]: Hello", "Hello");
}
static void lone_music_notes_go(void) {
  is("\xe2\x99\xaa", "");
  is("\xe2\x99\xaa \xe2\x99\xab", "");
  is("[music] \xe2\x99\xaa\nHello", "Hello");
}
static void the_risky_ones_stay(void) {
  static const char *const same[] = {
    "(sighs)", "(sighs) Hello", "\xe2\x99\xaa Hello darkness \xe2\x99\xaa", "John: Come here", "PS: I love you",
    "WARNING: do not enter", "MOSCOW: 1986", "It is 10:30 now", "NASA said: go", "Open [ and no end", "NO SMOKING",
    "- Yes\n- No", "Hello  there ", "A: yes", "I said:\nGO AWAY", "CNN:LIVE now",
    "One thing\n\xe2\x80\x94 and another", "\xe4\xbd\xa0\xe5\xa5\xbd: \xe5\xa5\xbd",
  };
  for (unsigned i = 0; i < sizeof same / sizeof *same; i++) is(same[i], same[i]);
}
static void mixed_lines_keep_their_breaks(void) {
  is("Hello there\nJOHN: Come here", "Hello there\nCome here");
  is("One\n[bang]\nTwo", "One\nTwo");
}

static void on_screen_only_srt_and_only_when_on(void) {
  static const char srt[] = "1\n00:00:01,000 --> 00:00:03,000\n[door slams]\n\n2\n00:00:01,000 --> 00:00:03,000\nJOHN: Hi\n";
  static const char ass[] = "[Script Info]\nPlayResX: 640\nPlayResY: 360\n[V4+ Styles]\nFormat: Name, Alignment\n"
    "Style: Default,2\n[Events]\nFormat: Layer, Start, End, Style, Text\nDialogue: 0,0:00:01.00,0:00:03.00,Default,[Exit]\n";
  LegendaDocumentoInfo info = { .idioma = "en", .flags = LEGENDA_DOC_COMPLETO };
  LegendaDocumento *d;
  LegendaCue c[LEGENDA_SIMULTANEAS];
  int n;
  legenda_no_sounds = 0;
  legenda_definir_corpo(srt);
  CHECK_EQ(legenda_cues(2, 0, c, LEGENDA_SIMULTANEAS), 2);
  legenda_no_sounds = 1;
  CHECK_EQ(legenda_cues(2, 0, c, LEGENDA_SIMULTANEAS), 1);
  CHECK(!strcmp(c[0].texto, "Hi"));
  CHECK_EQ(legenda_cues(2, 0, c, 1), 1);     // a line with nothing left does not take the place of a real one
  CHECK(!strcmp(c[0].texto, "Hi"));
  d = legenda_documento_criar(srt, &info);   // what the sync check compares keeps every line
  legenda_documento_dados(d, &n);
  CHECK_EQ(n, 2);
  legenda_documento_liberar(d);
  legenda_definir_corpo(ass);
  CHECK_EQ(legenda_cues(2, 0, c, LEGENDA_SIMULTANEAS), 1);
  CHECK(!strcmp(c[0].texto, "[Exit]"));
  legenda_desligar();
}

int main(void) {
  RUN(sounds_in_square_brackets_go);
  RUN(names_in_capitals_go);
  RUN(lone_music_notes_go);
  RUN(the_risky_ones_stay);
  RUN(mixed_lines_keep_their_breaks);
  RUN(on_screen_only_srt_and_only_when_on);
  return T_END("subclean");
}
