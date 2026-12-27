#include "subclean.h"
#include <string.h>

// Length in bytes of the character at p, and its code.
static int letter(const char *p, unsigned *code) {
  const unsigned char *s = (const unsigned char *)p;
  if (s[0] < 0x80) { *code = s[0]; return 1; }
  if ((s[0] & 0xe0) == 0xc0 && (s[1] & 0xc0) == 0x80) { *code = (s[0] & 0x1fu) << 6 | (s[1] & 0x3fu); return 2; }
  if ((s[0] & 0xf0) == 0xe0 && (s[1] & 0xc0) == 0x80 && (s[2] & 0xc0) == 0x80) {
    *code = (s[0] & 0x0fu) << 12 | (s[1] & 0x3fu) << 6 | (s[2] & 0x3fu); return 3;
  }
  *code = 0xfffd;
  return 1;
}
// Latin with accents, Greek and Cyrillic: the scripts that have capitals.
static int capital(unsigned c) {
  return (c >= 'A' && c <= 'Z') || (c >= 0xc0 && c <= 0xde && c != 0xd7) || (c >= 0x391 && c <= 0x3a9) ||
         (c >= 0x400 && c <= 0x42f) || (c >= 0x100 && c <= 0x137 && !(c & 1)) || (c >= 0x139 && c <= 0x148 && (c & 1)) ||
         (c >= 0x14a && c <= 0x177 && !(c & 1)) || c == 0x178 || c == 0x179 || c == 0x17b || c == 0x17d;
}
static int small(unsigned c) {
  return (c >= 'a' && c <= 'z') || (c >= 0xdf && c <= 0xff && c != 0xf7) || (c >= 0x3ac && c <= 0x3ce) ||
         (c >= 0x430 && c <= 0x45f) || (c >= 0x100 && c <= 0x17e && !capital(c));
}
static int hasSmall(const char *p) {
  unsigned c;
  while (*p) { p += letter(p, &c); if (small(c)) return 1; }
  return 0;
}

// Written like a name but part of what is said, or a sign.
static int notName(const char *key) {
  static const char *const W[] = { "PS", "PPS", "PD", "NB", "OBS", "FYI", "NOTE", "NOTA", "WARNING", "AVISO",
                                   "ATTENTION", "ATENÇÃO", "DANGER", "PERIGO" };
  for (unsigned i = 0; i < sizeof W / sizeof *W; i++) if (!strcmp(key, W[i])) return 1;
  return 0;
}
// "JOHN: " at p: the bytes up to what is said, 0 when there is no such name.
static size_t speaker(const char *p) {
  const char *s = p;
  char key[80];
  size_t k = 0;
  int capitals = 0, words = 1, n = 0;
  unsigned c;
  while (*s && *s != ':') {
    int b = letter(s, &c);
    if (capital(c)) {
      capitals++;
      if (k + (size_t)b < sizeof key) { memcpy(key + k, s, (size_t)b); k += (size_t)b; }
    } else if (c == ' ') { if (s[1] != ' ' && s[1] != ':') words++; }
    else if (!(c >= '0' && c <= '9') && !strchr(".-'#&", (int)(c < 0x80 ? c : 'x')) && c != 0x2019) return 0;
    if (++n > 28 || words > 4) return 0;
    s += b;
  }
  key[k] = 0;
  if (*s != ':' || capitals < 2 || (s[1] && s[1] != ' ' && s[1] != '\n') || notName(key)) return 0;
  for (s++; *s == ' '; s++) { }
  return (size_t)(s - p);
}

// [ ... ], also over two lines. An open one with no end stays.
static int brackets(char *t) {
  char *a = t, *b;
  int found = 0;
  while ((a = strchr(a, '[')) != NULL && (b = strchr(a, ']')) != NULL) {
    char *from = a, *to = b + 1;
    int lineStart;
    while (from > t && from[-1] == ' ') from--;
    lineStart = from == t || from[-1] == '\n' || (from[-1] == '-' && (from - 1 == t || from[-2] == '\n'));
    while (*to == ' ') to++;
    if (lineStart && *to == ':') { to++; while (*to == ' ') to++; }   // "[John]: Come here"
    found = 1;
    if (lineStart) from = a;                                          // keeps the space of "- "
    else if (*to && *to != '\n' && !strchr(",.!?;:", *to)) *from++ = ' ';
    memmove(from, to, strlen(to) + 1);
    a = from;
  }
  return found;
}

static int onlyNotes(const char *p, const char *end) {
  int notes = 0;
  while (p < end) {
    unsigned c;
    p += letter(p, &c);
    if (c >= 0x2669 && c <= 0x266c) notes = 1;
    else if (c != ' ') return 0;
  }
  return notes;
}

// The bytes at the start of a line that are the dash and the name, and what of them stays (`lead`).
static size_t nameOf(const char *line, const char *end, int talk, int found, size_t *lead) {
  const char *p = line;
  size_t n;
  if (*p == '-') p++;
  while (p < end && *p == ' ') p++;
  *lead = (size_t)(p - line);
  n = speaker(p);
  if (n > (size_t)(end - p)) n = (size_t)(end - p);
  // Nothing in small letters: a sign, not a voice, unless the sound was all it said.
  return n && (talk || (found && p + n == end)) ? n : 0;
}

int sub_clean(char *text) {
  int found = brackets(text), talk = hasSmall(text), changed = found, before = 0, after = 0;
  char *r, *w = text, *end;
  size_t lead;
  for (r = text; ; r = end + 1) {
    if (!(end = strchr(r, '\n'))) end = r + strlen(r);
    before++;
    if (nameOf(r, end, talk, found, &lead) || onlyNotes(r + lead, end)) changed = 1;
    if (!*end) break;
  }
  if (!changed) return text[0] != 0;
  for (r = text; ; r = end + 1) {
    size_t name, rest;
    int last;
    if (!(end = strchr(r, '\n'))) end = r + strlen(r);
    last = !*end;
    name = nameOf(r, end, talk, found, &lead);
    rest = (size_t)(end - r) - lead - name;
    if (rest && !onlyNotes(r + lead, end)) {
      if (after++) *w++ = '\n';
      memmove(w, r, lead);
      memmove(w + lead, r + lead + name, rest);
      w += lead + rest;
      while (w > text && w[-1] == ' ') w--;
    }
    if (last) break;
  }
  *w = 0;
  if (after == 1 && before > 1 && text[0] == '-') {   // one voice left: no dash
    for (r = text + 1; *r == ' '; r++) { }
    memmove(text, r, strlen(r) + 1);
  }
  return text[0] != 0;
}
