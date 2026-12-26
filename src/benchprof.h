#ifndef NV_BENCHPROF_H
#define NV_BENCHPROF_H
// WHERE THE DRAWING THREAD WAS DURING A LATE FRAME (smoothness test only). Every millisecond a signal notes the address
// it is at and the callers found on its stack; for the worst frames the notes go to the log as offsets into the
// program, to be named on the PC: add __executable_start (0x10000) and look it up in `nm -n nuvio-proto`, from the released
// package (it keeps its symbols).
void benchprof_start(void);   // from the drawing thread
void benchprof_stop(void);
int  benchprof_mark(void);    // position now; two of them delimit a frame
#define BENCHPROF_KEEP 48     // notes kept of one frame (its end)
typedef struct { unsigned long at[5]; } BenchNote;   // the address, then the callers
// Cheap: only copies. The naming (benchprof_text) can take milliseconds and waits for the end of the scene.
int  benchprof_copy(int from, int to, BenchNote dst[BENCHPROF_KEEP]);
// The notes as text: "3x1a2b<3c4d<5e6f" = 3 in a row at 1a2b, called from 3c4d, called from 5e6f.
void benchprof_text(const BenchNote *v, int n, char *dst, int cap);
#endif
