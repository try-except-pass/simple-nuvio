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

// --- debrid: a chave vira fonte instantanea ----------------------------------------
// Uma chave digitada a esquerda; a direita, as fontes: as que o servico ja tem em
// cache trocam o relogio pelo raio (abrem na hora).
static void ajcSvDebrid(const char *marca, const char *icone, int chaveN, int cacheMask, int testar) {
  static const char *Q[4] = { "4K", "1080p", "1080p", "720p" };
  float f = ajc_fase(5.0f), digita = ajcSvTr(f, 0.05f, 0.45f), pronto = ajcSvTr(f, 0.55f, 0.7f);
  int i;
  { float gr, gg, gb; int mt = chaveN % 8; ajc_matiz(mt, &gr, &gg, &gb);
    ajc_luz(0, 0, 640, 360, 0, 60 + mt * 40, 300 - (mt % 3) * 120, 340, gr, gg, gb, 0.34f); }
  ajc_ladrilho(icone, 66, 50, 56, 1, 1);
  ajcTexto(marca, 24, 1, 104, 36, 1);
  ajcSvCampo(36, 96, 262, !testar && digita < 0.99f, 1);
  ajc_icone("aj_key-round", 58, 113, 16, 0.8f);
  ajcSvPontos(78, 113, chaveN, testar ? 1.0f : digita, 1);
  if (testar) {   // testar: a chave sendo conferida, depois a conta premium com a validade
    float r = ajc_fase(3.0f);
    ajc_anel(167, 214, 46, r, r < 0.98f ? 1.0f : 0.0f);
    if (r >= 0.98f || ajc_reduzido()) {
      ajc_bolinha(167, 214, 74, C.ar, C.ag, C.ab, 1);
      ajc_icone_tinta("aj_check", 167, 214, 40, 1);
    } else ajc_icone("aj_key-round", 167, 214, 28, 0.6f);
    ajc_neutro(340, 120, 264, 130, 16, 1);
    ajc_icone("aj_calendar", 376, 160, 26, 0.9f);
    ajcTexto("31/12", 26, 1, 408, 144, 1);
    ajc_progresso(366, 206, 212, r < 0.98f ? r * 0.8f : 0.8f, 1);
    ajc_icone("aj_badge-check", 376, 230, 20, 0.85f);
    ajc_barra(400, 226, 110, 0.5f);
    return;
  }
  ajc_tv(36, 160, 200, 112, 1);
  ajc_cartaz(42, 166, 188, 100, 1, 1);
  ajc_play(136, 216, 34, 0.95f);
  ajc_progresso(52, 254, 168, 0.1f + 0.5f * pronto, 1);
  for (i = 0; i < 4; i++) {
    float y = 36 + i * 62;
    int cache = (cacheMask >> i) & 1;
    ajc_neutro(332, y, 272, 52, 12, 1);
    ajc_barra(350, y + 14, 120, 0.7f); ajc_barra(350, y + 29, 80, 0.32f);
    ajcSelo(Q[i], 484, y + 7, 11, 0, 1);
    if (cache && pronto > 0.01f) {
      ajc_acento_ret(560, y + 11, 30, 30, 9, pronto);
      ajc_icone_tinta("aj_zap", 575, y + 26, 18, pronto);
    } else ajc_icone("aj_clock", 575, y + 26, 20, 0.45f);
    ajc_icone("aj_clock", 575, y + 26, 20, cache ? 0.45f * (1 - pronto) : 0.0f);
  }
}

// --- servidores pessoais, Xtream e Stalker -----------------------------------------
enum { SV_LIGA, SV_URL, SV_USER, SV_SENHA, SV_ENTRAR, SV_SAIR, SV_CONTA, SV_LIMPAR, SV_MAC, SV_CODIGO, SV_ESCOLHER };
static void ajcSvStb(float conn, const char *mac, float a) {   // o aparelho do portal com o MAC na etiqueta
  ajc_tv(372, 70, 236, 133, a);
  ajc_ret(378, 76, 224, 121, 8, 0.06f, 0.06f, 0.08f, a);
  ajc_icone("aj_monitor-cog", 412, 124, 36, 0.8f * a);
  ajc_neutro(444, 100, 150, 50, 8, a);
  ajcTextoVivo(mac, 11, 1, 454, 111, a);
  ajc_progresso(454, 134, 130, conn, a);
  if (conn > 0.99f) ajc_icone("aj_circle-check", 590, 90, 20, a);
}
static void ajcSvServ(int modo, const char *marca, const char *icone, const char *url, int m0, int estilo, const char *mac) {
  float f = ajc_fase(5.0f), conn = 0;
  int i;
  { float gr, gg, gb; ajc_matiz(m0 + estilo, &gr, &gg, &gb);
    ajc_luz(0, 0, 640, 360, 0, 100 + estilo * 110 + (modo % 3) * 40, 330 - estilo * 40, 360, gr, gg, gb, 0.30f); }
  ajc_painel(30, 40, 310, 280, 18, 0.9f);
  gfx_anel(ajc_r(30, 40, 310, 280), 18.0f / 280.0f, 1.5f, 1, 1, 1, 0.14f * C.a);
  ajcSvMarca(marca, icone, 46, 54, 1);
  switch (modo) {
    case SV_URL:
      ajcSvCampo(46, 112, 278, 1, 1);
      ajc_icone("aj_link", 66, 129, 16, 0.8f);
      ajcSvDigita(url, 88, 121, 14, ajcSvTr(f, 0.05f, 0.55f), 1);
      ajcSvCampo(46, 166, 278, 0, 0.3f); ajc_icone("aj_user-round", 66, 183, 16, 0.3f);
      ajcSvCampo(46, 220, 278, 0, 0.3f); ajc_icone("aj_key-round", 66, 237, 16, 0.3f);
      conn = ajcSvTr(f, 0.65f, 0.85f);
      break;
    case SV_USER:
      ajcSvCampo(46, 112, 278, 0, 0.55f); ajc_icone("aj_link", 66, 129, 16, 0.5f); ajc_barra(88, 125, 150, 0.4f);
      ajcSvCampo(46, 166, 278, 1, 1); ajc_icone("aj_user-round", 66, 183, 16, 0.9f);
      ajc_ret(88, 179, 150 * ajcSvTr(f, 0.05f, 0.55f), 7, 3.5f, 0.95f, 0.95f, 0.94f, 0.9f);
      ajc_acento_ret(88 + 150 * ajcSvTr(f, 0.05f, 0.55f) + 3, 177, 2, 12, 1, ajc_fase(0.8f) < 0.6f ? 1.0f : 0.15f);
      ajcSvCampo(46, 220, 278, 0, 0.3f); ajc_icone("aj_key-round", 66, 237, 16, 0.3f);
      conn = 0;
      break;
    case SV_SENHA:
      ajcSvCampo(46, 112, 278, 0, 0.55f); ajc_icone("aj_link", 66, 129, 16, 0.5f); ajc_barra(88, 125, 150, 0.4f);
      ajcSvCampo(46, 166, 278, 0, 0.55f); ajc_icone("aj_user-round", 66, 183, 16, 0.5f); ajc_barra(88, 179, 90, 0.4f);
      ajcSvCampo(46, 220, 278, 1, 1); ajc_icone("aj_key-round", 66, 237, 16, 0.9f);
      ajcSvPontos(92, 237, 10, ajcSvTr(f, 0.05f, 0.6f), 1);
      ajc_icone("aj_eye-off", 300, 237, 18, 0.7f);
      break;
    case SV_ENTRAR: {
      float press = ajcSvTr(f, 0.35f, 0.5f);
      ajcSvCampo(46, 104, 278, 0, 0.55f); ajc_icone("aj_user-round", 66, 121, 16, 0.5f); ajc_barra(88, 117, 110, 0.5f);
      ajcSvCampo(46, 150, 278, 0, 0.55f); ajc_icone("aj_key-round", 66, 167, 16, 0.5f); ajcSvPontos(92, 167, 8, 1, 0.7f);
      ajc_acento_ret(46, 214, 278, 40, 20, 0.75f + 0.25f * (1 - press));
      ajc_icone_tinta("aj_log-in", 160, 234, 20, 1);
      ajc_foco(46, 214, 278, 40, 20, 1);
      conn = ajcSvTr(f, 0.5f, 0.75f);
      if (conn > 0.9f) { ajc_bolinha(298, 234, 22, 1, 1, 1, 0.95f); ajc_icone("aj_check", 298, 234, 14, 1); }
      break; }
    case SV_SAIR: case SV_LIMPAR: {
      float sai = ajcSvTr(f, 0.35f, 0.7f);
      conn = 1 - sai;
      if (modo == SV_SAIR) {
        ajc_bolinha(185, 140, 64, 0.30f, 0.34f, 0.46f, conn * 0.9f + 0.1f);
        ajc_icone("aj_user-round", 185, 140, 30, 0.8f * conn + 0.15f);
        ajc_barra(140, 190, 90, 0.5f * conn + 0.1f);
      } else {   // remover: os campos preenchidos se apagam um a um
        for (i = 0; i < 3; i++) {
          float k = 1 - ajcSvTr(f, 0.35f + i * 0.1f, 0.5f + i * 0.1f);
          ajcSvCampo(46, 104 + i * 46, 278, 0, 0.45f + 0.5f * k);
          ajc_icone(i == 0 ? "aj_link" : i == 1 ? "aj_user-round" : "aj_key-round", 66, 121 + i * 46, 16, 0.3f + 0.5f * k);
          if (i == 2) ajcSvPontos(92, 167 + 92, 8, 1, k); else ajc_barra(88, 117 + i * 46, 110, 0.5f * k);
        }
      }
      ajc_neutro(46, 262, 278, 40, 20, 1);
      ajc_icone(modo == SV_SAIR ? "aj_log-out" : "aj_delete", 160, 282, 20, 1);
      if (f > 0.25f && f < 0.8f) ajc_foco(46, 262, 278, 40, 20, 1);
      break; }
    case SV_CONTA:
      conn = 1;
      ajc_bolinha(86, 138, 56, C.ar, C.ag, C.ab, 1);
      ajc_icone_tinta("aj_check", 86, 138, 30, 1);
      ajc_barra(126, 128, 120, 0.7f); ajc_barra(126, 144, 80, 0.35f);
      ajc_icone("aj_calendar", 70, 206, 22, 0.85f);
      ajcTexto("31/12", 20, 1, 92, 195, 1);
      for (i = 0; i < 3; i++) {   // as telas em uso: 2 de 3
        ajc_icone("aj_monitor-play", 214 + i * 36, 206, 24, i < 2 ? 0.95f : 0.25f);
      }
      ajcTexto("2/3", 14, 1, 262, 232, 0.7f);
      ajc_progresso(54, 262, 262, 0.62f, 1);
      break;
    case SV_MAC:
      ajcSvCampo(46, 112, 278, 0, 0.55f); ajc_icone("aj_link", 66, 129, 16, 0.5f); ajc_barra(88, 125, 150, 0.4f);
      ajcSvCampo(46, 166, 278, 1, 1); ajc_icone("aj_monitor-cog", 66, 183, 16, 0.9f);
      ajcSvDigita(mac, 88, 175, 14, ajcSvTr(f, 0.05f, 0.6f), 1);
      conn = ajcSvTr(f, 0.7f, 0.9f);
      break;
    case SV_CODIGO: {
      static const char *C4[4] = { "K", "7", "P", "2" };
      float n = ajcSvTr(f, 0.05f, 0.55f) * 4.0f;
      for (i = 0; i < 4; i++) {
        float x = 62 + i * 64;
        ajc_painel(x, 124, 54, 66, 12, 1);
        if (n > i + 0.5f) ajcTexto(C4[i], 36, 1, x + 17, 138, 1);
        else if ((int)n == i) ajc_foco(x, 124, 54, 66, 12, 1);
      }
      for (i = 0; i < 3; i++) ajc_bolinha(130 + i * 28, 232, 10, 1, 1, 1, ajc_passo(0.5f, 3) == i ? 0.9f : 0.25f);
      conn = ajcSvTr(f, 0.65f, 0.85f);
      break; }
    case SV_ESCOLHER: {
      int pick = f > 0.45f ? 1 : (int)(f * 8) % 2;
      for (i = 0; i < 3; i++) {
        float y = 108 + i * 62;
        ajc_neutro(46, y, 278, 52, 12, 1);
        ajc_icone("aj_server", 74, y + 26, 22, 0.85f);
        ajc_barra(98, y + 14, 110, 0.7f); ajc_barra(98, y + 29, 70, 0.32f);
        ajcSelo("32400", 236, y + 14, 11, i == pick && f > 0.45f ? 1.0f : 0.0f, 1);
        if (i == pick) ajc_foco(46, y, 278, 52, 12, 1);
      }
      conn = ajcSvTr(f, 0.6f, 0.8f);
      break; }
    case SV_LIGA: {
      float k = ajcLig(AJ_JF_LIGADO);
      static const char *N[3] = { "Jellyfin", "Emby", "Plex" };
      for (i = 0; i < 3; i++) {
        float y = 112 + i * 62;
        ajc_neutro(46, y, 278, 52, 12, 1);
        { float r, g, b; ajc_matiz(2 + i * 2, &r, &g, &b); ajc_ret(58, y + 10, 32, 32, 9, r, g, b, 1); }
        ajc_icone("aj_server", 74, y + 26, 18, 0.9f);
        ajcTexto(N[i], 15, 1, 104, y + 17, 1);
        ajc_chave(264, y + 15, k, 1);
      }
      conn = k * (0.55f + 0.45f * ajc_onda(3.0f));
      break; }
    default: break;
  }
  if (estilo == 2) ajcSvStb(conn, mac, 1); else ajcSvTelaTV(conn, m0, estilo, 1);
  if (modo == SV_URL || modo == SV_ENTRAR || modo == SV_MAC || modo == SV_CODIGO || modo == SV_ESCOLHER)
    ajcSvElo(ajcSvTr(f, 0.55f, 0.75f), 1);
  if (modo == SV_LIGA) ajcChaveCanto(ajcLig(AJ_JF_LIGADO));
  if (modo == SV_CODIGO) {   // o telefone que confirma o codigo
    ajc_icone("aj_smartphone", 490, 270, 52, 0.9f);
    if (conn > 0.5f) { ajc_bolinha(520, 246, 20, C.ar, C.ag, C.ab, 1); ajc_icone_tinta("aj_check", 520, 246, 12, 1); }
  }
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
static void ajcSvPlugins(void) {
  int i, chega = ajc_passo(0.9f, 5);
  for (i = 0; i < 3; i++) {
    float y = 60 + i * 84;
    ajc_neutro(40, y, 200, 64, 16, 1);
    ajc_ladrilho("aj_plug", 76, y + 32, 38, i == chega % 3, 1);
    ajc_barra(104, y + 24, 100, 0.75f); ajc_barra(104, y + 38, 60, 0.35f);
  }
  ajc_painel(300, 40, 300, 280, 18, 1);
  for (i = 0; i < 4; i++) {
    float y = 60 + i * 60, a = i < chega ? 1.0f : 0.15f;
    ajc_neutro(316, y, 268, 46, 12, a);
    ajc_barra(334, y + 14, 120, 0.75f * a); ajc_barra(334, y + 27, 70, 0.35f * a);
    if (i < chega) ajcSelo(i == 0 ? "4K" : i == 1 ? "1080p" : "720p", 500, y + 12, 11, i == 0, a);
    if (i == 0 && chega > 0) ajc_foco(316, y, 268, 46, 12, 1);
  }
  ajc_bolinha(270, 92 + (chega % 3) * 84 - 32 + 32 * ajc_passo_t(0.9f), 10, 1, 1, 1, 0.8f);
}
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
    case AJ_PLUGINS: ajcSvPlugins(); return 1;
    case AJ_ADDONS_PRINCIPAL: ajcSvPrincipal(op); return 1;
    case AJ_BUSCA_CINEMETA: ajcSvCinemeta(op); return 1;
    case AJ_DEBRID_RD: ajcSvDebrid("Real-Debrid", "aj_download", 10, 0x5, 0); return 1;
    case AJ_DEBRID_TB: ajcSvDebrid("TorBox", "aj_package", 7, 0x6, 0); return 1;
    case AJ_DEBRID_PM: ajcSvDebrid("Premiumize", "aj_sparkle", 9, 0xB, 0); return 1;
    case AJ_DEBRID_AD: ajcSvDebrid("AllDebrid", "aj_hard-drive", 12, 0x3, 0); return 1;
    case AJ_DEBRID_RD_TESTAR: ajcSvDebrid("Real-Debrid", "aj_download", 10, 0x5, 1); return 1;
    case AJ_DEBRID_TB_TESTAR: ajcSvDebrid("TorBox", "aj_package", 7, 0x6, 1); return 1;
    case AJ_DEBRID_PM_TESTAR: ajcSvDebrid("Premiumize", "aj_sparkle", 9, 0xB, 1); return 1;
    case AJ_DEBRID_AD_TESTAR: ajcSvDebrid("AllDebrid", "aj_hard-drive", 12, 0x3, 1); return 1;
    case AJ_JF_LIGADO: ajcSvServ(SV_LIGA, "Jellyfin", "aj_server", "", 2, 0, ""); return 1;
    case AJ_JF_SERVIDOR: ajcSvServ(SV_URL, "Jellyfin", "aj_server", "192.168.1.20:8096", 2, 0, ""); return 1;
    case AJ_JF_ENTRAR: ajcSvServ(SV_ENTRAR, "Jellyfin", "aj_server", "", 2, 0, ""); return 1;
    case AJ_JF_SAIR: ajcSvServ(SV_SAIR, "Jellyfin", "aj_server", "", 2, 0, ""); return 1;
    case AJ_EM_SERVIDOR: ajcSvServ(SV_URL, "Emby", "aj_layers", "192.168.1.30:8096", 6, 3, ""); return 1;
    case AJ_EM_ENTRAR: ajcSvServ(SV_ENTRAR, "Emby", "aj_layers", "", 6, 3, ""); return 1;
    case AJ_EM_SAIR: ajcSvServ(SV_SAIR, "Emby", "aj_layers", "", 6, 3, ""); return 1;
    case AJ_PX_ENTRAR: ajcSvServ(SV_CODIGO, "Plex", "aj_clapperboard", "", 3, 4, ""); return 1;
    case AJ_PX_SERVIDOR: ajcSvServ(SV_ESCOLHER, "Plex", "aj_clapperboard", "", 3, 4, ""); return 1;
    case AJ_PX_SAIR: ajcSvServ(SV_SAIR, "Plex", "aj_clapperboard", "", 3, 4, ""); return 1;
    case AJ_PERFIL_ATIVO: ajcSvPerfilAtivo(); return 1;
    case AJ_SYNC: ajcSvSync(); return 1;
    case AJ_SAIR: ajcSvSair(); return 1;
    default: return 0;
  }
}
