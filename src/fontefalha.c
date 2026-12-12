#define _POSIX_C_SOURCE 200809L
#include "fontefalha.h"
#include <ctype.h>
#include <errno.h>
#include <inttypes.h>
#include <stdint.h>
#include <stdio.h>
#include <pthread.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/stat.h>

static FonteFalhaConfig configuracao;
static char diretorio[1024];
static char arquivoAtivo[128] = "fontefalha.txt";
static int iniciada;
static pthread_mutex_t configTrava = PTHREAD_MUTEX_INITIALIZER;
static const char *const filtroChaves[FONTEFILTRO_N] = {
  "filtro_resolucao", "filtro_qualidade", "filtro_visual", "filtro_audio",
  "filtro_canais", "filtro_encode", "filtro_linguas"
};

static int hexDigito(unsigned char c) {
  if (c >= '0' && c <= '9') return c - '0';
  if (c >= 'a' && c <= 'f') return c - 'a' + 10;
  if (c >= 'A' && c <= 'F') return c - 'A' + 10;
  return -1;
}
static int filtroMascara(const char *texto, uint64_t *saida) {
  size_t n = strlen(texto);
  if (!n || n > 16) return 0;
  uint64_t v = 0;
  for (size_t i = 0; i < n; i++) {
    int d = hexDigito((unsigned char)texto[i]);
    if (d < 0) return 0;
    v = (v << 4) | (unsigned)d;
  }
  *saida = v; return 1;
}
static int filtroMaximo(const char *texto, unsigned *saida) {
  if (!*texto) return 0;
  unsigned v = 0;
  for (const unsigned char *p = (const unsigned char *)texto; *p; p++) {
    if (*p < '0' || *p > '9') return 0;
    v = v * 10 + *p - '0';
    if (v > FONTEFILTRO_MAX_GB) return 0;
  }
  *saida = v; return 1;
}
static int filtroGruposLer(const char *texto, char *saida, size_t n) {
  if (!strcmp(texto, "-")) { saida[0] = 0; return 1; }
  size_t l = strlen(texto);
  if (!l || (l & 1) || l / 2 >= n) return 0;
  char grupos[sizeof ((FonteFiltroConfig *)0)->grupos] = {0};
  for (size_t i = 0; i < l; i += 2) {
    int a = hexDigito((unsigned char)texto[i]), b = hexDigito((unsigned char)texto[i + 1]);
    if (a < 0 || b < 0) return 0;
    unsigned c = (unsigned)(a * 16 + b);
    if (c < 32 || c >= 127) return 0;
    grupos[i / 2] = (char)c;
  }
  return fontefiltro_grupos_normalizar(grupos, saida, (unsigned)n);
}

static void padrao(FonteFalhaConfig *c) {
  memset(c, 0, sizeof *c);
  for (int i = 0; i < 4; i++) { c->ordem[i] = i; c->limites[i] = 3; }
  c->addons = 1;   // Nuvio_GO: trocar de add-on ao falhar e fixo; provedores (debrid) nao entram nesta versao
}
static void iniciar(void) {
  pthread_mutex_lock(&configTrava);
  if (!iniciada) { padrao(&configuracao); iniciada = 1; }
  pthread_mutex_unlock(&configTrava);
}
static int limiteVale(int n) { return n >= 1 && n <= FONTEFALHA_MAX_LINKS; }
static int chaveVale(const char *s) {
  if (!s || strlen(s) != 32) return 0;
  for (int i = 0; i < 32; i++) if (!isxdigit((unsigned char)s[i])) return 0;
  return 1;
}
static int ordemVale(const int *o) {
  unsigned v = 0;
  for (int i = 0; i < 4; i++) {
    if (o[i] < 0 || o[i] >= 4 || (v & (1u << o[i]))) return 0;
    v |= 1u << o[i];
  }
  return v == 15;
}
static int addonIndice(const FonteFalhaConfig *c, const char *chave) {
  if (!chave) return -1;
  for (int i = 0; i < c->nAddons; i++) if (!strcmp(c->addon[i].chave, chave)) return i;
  return -1;
}
static int addonAdicionar(FonteFalhaConfig *c, const char *chave) {
  int i = addonIndice(c, chave);
  if (i >= 0) return i;
  if (!chaveVale(chave) || c->nAddons >= FONTEFALHA_MAX_ADDONS) return -1;
  i = c->nAddons++;
  snprintf(c->addon[i].chave, sizeof c->addon[i].chave, "%s", chave);
  c->addon[i].limite = FONTEFALHA_LINKS_ADDON;
  return i;
}
static int nomeVale(const char *nome) {
  if (!nome || !*nome || strlen(nome) >= sizeof arquivoAtivo || nome[0] == '.') return 0;
  for (const unsigned char *p = (const unsigned char *)nome; *p; p++)
    if (!isalnum(*p) && *p != '-' && *p != '_' && *p != '.') return 0;
  return 1;
}
static int caminhoNome(char *dst, size_t n, const char *nome, const char *sufixo) {
  if (!diretorio[0] || !nomeVale(nome)) return 0;
  int r = snprintf(dst, n, "%s/%s%s", diretorio, nome, sufixo);
  return r >= 0 && (size_t)r < n;
}
void fontefalha_dir(const char *dir) {
  diretorio[0] = 0;
  if (dir && strlen(dir) < sizeof diretorio) strcpy(diretorio, dir);
  snprintf(arquivoAtivo, sizeof arquivoAtivo, "fontefalha.txt");
  fontefalha_config_ler();
}
static void lerArquivo(const char *arquivo, FonteFalhaConfig *saida) {
  FonteFalhaConfig c;
  char nome[1100], linha[1200], k[40], valor[1100], extra;
  int filtroInvalido = 0;
  padrao(&c);
  FILE *f = caminhoNome(nome, sizeof nome, arquivo, "") ? fopen(nome, "r") : NULL;
  if (f) {
    while (fgets(linha, sizeof linha, f)) {
      int a, b, d, e;
      // Nao deixar o restante de uma linha enorme virar uma nova preferencia.
      if (!strchr(linha, '\n') && !feof(f)) {
        int ch; while ((ch = fgetc(f)) != '\n' && ch != EOF) {}
        if (!strncmp(linha, "filtro_", 7)) filtroInvalido = 1;
        continue;
      }
      if (sscanf(linha, "%39s", k) == 1 && !strncmp(k, "filtro_", 7)) {
        int categoria = -1;
        for (int i = 0; i < FONTEFILTRO_N; i++) if (!strcmp(k, filtroChaves[i])) categoria = i;
        if (categoria >= 0 || !strcmp(k, "filtro_maxgb") || !strcmp(k, "filtro_grupos")) {
          int ok = sscanf(linha, "%39s %1099s %c", k, valor, &extra) == 2;
          if (ok && categoria >= 0) ok = filtroMascara(valor, &c.filtro.excluir[categoria]);
          else if (ok && !strcmp(k, "filtro_maxgb")) ok = filtroMaximo(valor, &c.filtro.maxGB);
          else if (ok) ok = filtroGruposLer(valor, c.filtro.grupos, sizeof c.filtro.grupos);
          if (!ok) filtroInvalido = 1;
        }
        continue;
      }
      if (sscanf(linha, "provedores %d %c", &a, &extra) == 1 && (a == 0 || a == 1)) c.provedores = a;
      else if (sscanf(linha, "addons %d %c", &a, &extra) == 1 && (a == 0 || a == 1)) c.addons = a;
      else if (sscanf(linha, "ordem %d %d %d %d %c", &a, &b, &d, &e, &extra) == 4) {
        int o[4] = {a, b, d, e}; if (ordemVale(o)) memcpy(c.ordem, o, sizeof o);
      } else if (sscanf(linha, "limites %d %d %d %d %c", &a, &b, &d, &e, &extra) == 4) {
        int l[4] = {a, b, d, e};
        if (limiteVale(a) && limiteVale(b) && limiteVale(d) && limiteVale(e)) memcpy(c.limites, l, sizeof l);
      } else if (sscanf(linha, "addon %39s %d %c", k, &a, &extra) == 2 && limiteVale(a)) {
        int i = addonAdicionar(&c, k); if (i >= 0) c.addon[i].limite = a;
      }
    }
    fclose(f);
  }
  // Nuvio_GO (dono): as opcoes sairam da tela e valem fixas, mesmo com arquivo antigo.
  c.provedores = 0; c.addons = 1;
  for (int i = 0; i < c.nAddons; i++) c.addon[i].limite = FONTEFALHA_LINKS_ADDON;
  // Filtros invalidos nao apagam a ordem/limites desta copia.
  if (filtroInvalido || !fontefiltro_config_validar(&c.filtro)) memset(&c.filtro, 0, sizeof c.filtro);
  *saida = c;
}
void fontefalha_config_ler(void) {
  FonteFalhaConfig c;
  lerArquivo(arquivoAtivo, &c);
  pthread_mutex_lock(&configTrava);
  configuracao = c; iniciada = 1;
  pthread_mutex_unlock(&configTrava);
}
static int gravarArquivo(const FonteFalhaConfig *c, const char *arquivo) {
  char nome[1100], temp[1120];
  if (!caminhoNome(nome, sizeof nome, arquivo, "") ||
      !caminhoNome(temp, sizeof temp, arquivo, ".tmp.XXXXXX")) return 0;
  int fd = mkstemp(temp);
  if (fd < 0) return 0;
  FILE *f = fdopen(fd, "w");
  if (!f) { close(fd); unlink(temp); return 0; }
  int ok = fprintf(f, "versao 1\nprovedores %d\naddons %d\nordem %d %d %d %d\nlimites %d %d %d %d\n",
                   c->provedores, c->addons, c->ordem[0], c->ordem[1], c->ordem[2], c->ordem[3],
                   c->limites[0], c->limites[1], c->limites[2], c->limites[3]) >= 0;
  for (int i = 0; i < c->nAddons && ok; i++)
    ok = fprintf(f, "addon %s %d\n", c->addon[i].chave, c->addon[i].limite) >= 0;
  for (int i = 0; i < FONTEFILTRO_N && ok; i++)
    ok = fprintf(f, "%s %016" PRIx64 "\n", filtroChaves[i], c->filtro.excluir[i]) >= 0;
  if (ok) ok = fprintf(f, "filtro_maxgb %u\nfiltro_grupos ", c->filtro.maxGB) >= 0;
  if (ok && !c->filtro.grupos[0]) ok = fputc('-', f) != EOF;
  for (const unsigned char *p = (const unsigned char *)c->filtro.grupos; ok && *p; p++)
    ok = fprintf(f, "%02x", (unsigned)*p) >= 0;
  if (ok) ok = fputc('\n', f) != EOF;
  if (ok) ok = fflush(f) == 0 && fsync(fd) == 0;
  if (fclose(f) != 0) ok = 0;
  if (ok) ok = rename(temp, nome) == 0;
  if (!ok) unlink(temp);
  return ok;
}
int fontefalha_preparar_privado(const char *arquivo) {
  char nome[1100];
  struct stat st;
  FonteFalhaConfig compartilhada;
  if (!caminhoNome(nome, sizeof nome, arquivo, "")) return 0;
  // Uma copia existente, mesmo vazia, pertence a este perfil. Nao substitui-la
  // por causa de erro de leitura ou por uma configuracao de outro perfil.
  if (lstat(nome, &st) == 0) return S_ISREG(st.st_mode);
  if (errno != ENOENT) return 0;
  lerArquivo("fontefalha.txt", &compartilhada);
  return gravarArquivo(&compartilhada, arquivo);
}
int fontefalha_arquivo(const char *arquivo) {
  if (!nomeVale(arquivo) || !diretorio[0]) return 0;
  snprintf(arquivoAtivo, sizeof arquivoAtivo, "%s", arquivo);
  fontefalha_config_ler();
  return 1;
}
static int publicar(const FonteFalhaConfig *c) {
  if (!gravarArquivo(c, arquivoAtivo)) return 0;
  pthread_mutex_lock(&configTrava);
  configuracao = *c;
  pthread_mutex_unlock(&configTrava);
  return 1;
}
void fontefalha_config(FonteFalhaConfig *c) {
  iniciar();
  pthread_mutex_lock(&configTrava);
  if (c) *c = configuracao;
  pthread_mutex_unlock(&configTrava);
}
int fontefalha_provedores(void) { FonteFalhaConfig c; fontefalha_config(&c); return c.provedores; }
int fontefalha_addons(void) { FonteFalhaConfig c; fontefalha_config(&c); return c.addons; }
void fontefalha_filtro(FonteFiltroConfig *c) {
  iniciar();
  pthread_mutex_lock(&configTrava);
  if (c) *c = configuracao.filtro;
  pthread_mutex_unlock(&configTrava);
}
int fontefalha_filtro_ativo(void) {
  FonteFiltroConfig filtro;
  fontefalha_filtro(&filtro);
  for (int i = 0; i < FONTEFILTRO_N; i++) if (filtro.excluir[i]) return 1;
  return filtro.maxGB != 0 || filtro.grupos[0] != 0;
}
int fontefalha_filtro_definir(const FonteFiltroConfig *filtro) {
  iniciar();
  if (!filtro || !memchr(filtro->grupos, 0, sizeof filtro->grupos)) return 0;
  FonteFiltroConfig novo = {0};
  memcpy(novo.excluir, filtro->excluir, sizeof novo.excluir); novo.maxGB = filtro->maxGB;
  if (!fontefiltro_grupos_normalizar(filtro->grupos, novo.grupos, sizeof novo.grupos) ||
      !fontefiltro_config_validar(&novo)) return 0;
  FonteFalhaConfig c; fontefalha_config(&c); c.filtro = novo;
  return publicar(&c);
}
int fontefalha_definir_provedores(int sim) {
  iniciar(); FonteFalhaConfig c; fontefalha_config(&c); c.provedores = !!sim; return publicar(&c);
}
int fontefalha_definir_addons(int sim) {
  iniciar(); FonteFalhaConfig c; fontefalha_config(&c); c.addons = !!sim; return publicar(&c);
}
int fontefalha_provedor_posicao(int s) {
  FonteFalhaConfig c; fontefalha_config(&c);
  for (int i = 0; i < 4; i++) if (c.ordem[i] == s) return i;
  return -1;
}
int fontefalha_provedor_limite(int s) { FonteFalhaConfig c; fontefalha_config(&c); return s >= 0 && s < 4 ? c.limites[s] : 3; }
int fontefalha_provedor_mover(int s, int delta) {
  iniciar(); int i = fontefalha_provedor_posicao(s), j = i + delta;
  if ((delta != -1 && delta != 1) || i < 0 || j < 0 || j >= 4) return 0;
  FonteFalhaConfig c; fontefalha_config(&c);
  c.ordem[i] = c.ordem[j]; c.ordem[j] = s;
  return publicar(&c);
}
int fontefalha_provedor_definir_limite(int s, int l) {
  iniciar(); if (s < 0 || s >= 4 || !limiteVale(l)) return 0;
  FonteFalhaConfig c; fontefalha_config(&c); c.limites[s] = l; return publicar(&c);
}
void fontefalha_addon_chave(const char *base, char *dst, unsigned n) {
  uint64_t a = UINT64_C(14695981039346656037), b = UINT64_C(7809847782465536322);
  if (!dst || !n) return;
  if (!base || !*base) { dst[0] = 0; return; }
  for (const unsigned char *p = (const unsigned char *)base; *p; p++) {
    a = (a ^ *p) * UINT64_C(1099511628211);
    b = (b ^ *p) * UINT64_C(14029467366897019727);
  }
  snprintf(dst, n, "%016llx%016llx", (unsigned long long)a, (unsigned long long)b);
}
void fontefalha_addons_registrar(const char *const *chaves, int n) {
  iniciar(); if (!chaves) return;
  pthread_mutex_lock(&configTrava);
  for (int i = 0; i < n; i++) addonAdicionar(&configuracao, chaves[i]);
  pthread_mutex_unlock(&configTrava);
}
int fontefalha_addon_posicao(const char *chave) { FonteFalhaConfig c; fontefalha_config(&c); return addonIndice(&c, chave); }
int fontefalha_addon_limite(const char *chave) {
  FonteFalhaConfig c; fontefalha_config(&c); int i = addonIndice(&c, chave); return i >= 0 ? c.addon[i].limite : 3;
}
int fontefalha_addon_mover(const char *chave, int delta) {
  FonteFalhaConfig c; fontefalha_config(&c); int i = addonIndice(&c, chave);
  if (!delta || delta <= -c.nAddons || delta >= c.nAddons || i < 0) return 0;
  int j = i + delta;
  if (j < 0 || j >= c.nAddons) return 0;
  FonteFalhaAddon a = c.addon[i]; c.addon[i] = c.addon[j]; c.addon[j] = a;
  return publicar(&c);
}
int fontefalha_addon_definir_limite(const char *chave, int l) {
  iniciar(); if (!limiteVale(l)) return 0;
  FonteFalhaConfig c; fontefalha_config(&c); int i = addonAdicionar(&c, chave);
  if (i < 0) return 0;
  c.addon[i].limite = l; return publicar(&c);
}
