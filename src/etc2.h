// PICTURES KEPT COMPRESSED ON THE GPU (#89). ETC2 RGB8 is one eighth of RGBA: a 1280x720 picture takes 0.46 MB in place
// of 3.7. Every OpenGL ES 3 chip reads it directly; it has no transparency, so only fully opaque pictures use it.
#ifndef NV_ETC2_H
#define NV_ETC2_H
#include <stddef.h>
// Bytes of one w x h picture. Its size in blocks of 4x4 is rounded up.
size_t etc2_bytes(int w, int h);
// rgba: 8 bits a channel, alpha ignored. `out` holds etc2_bytes(w, h). Returns the sum of the squared errors of the three
// channels, for the caller to judge the quality.
double etc2_encode(const unsigned char *rgba, int w, int h, int pitch, unsigned char *out);
// Half the size of an RGBA picture whose width and height are even: each pixel is the mean of four. The rows of `out` follow
// each other without a gap.
void etc2_half(const unsigned char *rgba, int w, int h, int pitch, unsigned char *out);
#endif
