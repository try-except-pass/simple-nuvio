// The elements guide's list of pieces on the size guide's sample screens, and whether the user's layout holds each
// one. The guide itself is part of the layout guide (ajustes_guia_layout.inc); the sample screens are drawn by
// sizeguide.c in its embedded mode.
#ifndef NV_REMOVEGUIDE_H
#define NV_REMOVEGUIDE_H
#include <SDL2/SDL.h>

// Screens of the old guide (the group argument of the tests below; REMOVE_ALL = every screen).
enum { REMOVE_ALL, REMOVE_HOME, REMOVE_GALLERY, REMOVE_SEARCH, REMOVE_TITLE, REMOVE_STREAMS, REMOVE_PLAYER, REMOVE_PAUSE, REMOVE_MENUS, REMOVE_LIBRARY, REMOVE_COUNT };
void removeguide_embed(int on);           // the sample screens are in use by the layout guide
int  removeguide_open_now(void);          // ... so they show the content the pieces need
int  removeguide_piece_offered(int id, int gallery);
int  removeguide_piece_for(int id, int gallery);   // the Gallery view edits the Gallery's copy of a piece
int  removeguide_piece_look(int id);               // the size-guide element whose sample screen shows the piece
int  removeguide_steps(void);
int  removeguide_step_piece(int i);
int  removeguide_step_offered(int i);   // offered under the current settings and content
int  removeguide_step_offered_in(int i, int group);
int  removeguide_step_look_in(int i, int group);   // the size-guide sample the step shows in that scope
int  removeguide_step_twin(int i);      // the Gallery copy of the step's setting that the step flips too, or -1
// Tests and the picture walk: judge relevance from these facts (NULL = read the real layout again); or
// count every row-borne element as present, as the sample world can show them all.
struct GuideFacts;
void removeguide_fatos(const struct GuideFacts *f);
void removeguide_todos(int on);

#endif
