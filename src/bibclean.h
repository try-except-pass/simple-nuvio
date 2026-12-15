// "Limpar biblioteca" (Settings): a full page with every title of the library, OK selects (several),
// holding OK leaves the page and removes what is selected. Back leaves without removing.
// Removing a title is what the poster menu's "Remover" does: the local list (salvos.h, which also
// queues the account's journal) and the catalogue mark. Nothing else is touched (no history, no Trakt).
#ifndef NV_BIBCLEAN_H
#define NV_BIBCLEAN_H
#include <SDL2/SDL.h>

void bibclean_abrir(void);
int  bibclean_open_now(void);
void bibclean_event(const SDL_Event *e);
void bibclean_update(float dt, Uint32 now);
void bibclean_draw(Uint32 now);

// The size guide / elements guide draw the page over made-up titles (the catalogue's samples), some
// selected. 1 = on; call bibclean_amostra_desenhar each frame while on, 0 to put everything away.
void bibclean_amostra(int ligado);
void bibclean_amostra_desenhar(Uint32 now);

// Logic, also for tests/logic/test_bibclean.c.
int  bibclean_n(void);                // titles on the page
void bibclean_alternar(int i);        // select / unselect title i (out of range: nothing)
int  bibclean_marcados(void);         // how many are selected
int  bibclean_confirmar(void);        // removes the selected, closes the page; returns how many

#endif
