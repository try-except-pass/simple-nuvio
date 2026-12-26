// A TITLE'S LOGO THAT CAME ON A SOLID BOX. Stores send some as lettering on a flat black, grey or white rectangle
// (Tarzan, 1999: gold letters on black) instead of a cut-out. The flat background is taken out and the lettering keeps
// its own colours.
#ifndef NV_LOGOBOX_H
#define NV_LOGOBOX_H
enum { LOGOBOX_NO, LOGOBOX_CLEARED, LOGOBOX_KEPT };
// RGBA, 8 bits, straight alpha; changed in place. LOGOBOX_NO: a cut-out already, or a box of a strong colour, which is
// part of the design. LOGOBOX_KEPT: a box whose background is not flat enough to take out; the picture is untouched.
int logobox_clear(unsigned char *rgba, int w, int h, int pitch);
#endif
