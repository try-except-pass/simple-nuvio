#include "othertitle.h"
#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int oneOf(const char *w, const char *const *list) {
  for (; *list; list++) if (!strcmp(w, *list)) return 1;
  return 0;
}
// The words after the title and the year: from here on a number is not the film's year.
static int qualityWord(const char *w) {
  static const char *const list[] = { "2160p", "1440p", "1080p", "1080i", "720p", "576p", "480p", "4k", "uhd", "bluray",
    "blu", "bdrip", "brrip", "bdremux", "remux", "web", "webrip", "webdl", "hdtv", "hdrip", "dvdrip", "dvd", "x264", "x265",
    "h264", "h265", "hevc", "avc", "av1", "hdr", "hdr10", "dv", NULL };
  return oneOf(w, list);
}
// "2012 Remastered", "Remastered 2012": the year of the edition.
static int editionWord(const char *w) {
  static const char *const list[] = { "remastered", "remaster", "restored", "restoration", "edition", "anniversary",
    "rerelease", "reissue", "remasterizado", "remasterizada", NULL };
  return oneOf(w, list);
}
static int yearOf(const char *w) {
  int y;
  if (strlen(w) != 4 || strspn(w, "0123456789") != 4) return 0;
  y = atoi(w);
  return y >= 1900 && y < 2100 ? y : 0;
}

static int otherYear(const char *file, const TitleWanted *want) {
  char word[40][24];
  int n = 0, i, first = 0, last = 0, seen = 0;
  while (*file && n < 40) {
    size_t k = 0;
    while (*file && !isalnum((unsigned char)*file) && !((unsigned char)*file & 0x80)) file++;
    while (*file && (isalnum((unsigned char)*file) || ((unsigned char)*file & 0x80))) {
      if (k + 1 < sizeof word[0]) word[n][k++] = (char)tolower((unsigned char)*file);
      file++;
    }
    word[n][k] = 0;
    if (k) n++;
  }
  for (i = 1; i < n && !qualityWord(word[i]); i++) {   // the first word is the title: "2012", "1917"
    int y = yearOf(word[i]);
    if (!y || strstr(want->name, word[i])) continue;
    if (editionWord(word[i - 1]) || (i + 1 < n && editionWord(word[i + 1]))) continue;
    if (abs(y - want->year) <= 1) return 0;
    if (!seen || y < first) first = y;
    if (!seen || y > last) last = y;
    seen = 1;
  }
  // "1979-1997": a collection that covers it
  return seen && !(first < want->year && want->year < last);
}

static int otherEpisode(const char *file, const TitleWanted *want) {
  int markers = 0, season = 0, episode = 0;
  for (const char *p = file; *p; p++) {
    int s = 0, e = 0, k = 0;
    if (p > file && isalnum((unsigned char)p[-1])) continue;
    if (tolower((unsigned char)*p) == 's') {
      if (sscanf(p + 1, "%2d%*1[eE]%3d%n", &s, &e, &k) < 2 || !k) continue;
      k++;
    } else if (sscanf(p, "%2d%*1[xX]%3d%n", &s, &e, &k) < 2 || !k) continue;
    if (isalnum((unsigned char)p[k])) return 0;                                   // "S01E01E02"
    if (p[k] == '-' && (tolower((unsigned char)p[k + 1]) == 'e' || isdigit((unsigned char)p[k + 1]))) return 0;   // "S01E01-02"
    if (markers++ && (s != season || e != episode)) return 0;
    season = s; episode = e;
  }
  return markers && season == want->season && episode != want->episode;
}

int othertitle_is(const char *file, const TitleWanted *want) {
  const char *slash;
  if (!file || !*file || !want) return 0;
  slash = strrchr(file, '/');
  if (slash) file = slash + 1;
  if (want->episode > 0) return otherEpisode(file, want);
  return want->year > 0 && want->name ? otherYear(file, want) : 0;
}
