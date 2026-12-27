// Sound descriptions out of one subtitle line, for people who hear (#83).
#ifndef NV_SUBCLEAN_H
#define NV_SUBCLEAN_H
// Takes out [sounds], "NAME:" in capitals and lines that are only music notes, in place.
// Round brackets and the words of songs stay: they can be dialogue. A text with none of
// these is not touched. 0 = nothing is left to show.
int sub_clean(char *text);
#endif
