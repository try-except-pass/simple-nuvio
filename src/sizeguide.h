// The size guide: set every element of the size list (sizes.h) while watching it.
// Opened from Settings; a layer over everything that takes all keys while open.
#ifndef NV_SIZEGUIDE_H
#define NV_SIZEGUIDE_H
#include <SDL2/SDL.h>

void sizeguide_open(void);
int  sizeguide_open_now(void);
void sizeguide_event(const SDL_Event *e);
void sizeguide_update(float dt, Uint32 now);
void sizeguide_draw(Uint32 now);   // the sample screen and the instruction card

#endif
