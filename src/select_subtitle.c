#include "select.h"
#include <string.h>

void sel_subtitle(const SelSubIn *in, SelSubOut *out) { (void)in; memset(out, 0, sizeof *out); out->index = -2; }
