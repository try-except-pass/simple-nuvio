#include "select.h"
#include <string.h>

int sel_stream_level(const SelContext *c, int i, int *exact) { (void)c; (void)i; if (exact) *exact = 0; return 0; }
int sel_stream_audio(const SelContext *c, int i) { (void)c; (void)i; return -2; }
int sel_forced_only(const SelContext *c) { (void)c; return -1; }
void sel_source(const SelSourceIn *in, SelSourceOut *out) { (void)in; memset(out, 0, sizeof *out); out->action = -1; out->index = -2; }
