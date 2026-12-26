// See step.h.
#include "step.h"
#include <SDL.h>
static Uint64 last;
static const char *worst = "-";
static double worstMs;
void step_reset(void) { last = SDL_GetPerformanceCounter(); worst = "-"; worstMs = 0.0; }
void step(const char *name) {
  Uint64 now = SDL_GetPerformanceCounter();
  double ms = (double)(now - last) * 1000.0 / (double)SDL_GetPerformanceFrequency();
  last = now;
  if (ms > worstMs) { worstMs = ms; worst = name; }
}
const char *step_worst(double *ms) { if (ms) *ms = worstMs; return worst; }
