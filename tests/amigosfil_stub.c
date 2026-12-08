// Weak doubles for tests that link home.c with a short source list (home.sh,
// homepos.sh, cwordem.sh...). The file name is historical: the friends row is gone.
// Account row projection belongs to separate integration tests. A strong
// implementation overrides this double in tests/colfileiras_home.c.
__attribute__((weak)) void colfileiras_sincronizar(void) {}
__attribute__((weak)) void selospacote_conta_do_blob(const char *blob) { (void)blob; }
__attribute__((weak)) int selospacote_n(void) { return 0; }
// home.c reads the touch long-press flag; ponteiro.c is not linked into these tests.
__attribute__((weak)) int ponteiro_ok_longo(void) { return 0; }
