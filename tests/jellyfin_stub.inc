// Shared stubs for tests that link descoberta.c / app.c in isolation.
#ifndef NV_JELLYFIN_STUB_INC
#define NV_JELLYFIN_STUB_INC
#include "catalogo.h"
#include "addons.h"
#include <stdint.h>

// Isolated discovery fixtures do not retry account writes; real modules override.
__attribute__((weak)) int contapend_reenviar(void) { return 0; }

#ifndef NV_TEST_SERVIDORES_APENAS
// Mach-O weak_import em descoberta.c: fixtures isolados precisam de definicoes
// fortes para linkar no macOS (ver perfisessao.h).
#ifndef NV_TEST_SESSAO_PROPRIA
uint64_t perfis_sessao_geracao(void) { return 0; }
int perfis_sessao_atual(uint64_t g) { (void)g; return 1; }
int perfis_sessao_travar(uint64_t g) { (void)g; return 1; }
void perfis_sessao_destravar(void) {}
#endif
#ifndef NV_TEST_ADDONS_PROPRIOS
int addons_copiar_identidades(AddonIdentidade *a, int m, unsigned v, int p) {
  (void)a; (void)m; (void)v; (void)p; return -1; }
int addons_travar_lista(unsigned v, int p) { (void)v; (void)p; return 0; }
void addons_destravar_lista(void) {}
int fil_podar_catalogos_de(const char *const *i, const char *const *b, int n, int p, unsigned v) {
  (void)i; (void)b; (void)n; (void)p; (void)v; return 0; }
#endif
#ifndef NV_TEST_SOCIAL_PROPRIO
extern int trakt_enfeitar_lote(CatItem *, int) __attribute__((weak));
extern int recomenda_social_mesclar(CatItem *, int, int) __attribute__((weak));
int trakt_enfeitar_lote_sessao(CatItem *s, int n, uint64_t sessao) {
  (void)sessao;
  return trakt_enfeitar_lote ? trakt_enfeitar_lote(s, n) : n;
}
int recomenda_social_mesclar_sessao(CatItem *i, int nTrakt, int max, uint64_t sessao) {
  (void)sessao;
  return recomenda_social_mesclar ? recomenda_social_mesclar(i, nTrakt, max) : nTrakt;
}
#endif
#endif
#endif
