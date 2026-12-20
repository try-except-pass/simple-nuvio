#ifndef NV_ATUALIZACAO_REGRAS_H
#define NV_ATUALIZACAO_REGRAS_H
// The updater's decisions, pure (tests/logic/test_update.c): which version is newer, which attachment of the
// release is this app's, and whether it may be installed.
#include <stdlib.h>
#include <string.h>

#define AT_REPO   "try-except-pass/nuvio-native-legacy-PT-PT"
#define AT_PAGINA "https://github.com/" AT_REPO "/releases"
#define AT_BASE   AT_PAGINA "/download/"

// O .ipk DENTRO DE assets[]. textoJson acha a PRIMEIRA ocorrencia de uma chave
// e serve para "tag_name"/"body", que sao da raiz; aqui a chave se repete uma
// vez por anexo (o .ipk e o .wgt) e o que decide e o SUFIXO. Por isso o laco:
// varre todas as ocorrencias e fica com a que termina em ".ipk".
// SUFIXO DO ANEXO QUE ESTA BUILD DEVE BAIXAR.
//
// Desde a v1.1.0 a release traz DOIS .ipk — o normal e o "-highcache", que so
// muda o teto de textura (NV_TEX_MB_FIXO). O id do pacote e a versao sao
// IGUAIS nos dois, entao instalar um por cima do outro troca a variante sem
// dizer nada.
//
// E era isso que acontecia: acharIpk devolvia o PRIMEIRO anexo terminado em
// ".ipk", e o GitHub lista em ordem alfabetica, onde "_arm-highcache.ipk" vem
// antes de "_arm.ipk" ('-' e menor que '.'). Ou seja, "Atualizar agora"
// instalava a highcache em TODA LG, inclusive em quem nunca a escolheu.
//
// DOIS NOMES POR VARIANTE, desde 20/09/2026. As releases 1.3.1 e 1.3.2 subiram
// os anexos como "NuvioTV-1.3.N-webos.ipk" / "-webos-highcache.ipk" — nome
// mais legivel, mas "-webos.ipk" nao termina em "_arm.ipk", entao toda LG
// normal ficou SEM o botao "Atualizar agora" por duas versoes (a highcache
// nao sentiu: "-webos-highcache.ipk" ainda termina em "-highcache.ipk"). A
// 1.3.3 volta ao nome de contrato, e este codigo passa a aceitar os dois para
// o proximo nome bonito nao quebrar de novo. A regra que nao muda: a normal
// NUNCA casa com um nome que tenha "highcache".
//
// APOSENTADA NA 2.0.5. A build de cache grande (NV_TEX_MB_FIXO) tambem pega o
// .ipk NORMAL: a 2.0.5 e a ultima highcache, e quem a instalou sai dela no
// proximo "Atualizar agora". O teto de 300 MB vem da Ajustes > Memória para
// imagens (migracao unica em ajustes.c). A highcache continua sendo empacotada
// na 2.0.5 so para essa migracao chegar a quem a usa.
#define AT_SUFIXO "_arm.ipk"
#define AT_SUFIXO2 "-webos.ipk"

static inline int terminaEm(const char *s, size_t n, const char *sufixo) {
  size_t k = strlen(sufixo);
  if (n >= k && !strncmp(s + n - k, sufixo, k)) return 1;
  k = strlen(AT_SUFIXO2);
  return n >= k && !strncmp(s + n - k, AT_SUFIXO2, k);
}

// O sha256 hex do anexo cuja browser_download_url comeca em `ini`. O campo
// `digest` vem ANTES do browser_download_url dentro do mesmo anexo (ordem do
// JSON do GitHub: ... size, digest, download_count, ..., browser_download_url),
// entao a busca e PARA TRAS a partir da url — ir para frente pegaria o digest do
// anexo SEGUINTE. Escreve "" quando o anexo nao tem digest.
static inline void hashAntesDe(const char *corpo, const char *ini, char *hash, size_t tamHash) {
  const char *d = NULL, *q = corpo;
  if (!hash || !tamHash) return;
  hash[0] = 0;
  while (q < ini) {
    const char *r = strstr(q, "\"digest\":");
    if (!r || r > ini) break;
    d = r; q = r + 8;
  }
  if (!d) return;
  d = strchr(d + 8, '"');
  if (!d) return;
  d++;
  if (!strncmp(d, "sha256:", 7)) d += 7;   // so o hex interessa
  { const char *e = strchr(d, '"');
    if (e && (size_t)(e - d) < tamHash) { memcpy(hash, d, (size_t)(e - d)); hash[e - d] = 0; } }
}

// `sufixo` obrigatorio. NAO ha reserva para "qualquer .ipk": uma release sem o
// anexo desta variante e motivo para NAO oferecer o botao e mandar a pessoa
// para a pagina — trocar de variante calada e justamente o defeito.
static inline int acharIpk(const char *corpo, char *dst, size_t tam,
                   char *hash, size_t tamHash, const char *sufixo) {
  const char *p = corpo;
  const char *chave = "\"browser_download_url\":";
  dst[0] = 0;
  if (hash && tamHash) hash[0] = 0;
  while ((p = strstr(p, chave)) != NULL) {
    const char *ini;
    size_t n;
    p += strlen(chave);
    while (*p == ' ') p++;
    if (*p != '"') continue;
    ini = ++p;
    while (*p && *p != '"') p++;
    n = (size_t)(p - ini);
    if (n > 4 && n < tam && terminaEm(ini, n, sufixo)) {
      memcpy(dst, ini, n); dst[n] = 0;
      // O SHA-256 DO MESMO ANEXO, e ele e obrigatorio na pratica: sem ele o
      // instalador do Homebrew Channel compara o hash calculado contra
      // `undefined` e responde `returnValue: false` com "Invalid file
      // checksum" — MEDIDO na C9, e o arquivo ate chegou a ser instalado, o
      // que e pior: sucesso reportado como falha.
      hashAntesDe(corpo, ini, hash, tamHash);
      return 1;
    }
  }
  return 0;
}

// "1.0.54" > "1.0.53"? Number by number; what is not a number counts as 0.
static inline int maisNova(const char *a, const char *b) {
  while (*a || *b) {
    long na = strtol(a, (char **)&a, 10), nb = strtol(b, (char **)&b, 10);
    if (na != nb) return na > nb;
    if (*a == '.') a++;
    if (*b == '.') b++;
    if (!*a && !*b) break;
    if ((*a && *a != '.' && (*a < '0' || *a > '9')) ||
        (*b && *b != '.' && (*b < '0' || *b > '9'))) break;
  }
  return 0;
}

// rede.c does not check certificates (old TVs cannot), so the release reply can be forged, and the address ends
// up inside a shell command and then gets installed: only this repository's release files, plain characters and a
// real sha256 pass.
static inline int anexoConfiavel(const char *url, const char *hash) {
  static const char OK[] = "abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789._-/:";
  return !strncmp(url, AT_BASE, sizeof AT_BASE - 1) && !strstr(url, "..") && strspn(url, OK) == strlen(url) &&
         strlen(hash) == 64 && strspn(hash, "0123456789abcdef") == 64;
}

#endif
