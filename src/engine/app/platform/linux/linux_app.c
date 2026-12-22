#include "pch.h"

#include "app/br_app.h"
#include "borka_time.h"

void br_app_loop(BrApp *app, int max_fps) {
  assert(app);
  assert(max_fps > 0);

  const double target_frame = 1.0 / max_fps;

  while (!app->should_shutdown) {
    double frame_start = br_time_get();
    br_app_step(app);

    double frame_time = br_time_get() - frame_start;
    if (frame_time < target_frame) {
      int ns = (target_frame - frame_time) * 1e9;
      br_time_sleep(ns);
    }
  }
}
