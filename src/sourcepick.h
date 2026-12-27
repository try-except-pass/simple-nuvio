// The app's side of the source selector (select.h): what the checks found out
// about each stream of this playback, and the checks themselves. It decides
// nothing; sel_source does.
#ifndef NV_SOURCEPICK_H
#define NV_SOURCEPICK_H
#include "select.h"
#include "othertitle.h"
#include "streams.h"
#include <stdint.h>

// A stream as the selector sees it, before any check.
void sourcepick_map(const Stream *s, SelStream *out);

// Main thread.
// What is about to play, said before sourcepick_begin. The streams left by holding OK are remembered under `target`,
// the id sent to the add-ons, while the app is open (R25). `want` tells another title's file by its name (R26).
void sourcepick_about(const char *target, const TitleWanted *want);
void sourcepick_trust(int i);             // the person picked this very file before: its name is not questioned
// New playback: forget results, switch, deadline and hand pick. The remembered
// stream of the title (R23) and the next-episode one (R24), -1 = none.
void sourcepick_begin(int remembered, int preferred);
void sourcepick_manual(int i);            // picked by hand (R5)
void sourcepick_sub_manual(void);         // a subtitle picked by hand: keep the stream (R5)
void sourcepick_failed(int i);            // dead link or provider failure (R3)
void sourcepick_playing(int i);           // it played
void sourcepick_duration(int i, long ms); // length of the video that opened
// Runs the selector over the list as it is now. current -1 = nothing playing.
void sourcepick_decide(int current, int runtimeSec, SelSourceOut *out);
// The person asked for another stream (R25): the one to play, or SEL_KEEP when there is none. Changes nothing until
// sourcepick_left says the current one was left for it.
void sourcepick_next(int current, int runtimeSec, SelSourceOut *out);
void sourcepick_left(int current);
void sourcepick_applied(const SelSourceOut *out);   // its PLAY, SWITCH or RETRY was carried out
void sourcepick_check(const int *index, int n);     // start the checks it asked for
int  sourcepick_changed(void);            // 1 = new check results, or the time limit was reached
void sourcepick_stop(void);               // stop the checks

// Add-on subtitle seen to sync with stream i. 0 = none.
int sourcepick_synced_subs(int i, uint64_t *hash, int max);
#endif
