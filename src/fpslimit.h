#ifndef NV_FPSLIMIT_H
#define NV_FPSLIMIT_H
// UI frame-rate choices (Settings > Desempenho). Index 0 = Automatic: follow the monitor (vsync).
#define FPS_UI_N 6
static inline int fps_ui_hz(int escolha) {
  static const int HZ[FPS_UI_N] = { 0, 30, 60, 120, 144, 180 };
  return escolha > 0 && escolha < FPS_UI_N ? HZ[escolha] : 0;
}
// Milliseconds to wait at the end of a frame so a limited choice keeps its rate; 0 = do not wait.
static inline double fps_ui_espera_ms(int escolha, double decorridoMs) {
  int hz = fps_ui_hz(escolha);
  double alvo = hz ? 1000.0 / hz : 0.0;
  return hz && decorridoMs < alvo ? alvo - decorridoMs : 0.0;
}
#endif
