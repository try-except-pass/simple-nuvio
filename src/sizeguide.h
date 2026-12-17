// The size guide: set every element of the size list (sizes.h) while watching it.
// Opened from Settings; a layer over everything that takes all keys while open.
#ifndef NV_SIZEGUIDE_H
#define NV_SIZEGUIDE_H
#include <SDL2/SDL.h>
#include "sizes.h"

void sizeguide_open(void);
// The guide already inside one group (the layout guide's link).
enum { SIZEGUIDE_BANNER = 1, SIZEGUIDE_HOME, SIZEGUIDE_GALLERY, SIZEGUIDE_SEARCH, SIZEGUIDE_TITLE, SIZEGUIDE_PLAYER, SIZEGUIDE_PILL, SIZEGUIDE_MENU, SIZEGUIDE_SETTINGS, SIZEGUIDE_LIBRARY, SIZEGUIDE_CONTEXT, SIZEGUIDE_COLLECTION };
void sizeguide_open_group(int group);
void sizeguide_amostra_catalogo(void);   // made-up films and rows, undone by cat_amostra(NULL, ...)
int  sizeguide_open_now(void);
void sizeguide_event(const SDL_Event *e);
void sizeguide_update(float dt, Uint32 now);
void sizeguide_draw(Uint32 now);   // the sample screen and the instruction card
// For the removal guide (removeguide.h): show the sample screen of `id` (SIZE_NONE =
// the first screen), and leave.
void sizeguide_show(SizeId id);
void sizeguide_close(void);
void sizeguide_embutir(SizeId id, int piece);   // the layout guide drives the sample (see sizeguide.c)
void sizeguide_embutir_fim(void);
void sizeguide_peca(int piece);   // the removal guide: put the sample in the state this piece needs

#endif
