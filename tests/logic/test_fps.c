// UI frame-rate choices: what each one means in Hz and how long a frame must wait.
#include "fpslimit.h"
#include "t.h"

static void automatic_never_waits(void) {
  CHECK_EQ(fps_ui_hz(0), 0);
  CHECK(fps_ui_espera_ms(0, 0.0) == 0.0);
  CHECK(fps_ui_espera_ms(0, 1000.0) == 0.0);
}
static void choices_map_to_their_rates(void) {
  const int want[FPS_UI_N] = { 0, 30, 60, 120, 144, 180 };
  for (int i = 0; i < FPS_UI_N; i++) CHECK_EQ(fps_ui_hz(i), want[i]);
  CHECK_EQ(fps_ui_hz(-1), 0);       // out of range falls back to Automatic
  CHECK_EQ(fps_ui_hz(FPS_UI_N), 0);
}
static void a_limited_frame_waits_for_the_rest_of_its_slot(void) {
  double w = fps_ui_espera_ms(1, 10.0);   // 30 fps: 33.33 ms slot
  CHECK(w > 23.3 && w < 23.4);
  w = fps_ui_espera_ms(5, 2.0);           // 180 fps: 5.55 ms slot
  CHECK(w > 3.5 && w < 3.6);
  CHECK(fps_ui_espera_ms(2, 40.0) == 0.0);  // already late: no wait, no catch-up
}

int main(void) {
  RUN(automatic_never_waits);
  RUN(choices_map_to_their_rates);
  RUN(a_limited_frame_waits_for_the_rest_of_its_slot);
  return T_END("fps");
}
