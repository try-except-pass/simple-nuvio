// SMOOTHNESS TEST (Settings > Log > "Teste de fluidez"): a scripted run of the app's animations that logs, per
// scene and per effects level, how long the frames took and where the time went. The owner starts it from the TV;
// the log (LAN page or the log panel) carries the numbers. Scenes: Home still, hero slides, moving down and up
// the rows, moving along a row, opening and closing the menu, the Gallery, opening a title and scrolling its page.
// Each runs at Effects Complete, Light and Minimal; the person's effects choice and Home view are put back at the
// end. Resolution is not switched: it only applies at launch, so the 720p numbers need a restart and a second run.
//
// Log lines:
//   [bench] start ...                     device, drawable size, layout, saved effects choice
//   [bench] <effects> <scene> n= p50= p95= p99= max= miss60=% draw= swap= swap95= fill= upl= txt=
//   [bench] <effects> <scene> SKIP ...    the app was not on the screen the scene needs
//   [bench] end ...                       followed by one summary line per scene
#ifndef NV_BENCH_H
#define NV_BENCH_H

// Settings asks for a run; it starts once the Home owns the remote for a second.
void bench_request(void);
int  bench_active(void);

// Once per frame, with the previous frame's numbers (main.c). Returns an SDL keycode to inject, or 0.
int  bench_frame(double frameMs, double drawMs, double swapMs, double fill, int uploads, int textLines);
#endif
