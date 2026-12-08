// Featured deep picks: random skip= pages from the source catalogues, merged into
// the real catalogue (src/catalogo.c). Fake network: catalogues of several depths,
// one without skip, one empty, one failing.
#include "../src/descoberta.c"
#include <assert.h>
#include <unistd.h>

static const struct { const char *id; int total; } fakes[] = {
  { "deep", 5000 }, { "mid", 700 }, { "small", 60 }, { "noskip", 400 }, { "empty", 0 }, { "broken", -1 } };
static int pedidosRede;
static const char *selecao = "";

char *rede_baixar(const char *url, int segundos) {
  const char *s = strstr(url, "skip=");
  int skip = s ? atoi(s + 5) : 0, c, i;
  size_t cap = 64 * 1024, z;
  char *r;
  (void)segundos;
  __atomic_add_fetch(&pedidosRede, 1, __ATOMIC_RELAXED);
  for (c = 0; c < 6; c++) { char p[32]; snprintf(p, sizeof p, "/movie/%s", fakes[c].id); if (strstr(url, p)) break; }
  assert(c < 6);
  if (fakes[c].total < 0) return NULL;
  r = malloc(cap);
  z = (size_t)snprintf(r, cap, "{\"metas\":[");
  for (i = skip; i < fakes[c].total && i < skip + 100; i++)
    z += (size_t)snprintf(r + z, cap - z, "%s{\"id\":\"tt%d%06d\",\"type\":\"movie\",\"name\":\"%s %d\","
                          "\"poster\":\"http://x/%d_%d.jpg\"}", i > skip ? "," : "", c + 1, i, fakes[c].id, i, c, i);
  snprintf(r + z, cap - z, "]}");
  return r;
}

int ajustes_ocultar_filmes_vistos(void) { return 0; }
int ajustes_ocultar_nao_lancados(void) { return 0; }
int ajustes_idioma(void) { return 0; }
int ajustes_idioma_ingles(void) { return 0; }
int ajustes_fonte_biblioteca(void) { return 0; }
int addons_base_desligada(const char *b) { (void)b; return 0; }
int addons_n(void) { return 0; }
const char *addons_base(int i) { (void)i; return ""; }
const char *addons_nome(int i) { (void)i; return ""; }
void metaprov_duracao(char *s, size_t n) { (void)s; (void)n; }
const char *fil_hero_fonte(void) { return selecao; }
const char *i18n(const char *s) { return s; }
const char *idioma_mes_data(int mes, const char *nomePt) { (void)mes; return nomePt; }
const char *dados_dir(void) { return ""; }
const char *sessao_usuario(void) { return ""; }
int perfis_ativo(void) { return 1; }
int prog_ler(ProgRegistro *saida, int max) { (void)saida; (void)max; return 0; }
void idiomaorig_pedir(const char *id, const char *tipo) { (void)id; (void)tipo; }

static HeroSrc fonte(int c) {
  HeroSrc f;
  memset(&f, 0, sizeof f);
  snprintf(f.base, sizeof f.base, "http://addon.test");
  snprintf(f.tipo, sizeof f.tipo, "movie");
  snprintf(f.id, sizeof f.id, "%s", fakes[c].id);
  f.fonte = cat_chave_hash(fakes[c].id);
  f.paginavel = strcmp(fakes[c].id, "noskip") != 0;
  return f;
}

static int fundo[2];
static int colher(unsigned seed, CatItem *pool, int *req) {
  static HeroPedido p;
  static const int ordem[] = { 3, 4, 5, 2, 1, 0 };   // noskip first, as heroAmostrar orders it
  int i;
  memset(&p, 0, sizeof p);
  p.sessao = nv_perfil_sessao_ler();
  p.ger = heroGer;
  p.seed = seed;
  p.ns = 6;
  for (i = 0; i < 6; i++) p.src[i] = fonte(ordem[i]);
  pedidosRede = 0;
  return heroColher(&p, pool, req, fundo);
}

static int numero(const CatItem *c) { return atoi(c->imdb + 3); }

static void esperar(unsigned rev) {
  int i;
  for (i = 0; i < 500 && cat_revisao_reserva() == rev; i++) usleep(10000);
  assert(cat_revisao_reserva() != rev);
}

int main(void) {
  CatItem *a = malloc(sizeof *a * HERO_POOL_MAX), *b = malloc(sizeof *b * HERO_POOL_MAX);
  int na, nb, req, i, j, fundas = 0, iguais = 0, porFonte[6] = {0};
  heroPausaMs = 0;

  // 1. The draw: a few hundred, deep, unique, bounded, new each launch.
  na = colher(1, a, &req);
  assert(req == pedidosRede && req <= HERO_POOL_REQ);
  assert(na >= 250 && na <= HERO_POOL_MAX);
  assert(fundo[0] > 100 && fundo[1] >= 1000 && fundo[1] < 5000);
  for (i = 0; i < na; i++) {
    porFonte[a[i].imdb[2] - '1']++;
    if (numero(&a[i]) >= 1000) fundas++;
    for (j = i + 1; j < na; j++) assert(strcmp(a[i].imdb, a[j].imdb));
  }
  printf("seed 1: %d picks, %d from position >= 1000, %d requests; deep=%d mid=%d small=%d noskip=%d\n",
         na, fundas, req, porFonte[0], porFonte[1], porFonte[2], porFonte[3]);
  assert(fundas >= 40 && porFonte[1] && porFonte[2] && porFonte[3] && !porFonte[4] && !porFonte[5]);
  for (i = 0; i < na; i++) if (a[i].imdb[2] == '4') assert(numero(&a[i]) < 100);   // no skip: first page only
  nb = colher(2, b, &req);
  assert(req <= HERO_POOL_REQ && nb >= 250);
  for (i = 0; i < na; i++) for (j = 0; j < nb; j++) if (!strcmp(a[i].imdb, b[j].imdb)) { iguais++; break; }
  printf("seed 2: %d picks, %d shared with seed 1\n", nb, iguais);
  assert(iguais < na * 3 / 4);

  // 2. The catalogue: rows keep their indices, no duplicates, survives a rebuild.
  { static CatItem fila[3];
    static CatFileira f;
    unsigned long assin;
    int total;
    for (i = 0; i < 3; i++) fila[i] = a[i];   // titles already published must not enter twice
    for (i = 0; i < 3; i++) fila[i].heroPool = 0;
    snprintf(f.chave, sizeof f.chave, "deep");
    f.n = 3;
    cat_definir_tudo(fila, 3, &f, 1);
    assin = cat_assinatura();
    assert(cat_definir_reserva(a, na) == na - 3 && cat_n() == na);
    assert(!strcmp(cat_item(0)->imdb, fila[0].imdb) && !cat_item(0)->heroPool);
    assert(cat_assinatura() == assin);
    cat_definir_tudo(fila, 2, &f, 1);          // discovery rebuilds the rows
    assert(cat_n() == 2 + na - 3 && cat_item(2)->heroPool);
    assert(cat_definir_reserva(b, nb) > 0);    // a new draw replaces the old one
    total = cat_n();
    assert(total <= 2 + nb);
    cat_definir_tudo(NULL, 0, NULL, 0);        // profile switch / logout
    assert(cat_n() == 0);
  }

  // 3. The launcher and its thread: only the selected catalogue, once per selection.
  { static CatItem um;
    static CatFileira f;
    unsigned rev;
    snprintf(um.imdb, sizeof um.imdb, "tt0000001");
    f.n = 1;
    for (i = 0; i < 2; i++) {
      Decl *d = &declsMontagem[i];
      snprintf(d->chave, sizeof d->chave, "%s", fakes[i].id);
      snprintf(d->base, sizeof d->base, "http://addon.test");
      snprintf(d->tipo, sizeof d->tipo, "movie");
      snprintf(d->id, sizeof d->id, "%s", fakes[i].id);
      d->paginavel = 1;
    }
    nDeclsMontagem = 2;
    heroDeclsSessao = nv_perfil_sessao_ler();
    cat_definir_tudo(&um, 1, &f, 1);
    selecao = "mid";
    rev = cat_revisao_reserva();
    heroAmostrar();
    esperar(rev);
    assert(cat_n() > 200);
    for (i = 1; i < cat_n(); i++) assert(cat_item(i)->heroPool == cat_chave_hash("mid"));
    pedidosRede = 0;
    heroAmostrar();                            // same selection: no second draw
    filsMontadas[0] = f; nFileirasMontadas = 1; // nor when the rows or catalogues change
    nDeclsMontagem = 1;
    heroAmostrar();
    usleep(50000);
    assert(!pedidosRede);
  }
  free(a); free(b);
  puts("destaque_sorteio: ok");
  return 0;
}
