// WHICH AUDIO LANGUAGE A SOURCE'S TEXT CLAIMS (name, description, file name).
// Pure: no network, no SDL.
#ifndef NV_FONTENOTA_H
#define NV_FONTENOTA_H

// Idioma em relacao a preferencia: 0 sem dado (ou outro idioma), 1 dual/multi
// sem dizer quais, 2 o idioma pedido esta escrito.
enum { FN_IDIOMA_NADA = 0, FN_IDIOMA_DUAL = 1, FN_IDIOMA_EXPLICITO = 2 };
int fontenota_idioma(const char *texto, const char *pref);   // FN_IDIOMA_*

#endif
