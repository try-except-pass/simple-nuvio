#include "legauto.h"
#include <stdio.h>

// O arquivo que toca: o nome declarado pela fonte (behaviorHints.filename), que
// o app.c informa; o URL de debrid/torrent quase nunca carrega o nome do release.
static char fonteNome[512];
void legauto_fonte(const char *arquivo) { snprintf(fonteNome, sizeof fonteNome, "%s", arquivo ? arquivo : ""); }
const char *legauto_midia(const char *url) { return fonteNome[0] ? fonteNome : url; }
