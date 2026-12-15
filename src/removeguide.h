// The removal guide: walk the size guide's sample screens one small piece at a
// time and show or hide each (pieces.h). It borrows the size guide's layer, so
// events, updates and drawing arrive through sizeguide.c.
#ifndef NV_REMOVEGUIDE_H
#define NV_REMOVEGUIDE_H
#include <SDL2/SDL.h>

// Screens the guide can start on (REMOVE_ALL = the first screen's "Tudo").
enum { REMOVE_ALL, REMOVE_HOME, REMOVE_GALLERY, REMOVE_SEARCH, REMOVE_TITLE, REMOVE_STREAMS, REMOVE_PLAYER, REMOVE_PAUSE, REMOVE_MENUS, REMOVE_LIBRARY, REMOVE_COUNT };
void removeguide_open(void);
int  removeguide_has(int group);          // does that screen offer any piece right now
void removeguide_open_group(int group);   // straight to the first piece of that screen
int  removeguide_open_now(void);
void removeguide_event(const SDL_Event *e);
void removeguide_card(void);
int  removeguide_steps(void);
int  removeguide_piece_now(void);
int  removeguide_card_top(void);   // the card sits at the top right (else bottom left)
int  removeguide_step_piece(int i);
int  removeguide_step_offered(int i);   // offered under the current settings

#endif
