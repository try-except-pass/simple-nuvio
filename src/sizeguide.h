// The size guide: set every element of the size list (sizes.h) while watching it.
// Opened from Settings; a layer over everything that takes all keys while open.
#ifndef NV_SIZEGUIDE_H
#define NV_SIZEGUIDE_H
#include <SDL2/SDL.h>
#include "sizes.h"

void sizeguide_open(void);
int  sizeguide_open_now(void);
void sizeguide_event(const SDL_Event *e);
void sizeguide_update(float dt, Uint32 now);
void sizeguide_draw(Uint32 now);   // the sample screen and the instruction card
// For the removal guide (removeguide.h): show the sample screen of `id` (SIZE_NONE =
// the first screen), and leave.
void sizeguide_show(SizeId id);
void sizeguide_close(void);

#endif
