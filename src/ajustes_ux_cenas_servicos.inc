// CENAS PROPRIAS DAS OPCOES (Servicos), 2.0.3: cada opcao mostra o que ela muda,
// em vez da cena generica da categoria. Incluido por ajustes_ux_cenas.inc;
// usa o kit de ajcena.inc e o apoio do comeco daquele arquivo.
// Devolve 1 quando desenhou a cena da opcao; 0 cai na cena antiga.
// Cobre Fontes (debrid, servidores pessoais), TV ao vivo (Xtream, Stalker, grade,
// formato, proxy) e Contas (perfil, sincronizacao, Trakt/Simkl, social).
// Sem palavras: so nomes de marca, numeros e siglas.

static float ajcSvEase(float x) { x = x < 0 ? 0 : x > 1 ? 1 : x; return x * x * (3.0f - 2.0f * x); }
// trecho [a,b] de uma fase 0..1 como 0..1
static float ajcSvTr(float f, float a, float b) { return ajcSvEase((f - a) / (b - a)); }

// A marca: ladrilho neutro com o icone e o nome proprio.
static float ajcSvMarca(const char *nome, const char *icone, float x, float y, float a) {
  float w = ajcLargura(nome, 14, 1) + 58;
  ajc_neutro(x, y, w, 34, 17, a);
  ajc_icone(icone, x + 19, y + 17, 18, a);
  ajcTexto(nome, 14, 1, x + 36, y + 8, a);
  return w;
}
// Texto sendo digitado: frac 0..1 do texto aparece, com o cursor no acento.
static void ajcSvDigita(const char *s, float x, float y, float px, float frac, float a) {
  char b[48];
  int n = (int)strlen(s), k = (int)(frac * n + 0.5f);
  float w;
  if (n > 44) n = 44;
  if (k > n) k = n;
  memcpy(b, s, (size_t)k);
  b[k] = 0;
  ajcTextoVivo(b, px, 1, x, y, a);
  w = k ? ajcLarguraViva(b, px, 1) : 0;
  if (frac < 0.999f || ajc_reduzido() == 0) ajc_acento_ret(x + w + 2, y - 1, 2, px * 1.3f, 1, a * (ajc_fase(0.8f) < 0.6f ? 1.0f : 0.15f));
}
// Campo: caixa escura com contorno; foco = anel do acento.
static void ajcSvCampo(float x, float y, float w, int foco, float a) {
  ajc_painel(x, y, w, 34, 10, a);
  if (foco) ajc_foco(x, y, w, 34, 10, a);
  else gfx_anel(ajc_r(x, y, w, 34), 10.0f / 34.0f, 1.5f, 1, 1, 1, 0.20f * a * 1.0f);
}
static void ajcSvPontos(float x, float y, int n, float frac, float a) {
  int i, k = (int)(frac * n + 0.5f);
  for (i = 0; i < n; i++) ajc_bolinha(x + i * 15, y, 8, 1, 1, 1, (i < k ? 0.92f : 0.14f) * a);
}
// A TV que recebe o resultado: o que cada servico entrega (posters, canais, cards, estante),
// ou o elo cortado quando nao ha conexao.
static void ajcSvTelaTV(float conn, int m0, int estilo, float a) {
  int i;
  ajc_tv(372, 70, 236, 133, a);
  ajc_ret(378, 76, 224, 121, 8, 0.06f, 0.06f, 0.08f, a);
  {
    float cg = 0.22f + 0.78f * conn;   // o que o servico entrega, esmaecido ate conectar
    if (estilo == 1) {   // canais: fileiras de icone e barra
      for (i = 0; i < 4; i++) {
        ajc_neutro(388, 88 + i * 26, 204, 21, 6, cg * a);
        ajc_icone("aj_tv-minimal-play", 402, 98.5f + i * 26, 12, 0.8f * cg * a);
        ajc_barra(418, 95 + i * 26, 90 - i * 8, 0.5f * cg * a);
      }
    } else if (estilo == 3) {   // Emby: cards largos
      for (i = 0; i < 4; i++) ajc_cartaz(388 + (i % 2) * 104, 88 + (i / 2) * 54, 98, 48, m0 + i, cg * a);
    } else if (estilo == 4) {   // Plex: um cartaz grande e a estante
      ajc_cartaz(388, 86, 80, 100, m0, cg * a);
      for (i = 0; i < 3; i++) ajc_cartaz(480 + (i % 2) * 58, 86 + (i / 2) * 52, 52, 48 + (i / 2) * 0, m0 + 1 + i, cg * a);
    } else {
      for (i = 0; i < 3; i++) ajc_cartaz(388 + i * 68, 92, 60, 90, m0 + i, cg * a);
    }
  }
  if (conn < 0.98f) ajc_icone("aj_unlink", 490, 136, 30, 0.7f * (1 - conn) * a);
}
// O elo entre a ficha e a TV, com a bolinha andando durante `t` (0..1).
static void ajcSvElo(float t, float a) {
  ajc_ret(344, 134, 24, 3, 1.5f, 1, 1, 1, 0.18f * a);
  if (t > 0.01f && t < 0.99f) ajc_bolinha(344 + 24 * t, 135.5f, 9, 1, 1, 1, a);
}

// --- contas ------------------------------------------------------------------------
static void ajcSvAvatar(float cx, float cy, float d, int i, float a) {
  float r, g, b;
  ajc_matiz(i * 2 + 1, &r, &g, &b);
  ajc_bolinha(cx, cy, d, r, g, b, a);
  ajc_icone("aj_user-round", cx, cy, d * 0.45f, 0.85f * a);
}
static void ajcSvPerfilAtivo(void) {
  int i;
  ajcSvAvatar(180, 150, 130, 0, 1);
  ajc_foco(115, 85, 130, 130, 65, 1);
  ajc_barra(135, 236, 90, 0.8f);
  ajc_ladrilho("aj_tv-minimal-play", 242, 90, 44, 1, 1);
  for (i = 1; i < 4; i++) { ajcSvAvatar(360 + (i - 1) * 90, 160, 64, i, 0.45f); ajc_barra(340 + (i - 1) * 90, 214, 40, 0.25f); }
  ajc_tv(430, 40, 160, 90, 0.0f);
}
static void ajcSvSync(void) {
  float f = ajc_fase(3.0f), g = fmodf(f + 0.5f, 1.0f);
  static const char *IC[4] = { "aj_puzzle", "aj_clock", "aj_folders", "aj_sliders-horizontal" };
  int i;
  ajc_tv(40, 110, 170, 96, 1); ajc_cartaz(46, 116, 158, 84, 1, 1);
  ajc_tv(430, 110, 170, 96, 1); ajc_cartaz(436, 116, 158, 84, 1, 1);
  ajc_ladrilho("aj_cloud", 320, 80, 84, 1, 1);
  ajc_ret(212, 160, 100, 3, 1.5f, 1, 1, 1, 0.18f); ajc_ret(328, 160, 100, 3, 1.5f, 1, 1, 1, 0.18f);
  ajc_bolinha(212 + 100 * f, 161, 10, 1, 1, 1, 1);
  ajc_bolinha(428 - 100 * g, 161, 10, 1, 1, 1, 1);
  for (i = 0; i < 4; i++) ajc_ladrilho(IC[i], 150 + i * 114, 270, 50, ajc_passo(0.8f, 4) == i, 1);
  ajc_icone("aj_clock", 296, 330, 16, 0.6f);
  ajcTexto("20:30", 14, 1, 312, 322, 0.8f);
  ajc_bolinha(400, 330, 18, C.ar, C.ag, C.ab, 1);
  ajc_icone_tinta("aj_check", 400, 330, 11, 1);
}
static void ajcSvSair(void) {
  float f = ajc_fase(4.0f), sai = ajcSvTr(f, 0.35f, 0.75f);
  static const char *IC[3] = { "aj_puzzle", "aj_clock", "aj_database" };
  int i;
  ajc_tv(40, 70, 330, 186, 1);
  ajc_ret(46, 76, 318, 174, 8, 0.06f, 0.06f, 0.08f, 1);
  ajcSvAvatar(90, 118, 52, 0, 1 - sai);
  ajc_barra(126, 108, 90, 0.7f * (1 - sai));
  for (i = 0; i < 3; i++) {
    float k = 1 - ajcSvTr(f, 0.4f + i * 0.1f, 0.6f + i * 0.1f);
    ajc_neutro(64, 150 + i * 32, 282, 26, 8, k);
    ajc_icone(IC[i], 82, 163 + i * 32, 16, 0.8f * k);
    ajc_barra(104, 159 + i * 32, 160, 0.5f * k);
  }
  ajc_icone("aj_log-in", 205, 170, 56, sai * 0.7f);
  ajc_ladrilho("aj_log-out", 500, 150, 84, 1, 1);
  ajc_foco(458, 108, 84, 84, 24, f > 0.2f && f < 0.8f ? 1.0f : 0.0f);
  ajc_icone("aj_arrow-up", 500, 230, 0, 0);
}

// Plugins: cada plugin entrega fontes; elas descem para a lista e a primeira toca.
// Usar os addons do perfil principal: os outros perfis copiam a pilha do
// principal (ligado) ou cada um tem a sua (desligado).
static void ajcSvPrincipal(int op) {
  float k = ajcLig(op);
  int i, j;
  for (i = 0; i < 3; i++) {
    float cx = 120 + i * 200, cy = 96, r, g, b;
    ajc_matiz(i * 3 + 1, &r, &g, &b);
    ajc_bolinha(cx, cy, i == 0 ? 84 : 70, r, g, b, 1);
    ajc_icone("aj_user-round", cx, cy, i == 0 ? 36 : 30, 0.85f);
    if (i == 0) { ajc_bolinha(cx + 30, cy - 30, 26, 0.10f, 0.11f, 0.13f, 1); ajc_icone("aj_star", cx + 30, cy - 30, 14, 1); }
    for (j = 0; j < 3; j++) {
      // ligado: a mesma pilha do principal (matizes 0,1,2); desligado: a propria
      int m = (i == 0 || k > 0.5f) ? j : i * 3 + j + 3;
      float y = 170 + j * 46;
      ajc_neutro(cx - 70, y, 140, 38, 10, 1);
      { float rr, gg, bb; ajc_matiz(m, &rr, &gg, &bb); ajc_ret(cx - 60, y + 9, 20, 20, 6, rr, gg, bb, 0.9f); }
      ajc_icone("aj_puzzle", cx - 50, y + 19, 12, 0.9f);
      ajc_barra(cx - 30, y + 16, 80, 0.6f);
    }
    if (i > 0 && k > 0.01f) {
      float f = ajc_fase(2.0f);
      ajc_ret(120 + 72, 189 + 46, (cx - 70) - 192, 2, 1, 1, 1, 1, 0.25f * k);
      ajc_bolinha(192 + ((cx - 70) - 192) * f, 236, 9, 1, 1, 1, k * (1 - f * 0.5f));
    }
  }
  ajc_foco(50, 170, 140, 130, 12, 0.5f + 0.5f * ajc_onda(2.4f));
  ajcChaveCanto(k);
}
// Buscar no Cinemeta: a busca consulta o catalogo do Nuvio e o Cinemeta;
// desligado, o Cinemeta sai e os resultados dele somem.
static void ajcSvCinemeta(int op) {
  float k = ajcLig(op);
  int i, letras = 1 + ajc_passo(0.35f, 6);
  ajc_painel(40, 36, 560, 56, 28, 1);
  ajc_icone("aj_search", 74, 64, 22, 0.9f);
  for (i = 0; i < letras; i++) ajc_ret(100 + i * 18, 56, 12, 16, 3, 1, 1, 1, 0.8f);
  ajc_ret(100 + letras * 18, 52, 2, 24, 1, 1, 1, 1, ajc_onda(0.8f) > 0.5f ? 0.9f : 0.1f);
  // duas origens: Nuvio (sempre) e Cinemeta (pela chave)
  ajc_neutro(40, 120, 150, 40, 20, 1); ajc_icone("aj_database", 64, 140, 16, 0.9f); ajcTexto("Nuvio", 15, 1, 82, 131, 0.9f);
  ajc_neutro(40, 176, 150, 40, 20, 0.35f + 0.65f * k); ajc_icone(k > 0.5f ? "aj_film" : "aj_eye-off", 64, 196, 16, 0.4f + 0.5f * k);
  ajcTexto("Cinemeta", 15, 1, 82, 187, 0.35f + 0.55f * k);
  if (k > 0.5f) ajc_acento_ret(40, 176, 150, 40, 20, 0.35f * k);
  for (i = 0; i < 6; i++) {
    int doCinemeta = i % 2 == 1;
    float a = doCinemeta ? k : 1.0f, x = 220 + (i % 3) * 126, y = 120 + (i / 3) * 112;
    ajc_cartaz(x, y, 110, 96, i + 2, 0.15f + 0.85f * a);
    if (doCinemeta) ajc_icone("aj_film", x + 96, y + 14, 12, 0.8f * a);
  }
  ajcChaveCanto(k);
}

static int ajcNovaServicos(int sec, int op) {
  (void)sec;
  switch (op) {
    case AJ_ADDONS_PRINCIPAL: ajcSvPrincipal(op); return 1;
    case AJ_BUSCA_CINEMETA: ajcSvCinemeta(op); return 1;
    case AJ_PERFIL_ATIVO: ajcSvPerfilAtivo(); return 1;
    case AJ_SYNC: ajcSvSync(); return 1;
    case AJ_SAIR: ajcSvSair(); return 1;
    default: return 0;
  }
}
