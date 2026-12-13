// The size guide's track lists (video.h, video_faixas_amostra). Included where the lists live.
static void faixasAmostraPreencher(VideoFaixa *a, VideoFaixa *l) {
  static const char *const AUDIO[3] = { "English \xc2\xb7 Atmos 5.1", "Portugu\xc3\xaas \xc2\xb7 5.1", "A sample track with a very long name \xc2\xb7 2.0" };
  static const char *const LEG[4] = { "English", "Portugu\xc3\xaas", "English (SDH)", "A sample subtitle with a very long name" };
  static const char *const LINGUA[4] = { "en", "pt", "en", "fr" };
  for (int i = 0; i < 4; i++) {
    VideoFaixa *f = i < 3 ? &a[i] : NULL;
    if (f) {
      memset(f, 0, sizeof *f);
      snprintf(f->rotulo, sizeof f->rotulo, "%s", AUDIO[i]);
      snprintf(f->idioma, sizeof f->idioma, "%s", LINGUA[i]);
      f->numero = i; f->ordinalMkv = -1; f->canais = i < 2 ? 6 : 2; f->stream_index = f->stream_id = -1;
    }
    memset(&l[i], 0, sizeof l[i]);
    snprintf(l[i].rotulo, sizeof l[i].rotulo, "%s", LEG[i]);
    snprintf(l[i].idioma, sizeof l[i].idioma, "%s", LINGUA[i]);
    l[i].numero = i; l[i].ordinalMkv = -1; l[i].stream_index = l[i].stream_id = -1;
  }
}
