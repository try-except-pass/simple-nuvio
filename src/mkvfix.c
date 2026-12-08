// Ver mkvfix.h para o porque.
#include "mkvfix.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define ID_EBML     0x1A45DFA3u
#define ID_SEGMENT  0x18538067u
#define ID_SEEKHEAD 0x114D9B74u
#define ID_SEEK     0x4DBBu
#define ID_SEEKID   0x53ABu
#define ID_SEEKPOS  0x53ACu
#define ID_VOID     0xECu
#define ID_CUES     0x1C53BB6Bu

// ---- EBML ------------------------------------------------------------------
static int largura(unsigned char b) { int w = 1; unsigned char m = 0x80; while (w <= 8 && !(b & m)) { m >>= 1; w++; } return w; }
static uint32_t lerId(const unsigned char *p, long resta, int *usou) {
  int w; uint32_t v = 0;
  if (resta < 1) return 0;
  w = largura(p[0]);
  if (w > 4 || w > resta) return 0;
  for (int i = 0; i < w; i++) v = (v << 8) | p[i];
  *usou = w; return v;
}
// -1 = tamanho desconhecido, -2 = invalido.
static int64_t lerTam(const unsigned char *p, long resta, int *usou) {
  int w, todos = 1; uint64_t v;
  if (resta < 1) return -2;
  w = largura(p[0]);
  if (w > 8 || w > resta) return -2;
  v = p[0] & (0xFF >> w);
  if (v != (uint64_t)(0xFFu >> w)) todos = 0;
  for (int i = 1; i < w; i++) { v = (v << 8) | p[i]; if (p[i] != 0xFF) todos = 0; }
  *usou = w;
  if (todos) return -1;
  return v > (uint64_t)INT64_MAX ? -2 : (int64_t)v;
}
static uint64_t lerUint(const unsigned char *p, int64_t n) {
  uint64_t v = 0;
  for (int64_t i = 0; i < n && i < 8; i++) v = (v << 8) | p[i];
  return v;
}

int mkvfix_ler_seekhead(const unsigned char *b, long n, uint32_t *id, int64_t *pos, int max) {
  int ui = 0, us = 0, k = 0;
  int64_t s, o;
  if (lerId(b, n, &ui) != ID_SEEKHEAD) return -1;
  s = lerTam(b + ui, n - ui, &us);
  if (s < 0 || ui + us + s > n) return -1;
  b += ui + us; o = 0;
  while (o < s) {
    int a = 0, c = 0;
    uint32_t i2 = lerId(b + o, (long)(s - o), &a);
    int64_t s2;
    if (!i2) break;
    s2 = lerTam(b + o + a, (long)(s - o - a), &c);
    if (s2 < 0 || o + a + c + s2 > s) break;
    if (i2 == ID_SEEK && k < max) {
      const unsigned char *v = b + o + a + c;
      int64_t q = 0, p = -1; uint32_t alvo = 0;
      while (q < s2) {
        int x = 0, y = 0;
        uint32_t i3 = lerId(v + q, (long)(s2 - q), &x);
        int64_t s3;
        if (!i3) break;
        s3 = lerTam(v + q + x, (long)(s2 - q - x), &y);
        if (s3 < 0 || q + x + y + s3 > s2) break;
        if (i3 == ID_SEEKID) alvo = (uint32_t)lerUint(v + q + x + y, s3);
        else if (i3 == ID_SEEKPOS && s3 <= 8) p = (int64_t)lerUint(v + q + x + y, s3);
        q += x + y + s3;
      }
      if (alvo && p >= 0) { id[k] = alvo; pos[k] = p; k++; }
    }
    o += a + c + s2;
  }
  return k;
}

int mkvfix_ler_inicio(const unsigned char *b, long n, MkvfixCab *c) {
  int ui = 0, us = 0;
  int64_t s, o;
  memset(c, 0, sizeof *c);
  c->regiao = -1;
  if (lerId(b, n, &ui) != ID_EBML) return 0;
  s = lerTam(b + ui, n - ui, &us);
  if (s < 0 || ui + us + s > n) return 0;
  o = ui + us + s;
  if (lerId(b + o, (long)(n - o), &ui) != ID_SEGMENT) return 0;
  s = lerTam(b + o + ui, (long)(n - o - ui), &us);
  if (s == -2) return 0;
  c->segIni = o + ui + us;
  o = c->segIni;
  if (lerId(b + o, (long)(n - o), &ui) == ID_SEEKHEAD) {
    s = lerTam(b + o + ui, (long)(n - o - ui), &us);
    if (s < 0 || o + ui + us + s > n) return 1;
    c->n = mkvfix_ler_seekhead(b + o, (long)(n - o), c->id, c->pos, MKVFIX_ENTRADAS);
    if (c->n < 0) { c->n = 0; return 1; }
    c->regiao = o;
    c->regiaoN = (int)(ui + us + s);
    o += ui + us + s;
    // O Void logo atras e o espaco que o muxer reservou para o SeekHead crescer.
    if (lerId(b + o, (long)(n - o), &ui) == ID_VOID) {
      s = lerTam(b + o + ui, (long)(n - o - ui), &us);
      if (s >= 0 && ui + us + s + c->regiaoN <= 65536) c->regiaoN += (int)(ui + us + s);
    }
  }
  return 1;
}

int64_t mkvfix_entrada(const uint32_t *id, const int64_t *pos, int n, uint32_t alvo) {
  for (int i = 0; i < n; i++) if (id[i] == alvo) return pos[i];
  return -1;
}

// Largura minima do tamanho EBML `x` (todos os bits 1 e reservado).
static int larguraTam(uint64_t x) {
  int w = 1;
  while (w < 8 && x >= ((uint64_t)1 << (7 * w)) - 1) w++;
  return w;
}
static void gravarTam(unsigned char *o, uint64_t x, int w) {
  uint64_t v = x | ((uint64_t)1 << (7 * w));
  for (int i = w - 1; i >= 0; i--) { o[i] = (unsigned char)(v & 0xFF); v >>= 8; }
}
static int bytesDe(uint64_t v) { int k = 1; while (k < 8 && (v >> (8 * k))) k++; return k; }

static int entradaMontar(uint32_t id, int64_t pos, unsigned char *e) {
  int ni = id > 0xFFFFFF ? 4 : id > 0xFFFF ? 3 : id > 0xFF ? 2 : 1;
  int np = bytesDe((uint64_t)pos), k = 0, dentro = 3 + ni + 3 + np;
  e[k++] = 0x4D; e[k++] = 0xBB; e[k++] = (unsigned char)(0x80 | dentro);
  e[k++] = 0x53; e[k++] = 0xAB; e[k++] = (unsigned char)(0x80 | ni);
  for (int i = ni - 1; i >= 0; i--) e[k++] = (unsigned char)(id >> (8 * i));
  e[k++] = 0x53; e[k++] = 0xAC; e[k++] = (unsigned char)(0x80 | np);
  for (int i = np - 1; i >= 0; i--) e[k++] = (unsigned char)((uint64_t)pos >> (8 * i));
  return k;
}

// O resto `r` (bytes depois do SeekHead) tem forma: 0, ou um Void de r bytes
// (r >= 2). r == 1 se resolve alargando o tamanho do SeekHead.
static int restoOk(int r, int w) { return r == 0 || r >= 2 || (r == 1 && w < 8); }

int mkvfix_montar(const uint32_t *id, const int64_t *pos, int n, unsigned char *out, int len) {
  unsigned char cont[512], e[32];
  int cn = 0, entrou = 0, w, r, k;
  uint32_t usados[MKVFIX_ENTRADAS * 2]; int nu = 0;
  if (len < 4 + 1 + 21 || len > 65536) return 0;
  for (int i = 0; i < n; i++) {
    int el, dup = 0, t;
    if (pos[i] < 0) continue;
    for (int j = 0; j < nu; j++) if (usados[j] == id[i]) dup = 1;
    if (dup || cn + 32 > (int)sizeof cont) continue;
    el = entradaMontar(id[i], pos[i], e);
    t = cn + el;
    w = larguraTam((uint64_t)t);
    r = len - (4 + w + t);
    if (r < 0 || !restoOk(r, w)) continue;
    memcpy(cont + cn, e, (size_t)el); cn = t; entrou++;
    if (nu < (int)(sizeof usados / sizeof usados[0])) usados[nu++] = id[i];
  }
  if (!entrou) return 0;
  w = larguraTam((uint64_t)cn);
  r = len - (4 + w + cn);
  if (r == 1) { w++; r = 0; }
  k = 0;
  out[k++] = 0x11; out[k++] = 0x4D; out[k++] = 0x9B; out[k++] = 0x74;
  gravarTam(out + k, (uint64_t)cn, w); k += w;
  memcpy(out + k, cont, (size_t)cn); k += cn;
  if (r >= 2) {
    int v = 1, d = r - 2;
    if (d > 126) { for (v = 2; v <= 8; v++) { d = r - 1 - v; if (d >= 0 && larguraTam((uint64_t)d) <= v) break; } }
    out[k++] = 0xEC;
    gravarTam(out + k, (uint64_t)d, v); k += v;
    memset(out + k, 0, (size_t)d); k += d;
  }
  return k == len ? entrou : 0;
}

// ---- legendas de texto escondidas da TV (ver mkvfix.h) ----------------------
#define ID_TRACKS     0x1654AE6Bu
#define ID_TRACKENTRY 0xAEu
#define ID_TRACKTYPE  0x83u
#define ID_CODECID    0x86u

static int codecTexto(const char *c) {
  return !strncmp(c, "S_TEXT/", 7) || !strcmp(c, "S_ASS") || !strcmp(c, "S_SSA");
}
static int codecAss(const char *c) {
  return !strcmp(c, "S_TEXT/ASS") || !strcmp(c, "S_TEXT/SSA") || !strcmp(c, "S_ASS") || !strcmp(c, "S_SSA");
}

int mkvfix_legendas_texto(const unsigned char *b, long n, int64_t *off, int max) {
  int ui = 0, us = 0, k = 0, ass = 0;
  int64_t s, o, ini;
  if (lerId(b, n, &ui) != ID_TRACKS) return -1;
  s = lerTam(b + ui, n - ui, &us);
  if (s < 0 || ui + us + s > n) return -1;
  ini = ui + us; o = 0;
  while (o < s) {
    int a = 0, c = 0;
    uint32_t id = lerId(b + ini + o, (long)(s - o), &a);
    int64_t s2;
    if (!id) return -1;
    s2 = lerTam(b + ini + o + a, (long)(s - o - a), &c);
    if (s2 < 0 || o + a + c + s2 > s) return -1;
    if (id == ID_TRACKENTRY) {
      const unsigned char *v = b + ini + o + a + c;
      int64_t q = 0, tipoEm = -1; uint64_t tipo = 0; char codec[40] = "";
      while (q < s2) {
        int x = 0, y = 0;
        uint32_t i3 = lerId(v + q, (long)(s2 - q), &x);
        int64_t s3;
        if (!i3) break;
        s3 = lerTam(v + q + x, (long)(s2 - q - x), &y);
        if (s3 < 0 || q + x + y + s3 > s2) break;
        if (i3 == ID_TRACKTYPE && s3 <= 8) {
          tipo = lerUint(v + q + x + y, s3);
          tipoEm = s3 == 1 ? (int64_t)(v - b) + q + x + y : -1;   // so o valor de 1 byte se troca
        }
        else if (i3 == ID_CODECID && s3 < (int64_t)sizeof codec) {
          memcpy(codec, v + q + x + y, (size_t)s3); codec[s3] = 0;
        }
        q += x + y + s3;
      }
      // TrackType 0x11 = legenda, num byte: vira 0x20 sem mexer em tamanho.
      if (tipo == MKVFIX_TIPO_LEGENDA && codecTexto(codec)) {
        if (codecAss(codec)) ass = 1;
        if (tipoEm >= 0 && k < max) off[k++] = tipoEm;
      }
    }
    o += a + c + s2;
  }
  return ass ? k : 0;
}

int64_t mkvfix_tracks_pos(const unsigned char *b, long n, const MkvfixCab *c) {
  int64_t p = mkvfix_entrada(c->id, c->pos, c->n, ID_TRACKS), o;
  if (p >= 0) return c->segIni + p;
  // Sem entrada no SeekHead: os elementos do topo, em ordem, dentro do trecho.
  o = c->segIni;
  while (o < n) {
    int ui = 0, us = 0;
    uint32_t id = lerId(b + o, (long)(n - o), &ui);
    int64_t s;
    if (!id) return -1;
    if (id == ID_TRACKS) return o;
    if (id == 0x1F43B675u) return -1;   // Cluster: os dados comecaram, nao ha Tracks antes
    s = lerTam(b + o + ui, (long)(n - o - ui), &us);
    if (s < 0) return -1;
    o += ui + us + s;
  }
  return -1;
}
