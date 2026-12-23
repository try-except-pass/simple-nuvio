// SMOOTHNESS TEST (Settings > Log > "Teste de fluidez"): a scripted run through the app that logs, per scene, how
// long the frames took and where the time went. The owner starts it from the TV and must not touch the remote; the
// log (LAN page or the log panel) carries the numbers, and they are also kept in bench-resultados.txt in the data
// folder (a run of an older build spanned two launches).
//
// Route: the Home still, hero slides, down and up the rows, along a row, along a new row to its end (the posters
// that were never loaded), See all, the side menu, the clock pill's bubble by the CH+ route (the card's modal or the
// Saved panel), the Gallery, a title page (its preview titles, its scroll, an actor page) and back. Passes: the
// whole route with the glass off at the person's resolution, then the core route again with the GPU probe. Rows: one
// fixed row and title for every pass, plus a new row each pass for row-to-end. It starts by measuring what each kind
// of GL call costs on the device (gl-costs). Nothing in the route starts a video: OK is only sent on cards that open a
// title page or See all, and the run stops if a video opens anyway.
//
// Log lines:
//   [bench] start ...                     phase, app version, drawable size, layout, saved choices, resolution
//   [bench] pass <name> (...)             the glass and effects settings of the next pass
//   [bench] <pass> <scene> n= p50= p95= p99= max= miss60=% draw= draw-cpu= swap= swap95= fill= rects= progs=
//           binds= upl= txt= closed= settle=
//                                         frame times in ms; draw-cpu = CPU time of the draw (draw minus draw-cpu
//                                         is time waiting on the GPU); closed = text layers evicted; settle = ms
//                                         from the last key that moved something until no image was pending
//   [bench] <pass> <scene> split: ...     cpu95, gl (ms in the draws' GL calls), gl95, app (the rest), txt-ms
//   [bench] <pass> <scene> gpu: ...       the probe pass: fin50/95/99, the GPU's time after the CPU sent the frame
//   [bench] <pass> <scene> worst: ...     the 5 slowest frames, each with its split
//   [bench] gpu: / gl-costs: ...          the GPU, and the cost of a draw, a uniform, a program and a texture switch
//   [bench] <pass> row-to-end-settle ...  the frames after the end of a row, while its posters arrive
//   [bench] <pass> <scene> SKIP ...       the app was not on the screen the scene needs
//   [bench] earlier: ...                  at a later launch, the lines of the earlier phase
//   [bench] end of phase / finished ...   settings restored
#ifndef NV_BENCH_H
#define NV_BENCH_H

// Settings asks for a run; it starts once the Home owns the remote for a second.
void bench_request(void);
int  bench_active(void);

// Once per frame, with the previous frame's numbers (main.c). Returns an SDL keycode to inject, or 0. Also resumes
// a run that closed the app to change resolution.
int  bench_frame(double frameMs, double drawMs, double drawCpuMs, double swapMs, double fill, int uploads,
                 int textLines, int rects, int progs, int binds);
// Called just before bench_frame with the same frame's split: ms inside the draws' GL calls, ms rasterizing text,
// ms in the other GL points (clips, offscreen targets), ms of the GPU probe's glFinish (0 outside it), uploads.
void bench_frame_detalhe(double glMs, double txtMs, double outMs, double finMs, int uploads);
// The rest of the same frame, for the worst frames' `other`: events (this frame's), texture uploads, updates, the
// clear with its preparation (ambient light, backdrop bakes), the end of the loop after the swap, and the bakes.
void bench_frame_fases(double evMs, double uplMs, double updMs, double clrMs, double postMs, int bakes);
// 1 while the probe pass runs: main.c calls glFinish before the swap and times it.
int  bench_sonda_gpu(void);
#endif
