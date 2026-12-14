// The layout guide: set looks and arrangement while watching them. Implemented
// in ajustes_guia_layout.inc (part of ajustes.c). Opened from Settings; a layer
// over everything that takes all keys while open.
#ifndef NV_LAYOUTGUIDE_H
#define NV_LAYOUTGUIDE_H
#include <SDL2/SDL.h>

void layoutguide_open(int page);   // -1 = the page list
int  layoutguide_open_now(void);
void layoutguide_event(const SDL_Event *e);
void layoutguide_update(float dt, Uint32 now);
void layoutguide_draw(Uint32 now);

#endif
