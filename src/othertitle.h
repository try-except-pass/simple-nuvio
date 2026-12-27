// Does a release file name clearly belong to another film or episode (R26)?
//
// Only numbers are evidence: a different name is not, because releases use the original, the English or the translated
// title. Film: every year in the name, before the quality words, is more than one year away from the film's.
// Episode: the name has one episode marker, of the same season and another episode. A different season is not
// evidence: add-ons and catalogues number the seasons of some shows differently. In doubt the answer is 0.
#ifndef NV_OTHERTITLE_H
#define NV_OTHERTITLE_H

typedef struct {
  const char *name;      // title on screen, "" unknown: a year that is part of it is not a release year
  int year;              // film only, 0 unknown
  int season, episode;   // episode 0 = a film
} TitleWanted;

int othertitle_is(const char *file, const TitleWanted *want);
#endif
