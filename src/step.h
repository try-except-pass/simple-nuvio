// Which part of a frame's update was the slowest, for the log line of a slow frame ("[quadro] ... slowest-step=").
// step("x") goes after a part: the time since the last mark is its. Drawing thread only, a clock read per mark.
#ifndef NV_STEP_H
#define NV_STEP_H
void step_reset(void);
void step(const char *name);
const char *step_worst(double *ms);
#endif
