// A TITLE'S LOGO THAT CAME ON A SOLID BOX. Stores send some as lettering on a flat black, grey or white rectangle
// (Tarzan, 1999: gold letters on black) instead of a cut-out. The flat background is taken out and the lettering keeps
// its own colours.
#ifndef NV_LOGOBOX_H
#define NV_LOGOBOX_H
enum { LOGOBOX_NO, LOGOBOX_CLEARED, LOGOBOX_KEPT };
// RGBA, 8 bits, straight alpha; changed in place. LOGOBOX_NO: a cut-out already, or a box of a strong colour, which is
// part of the design. LOGOBOX_KEPT: a box whose background is not flat enough to take out; the picture is untouched.
int logobox_clear(unsigned char *rgba, int w, int h, int pitch);
// A DARK CUT-OUT WITH A BLOCK IN IT: "O Meu Primo Vinny" (1992) is black lettering over a black block with white
// lettering inside. Painted white as other dark logos are, the block became a white rectangle (#85). Returns 1 when
// the picture is one of those: it must not be painted. With `paint`, what is outside the block turns white here.
// The same for a dark shape that is no rectangle, when nearly all that is dark has its light lettering in it: the black
// sun of Dune (2021), the smears of Se7en (#88). Nothing is painted then.
int logobox_inside(unsigned char *rgba, int w, int h, int pitch, int paint);
#endif
