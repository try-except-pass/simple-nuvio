// Track lists, their parsing helpers and the automatic audio choice, moved out
// of the webOS branch of video.c. Included once per backend (video.c on the TV,
// video_mpv.c on Windows). Before including, declare: video_escolher_audio and
// `static int audioAoCarregar` (-1 when no reload is restoring a track).

// Faixas lidas do sourceInfo. Guardadas porque a tela precisa delas a cada
// quadro e reprocessar o JSON no desenho seria desperdicio.
static VideoFaixa faixaAudio[NV_FAIXA_MAX], faixaLeg[NV_FAIXA_MAX];
static int nAudio, nLeg, audioAtual, legAtual = -1;

int  video_n_audio(void)   { return nAudio; }
int  video_n_legenda(void) { return nLeg; }
const VideoFaixa *video_audio(int i)   { return (i >= 0 && i < nAudio) ? &faixaAudio[i] : NULL; }
const VideoFaixa *video_legenda(int i) { return (i >= 0 && i < nLeg) ? &faixaLeg[i] : NULL; }
int video_legenda_ordinal_mkv(int i) { return (i >= 0 && i < nLeg) ? faixaLeg[i].ordinalMkv : -1; }
int  video_audio_atual(void)   { return audioAtual; }
int  video_legenda_atual(void) { return legAtual; }

static void rotularAudio(VideoFaixa *f, const char *cod, const char *imm, double c3) {
  char ch[8] = "";
  { if (c3 == 6) snprintf(ch, sizeof ch, "5.1");
          else if (c3 == 8) snprintf(ch, sizeof ch, "7.1");
          else if (c3 == 2) snprintf(ch, sizeof ch, "2.0"); }
        // TRADUZ A PARTE ANTES DE MONTAR: "Português  ·  5.1" nunca casa com
        // chave nenhuma da tabela (varredura-i18n.py, porta 2), entao o
        // rotulo ficava em portugues mesmo com o app em ingles sempre que
        // havia canal ou Atmos ao lado do idioma. i18n() aqui, snprintf
        // depois — como as telas ja consertadas fazem.
        // #293: com o codec conhecido a linha de baixo e "E-AC-3 5.1 Atmos";
        // sem ele, o que sempre foi ("Atmos 5.1" / "5.1").
        { char ai[40];
          if (audioinfo_texto(cod, f->canais, !strcasecmp(imm, "ATMOS"), ai, sizeof ai))
            snprintf(f->rotulo, sizeof f->rotulo, "%s  \xc2\xb7  %s",
                     f->idioma[0] ? i18n(ling_nome(f->idioma)) : i18n("Faixa"), ai);
          else
            snprintf(f->rotulo, sizeof f->rotulo, "%s%s%s%s%s",
                     f->idioma[0] ? i18n(ling_nome(f->idioma)) : i18n("Faixa"),
                     imm[0] ? "  \xc2\xb7  " : (ch[0] ? "  \xc2\xb7  " : ""),
                     imm[0] ? "Atmos" : "",
                     (imm[0] && ch[0]) ? " " : "", ch); }
}

static void rotularLegenda(VideoFaixa *f) {
        // Arquivo sem etiqueta de idioma e o caso comum em MKV de release.
        // Numerar e honesto; inventar "Ingles" seria pior.
        if (f->idioma[0])
          snprintf(f->rotulo, sizeof f->rotulo, "%s", i18n(ling_nome(f->idioma)));
        else
          snprintf(f->rotulo, sizeof f->rotulo, i18n("Legenda %d"), f->numero + 1);
}

// 1 = drop this source (dubbed only), so the queue moves on.
static int faixasFonteDublada(void) {
    if (nAudio > 0 && !ajustes_fonte_manual()) {
      AudioCand c[NV_FAIXA_MAX];
      int i;
      for (i = 0; i < nAudio; i++) {
        c[i].idioma = faixaAudio[i].idioma; c[i].codec = faixaAudio[i].codec;
        c[i].rotulo = faixaAudio[i].rotulo; c[i].canais = faixaAudio[i].canais;
        c[i].dts = 0; c[i].pode = 1; c[i].numero = faixaAudio[i].numero;
      }
      return audioesc_pular_dublada(c, nAudio);
    }
  return 0;
}

// --- idioma das legendas lido do proprio arquivo -----------------------------
// Ver a nota no ponto de disparo, logo abaixo do parse do sourceInfo.
// INICIO DOS CREDITOS, em segundos, ou 0 quando o arquivo nao diz.
//
// Sai do capitulo final do Matroska, lido na MESMA descida de 320 KB que ja
// buscava as faixas. E o "marcador correto" que faltava: sem ele, quando os
// creditos comecam so pode ser chutado, e o chute erra em minutos — cedo demais
// rouba o desfecho, tarde demais aparece com os creditos ja rolando.
// Dois valores, e nao um: o do NOME e conclusivo assim que lido; o POSICIONAL
// depende da duracao, que quase sempre ainda e 0 quando o cabecalho termina de
// ser lido (o fio do MKV corre junto com a abertura da sessao de video). Fixar
// o posicional ali daria 0 sempre, e a regra existiria sem nunca valer.
static double creditosNomeado;   // capitulo que se identifica como creditos
static double creditosUltimo;    // inicio do ultimo capitulo, seja qual for

double video_creditos(void) {
  double dur;
  if (creditosNomeado > 1.0) return creditosNomeado;
  dur = video_duracao();
  // O ultimo capitulo so vale como creditos se comecar no ultimo quarto: em
  // disco com um capitulo a cada cinco minutos, o ultimo e uma cena qualquer.
  if (creditosUltimo > 1.0 && dur > 1.0 && creditosUltimo > dur * 0.75)
    return creditosUltimo;
  return 0.0;
}

/* LG can omit an unsupported audio track entirely from sourceInfo. Recover
 * its identity only when the file has a single audio track; a filtered list
 * with several tracks does not tell us which one native playback selected. */
static void completarAudioMkv(const MkvFaixa *fx, int n) {
  const MkvFaixa *audio = NULL;
  int count = 0;
  for (int i = 0; i < n; i++) {
    if (fx[i].tipo == 2) { audio = &fx[i]; count++; }
  }
  if (count != 1 || nAudio > 1 || (nAudio && faixaAudio[0].codec[0])) return;
  VideoFaixa *f = &faixaAudio[0];
  if (!nAudio) {
    memset(f, 0, sizeof *f);
    f->stream_index = f->stream_id = -1;
    f->ordinalMkv = 0;
    audioAtual = 0;
  }
  snprintf(f->codec, sizeof f->codec, "%s", !strncmp(audio->codec, "A_DTS", 5) ? "dts" : audio->codec);
  if (!f->idioma[0] && strcmp(audio->idioma, "und"))
    snprintf(f->idioma, sizeof f->idioma, "%s", audio->idioma);
  if (!f->canais) f->canais = audio->canais;
  snprintf(f->rotulo, sizeof f->rotulo, "%s", audio->nome[0] ? audio->nome : audio->codec);
  nAudio = 1;
  printf("[dts] MKV recovered single audio track: codec=%s channels=%d\n", f->codec, f->canais);
  fflush(stdout);
}

// Header of the Matroska file at `url`: tracks and chapters. Blocks on the network.
static int mkvLerFaixas(const char *url, MkvFaixa *fx, MkvCap *caps, int *pCaps) {
  int n, nCaps = 0;

  // PRE-BUSCA (#92, v1.4.7): o inicio do arquivo ja foi lido ANTES do video
  // pelo mkvass. Serve aqui sem um pedido a mais pela rede — com o video
  // tocando e no mesmo CDN, que e justamente quando o do relato recusava.
  n = 0;
  { unsigned char *cab = NULL; long cabN = 0;
    if (mkvass_cabecalho(url, &cab, &cabN)) {
      n = mkv_faixas_do_trecho(cab, cabN, fx, MKV_MAX_FAIXAS, caps, MKV_MAX_CAPS, &nCaps);
      printf("[mkv] sonda pelo trecho da pre-busca (%ld bytes, sem rede): %d faixa(s)%s\n", cabN, n,
             n > 0 ? "" : " — Tracks nao coube, vai a rede");
      fflush(stdout);
      // Faixas na janela mas Chapters fora dela: UM Range pelo SeekHead.
      if (n > 0 && nCaps == 0) nCaps = mkv_capitulos_alem(url, cab, cabN, caps, MKV_MAX_CAPS, NULL);
      // #483: Tracks alem da janela e SeekHead que diz onde — UM Range em vez
      // de rebaixar 320 KB com o video tocando.
      if (n < 1) n = mkv_tracks_alem(url, fx, MKV_MAX_FAIXAS, NULL);
      free(cab);
    } }
  if (n < 1) n = mkv_faixas_e_caps(url, fx, MKV_MAX_FAIXAS, caps, MKV_MAX_CAPS, &nCaps);
  // O proprio trecho de 320 KB pode ter lido o SeekHead sem chegar no Tracks.
  if (n < 1) n = mkv_tracks_alem(url, fx, MKV_MAX_FAIXAS, NULL);
  *pCaps = nCaps;
  return n;
}

static void mkvAplicarCapitulos(const MkvCap *caps, int nCaps) {
  if (nCaps > 0) {
    creditosNomeado = mkv_creditos_nomeados(caps, nCaps);
    creditosUltimo  = mkv_creditos_ultimo(caps, nCaps);
    printf("[mkv] %d capitulos; creditos nomeados em %.0fs, ultimo \"%s\" em %.0fs\n",
           nCaps, creditosNomeado, caps[nCaps - 1].nome, creditosUltimo);
    fflush(stdout);
    capmkv_aplicar(caps, nCaps);   // abertura/creditos/previa do arquivo -> modulo de intro
  }
}

// Gives each listed subtitle its language, codec and MKV ordinal from the file header.
static int mkvAplicarLegendas(const MkvFaixa *fx, int n) {
  int i, j, casou = 0;

  // SEM MUTEX, e de proposito: este arquivo nao tem um. faixaLeg ja e escrito
  // pelo fio de resposta do luna e lido pelo desenho sem trava nenhuma, e
  // introduzir uma trava so aqui daria falsa seguranca — protegeria a escrita
  // e nao a leitura. O dano possivel e um rotulo lido pela metade em UM quadro;
  // por isso cada campo e preenchido de uma vez, com um snprintf so, e o
  // rotulo (que e o que aparece) e escrito por ULTIMO, depois do idioma.
  //
  // O trackNum do sourceInfo da LG e o ORDINAL entre as legendas do arquivo,
  // NAO o TrackNumber do Matroska (#92, medido: ver mkv_casar_legendas). Esta
  // nota dizia o contrario, e o casamento por TrackNumber deslocava tudo: a
  // legenda N da TV recebia o codec e o idioma da TrackEntry de numero N — a
  // primeira nao casava com nada (sem selo ASS, desenhada pela TV), a segunda
  // virava o video, a terceira o audio, e dai em diante cada uma levava o que
  // era da legenda tres posicoes antes. O mkvass colhia essa mesma faixa
  // errada: o "Italian" do relato tocava as falas em ingles.
  { int tv[NV_FAIXA_MAX], idx[NV_FAIXA_MAX], modo, nt = nLeg;
    if (nt > NV_FAIXA_MAX) nt = NV_FAIXA_MAX;
    for (i = 0; i < nt; i++) tv[i] = faixaLeg[i].numero;
    modo = mkv_casar_legendas(fx, n, tv, nt, idx);
    // SEM_IMAGEM so confere contagem: com idioma dos dois lados, tem de bater.
    if (modo == MKV_CASA_SEM_IMAGEM && !faixasmkv_idiomas_coerentes(faixaLeg, nt, fx, idx)) {
      int q;
      printf("[mkv] legendas: casamento sem imagem contradiz o idioma da TV; descartado\n");
      for (q = 0; q < nt; q++) idx[q] = -1;
      modo = MKV_CASA_NADA;
    }
    if (modo == MKV_CASA_NADA && faixasmkv_legendas_por_idioma(faixaLeg, nt, fx, n, idx))
      printf("[mkv] legendas: pares unicos por idioma (lista da TV diferente)\n");
    // DIAGNOSTICO que faltou no #92: sem as duas listas lado a lado no log, o
    // deslocamento parecia "a TV desenha mal" e ninguem via que era o app.
    { int nArq = 0;
      for (j = 0; j < n; j++) {
        if (fx[j].tipo == 17) nArq++;
        printf("[mkv] faixa num=%d tipo=%d codec=%s idioma=%s nome=%s\n", fx[j].numero,
               fx[j].tipo, fx[j].codec, fx[j].idioma[0] ? fx[j].idioma : "-",
               fx[j].nome[0] ? fx[j].nome : "-");
      }
      // As CONTAGENS entram na linha: "nenhum" com tv != arquivo e a TV
      // escondendo (ou o trecho de 320 KB cortando) faixas — e nesse caso
      // NENHUMA faixa ASS vai ao overlay do app, todas ficam com a TV.
      printf("[mkv] legendas da TV x arquivo: modo=%s (tv=%d, arquivo=%d, lista da TV %s)\n",
             modo == MKV_CASA_ORDINAL ? "ordinal" : modo == MKV_CASA_NUMERO ? "trackNumber" :
             modo == MKV_CASA_SEM_IMAGEM ? "ordinal (sem legendas de imagem)" : "nenhum",
             nt, nArq, nLeg > NV_FAIXA_MAX ? "CORTADA em NV_FAIXA_MAX" : "inteira");
      if (modo == MKV_CASA_NADA && nt > 0) {
        char m[96];
        snprintf(m, sizeof m, "mkv: legendas nao casaram (tv=%d, arquivo=%d): ASS fica com a TV", nt, nArq);
        marco(m);
      } }
    for (i = 0; i < nt; i++) {
      VideoFaixa *f = &faixaLeg[i];
      int jaTemIdioma = f->idioma[0] != 0, ordinal = -1, k;
      const MkvFaixa *m;
      j = idx[i];
      printf("[mkv]   tv[%d] trackNum=%d idiomaTV=%s -> %s%d %s %s\n", i, f->numero,
             f->idioma[0] ? f->idioma : "-", j >= 0 ? "num=" : "sem par", j >= 0 ? fx[j].numero : 0,
             j >= 0 ? fx[j].codec : "", j >= 0 && fx[j].idioma[0] ? fx[j].idioma : "");
      if (j < 0) continue;
      m = &fx[j];
      // O nome e dado de exibicao mesmo quando a TV ja informou o idioma.
      if (m->nome[0]) snprintf(f->nome, sizeof f->nome, "%s", m->nome);
      for (k = 0; k < j; k++) if (fx[k].tipo == 17) ordinal++;
      ordinal++;
      // O codec e o ordinal entram SEMPRE (a folha marca a faixa ASS pelo codec
      // e o mkvass colhe pelo ordinal); idioma e nome so quando o sourceInfo da
      // TV nao trouxe idioma.
      snprintf(f->codec, sizeof f->codec, "%s", m->codec);
      f->ordinalMkv = ordinal;
      { const char *peloNome = ling_do_nome(m->nome);
        int letreiro = ling_letreiro(m->nome, m->forcado), corrigiu = 0;
        char id[8];
        snprintf(id, sizeof id, "%s", jaTemIdioma ? f->idioma
                 : (m->idioma[0] && strcmp(m->idioma, "und")) ? m->idioma : "");
        // O NOME DIZ OUTRO IDIOMA: "Português" etiquetado eng e comum em
        // release remontado, e quem escolhe pela lista le o nome. So quando o
        // nome cita UM idioma com todas as letras (ling_do_nome); fora disso
        // fica a etiqueta do arquivo.
        if (peloNome && (!id[0] || !ling_casa(peloNome, id))) {
          printf("[mkv]   tv[%d]: nome \"%s\" diz %s, etiqueta diz %s: vale o nome\n", i,
                 m->nome, peloNome, id[0] ? id : "-");
          snprintf(id, sizeof id, "%s", peloNome);
          corrigiu = 1;
        }
        f->letreiro = letreiro;
        f->tipoLeg = ling_tipo_legenda(m->nome, m->forcado, m->sdh);
        if (jaTemIdioma && !corrigiu && !letreiro) continue;
        if (!jaTemIdioma && id[0]) casou++;
        snprintf(f->idioma, sizeof f->idioma, "%s", id);
        // LETREIROS: "Português  ·  Letreiros", seja o nome "Signs & Songs",
        // "Forced" ou a flag do arquivo — a pessoa precisa saber que essa nao
        // traduz o dialogo.
        if (letreiro)
          snprintf(f->rotulo, sizeof f->rotulo, "%s%s%s",
                   f->idioma[0] ? i18n(ling_nome(f->idioma)) : "",
                   f->idioma[0] ? "  \xc2\xb7  " : "", i18n(ling_tipo_legenda_rotulo(f->tipoLeg)));
        // O NOME da faixa ("SDH", "Full") e o que separa duas legendas do
        // MESMO idioma. Sem ele o dono ve "Portugues" tres vezes e escolhe no
        // escuro — e essa e justamente a lista que ele reclamou. Nome que e so
        // o idioma ("Português", uma palavra) nao repete o que ja esta ali.
        else if (m->nome[0] && !(peloNome && !strchr(m->nome, ' ')))
          snprintf(f->rotulo, sizeof f->rotulo, "%s%s%s",
                   f->idioma[0] ? i18n(ling_nome(f->idioma)) : "",
                   f->idioma[0] ? "  \xc2\xb7  " : "", m->nome);
        else if (f->idioma[0])
          snprintf(f->rotulo, sizeof f->rotulo, "%s", i18n(ling_nome(f->idioma)));
      }
    }
    fflush(stdout); }
  return casou;
}

// The audio selector over the current tracks (select.h). Called when the track
// list arrives and again when the title's original language arrives later.
static int faixasVideoDv, faixasDvPerdeTrueHd;   // set by the TV backend
void video_reaplicar_audio(void) {
  SelTrack t[NV_FAIXA_MAX];
  SelAudioIn in = { t, nAudio, ling_original(), audioesc_lembrada(), audioesc_binge(),
                    faixasVideoDv, faixasDvPerdeTrueHd };
  SelAudioOut out;
  int i;
  if (nAudio < 2) return;
  memset(t, 0, sizeof t);
  for (i = 0; i < nAudio; i++) {
    t[i].t.idioma = faixaAudio[i].idioma; t[i].t.codec = faixaAudio[i].codec;
    t[i].t.rotulo = faixaAudio[i].rotulo; t[i].t.canais = faixaAudio[i].canais;
    t[i].t.dts = audioesc_dts_truehd(faixaAudio[i].codec, faixaAudio[i].rotulo); t[i].t.pode = 1;
    t[i].t.numero = faixaAudio[i].numero;
#ifdef FAIXAS_SEM_TRUEHD
    if (strcasestr(faixaAudio[i].codec, "truehd")) t[i].t.pode = 0;
#endif
    t[i].name = faixaAudio[i].nome;
  }
  sel_audio(&in, &out);
  if (out.index >= 0 && out.index != audioAtual) {
    printf("[video] audio selector (%s): %s (track %d of %d)\n",
           out.why == SEL_AUDIO_REMEMBERED ? "picked by hand" : "original", faixaAudio[out.index].rotulo,
           out.index + 1, nAudio);
    fflush(stdout);
    // Direto, e nao por audioAoCarregar: aquele campo e da RECUPERACAO (pipeline morto).
    if (audioAoCarregar < 0) video_escolher_audio(out.index);
  }
}
