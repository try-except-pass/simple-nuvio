// GLES2 only reads RGBA: give the old programs the GL_RGB they ask for.
#include <GLES2/gl2.h>
#include <stdlib.h>
static inline void nv_read(int x, int y, int w, int h, GLenum f, GLenum t, void *out) {
  if (f != GL_RGB) { glReadPixels(x, y, w, h, f, t, out); return; }
  unsigned char *a = malloc((size_t)w * h * 4), *o = out;
  glReadPixels(x, y, w, h, GL_RGBA, t, a);
  for (size_t i = 0; i < (size_t)w * h; i++) { o[i*3] = a[i*4]; o[i*3+1] = a[i*4+1]; o[i*3+2] = a[i*4+2]; }
  free(a);
}
#define glReadPixels nv_read
