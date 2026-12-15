// Windows shell around the shared UI: window and ANGLE context, a 16:9 frame
// letterboxed into a resizable window, and keyboard/mouse desktop shortcuts.
#ifndef NV_WIN_WINDOW_H
#define NV_WIN_WINDOW_H
#include <SDL2/SDL.h>

// Window with a current GLES2 context, or NULL. Call after SDL_Init.
SDL_Window *nv_win_open(const char *title);
// Fixed size the UI is drawn at (the display fitted to 16:9).
void nv_win_render_size(int *w, int *h);
// Binds the offscreen frame; nv_win_present() letterboxes it into the window.
void nv_win_frame_begin(void);
void nv_win_present(void);
unsigned nv_win_fbo(void);
// Window point/size -> point/size inside the letterboxed picture.
void nv_win_map(int *x, int *y, int *w, int *h);
// Video (video_mpv.c). The frame for this refresh and its rectangle in
// 1920x1080 layout units, or 0 when there is no picture.
unsigned video_win_quadro(int screenW, int screenH, int rect[4]);
void video_win_swap(void);   // call right after SDL_GL_SwapWindow
// State video.c keeps for every backend (URL, "this source has played").
void video_win_url(const char *url);
void video_win_tocou(int played);
// One mpv property as text, for the playback self-test.
const char *video_win_prop(const char *name);
// Keyboard and mouse shortcuts. May rewrite the key; returns 1 if consumed.
int nv_win_event(SDL_Event *e);
#endif
