#include "pch.h"

#include "app/br_app.h"
#include "audio/br_audio.h"
#include "borka_log.h"
#include <emscripten/emscripten.h>
#include <emscripten/html5.h>

static void run_frame(void *data) {
  BrApp *app = data;
  br_app_step(app);

  if (app->should_shutdown) {
    BR_LOG_WARN("Main loop stopped, reload the page to start again");
    emscripten_cancel_main_loop();
    // Nothing handles key events any more, so leave them to the browser.
    emscripten_html5_remove_all_event_listeners();
    // Music would otherwise keep looping.
    br_audio_shutdown();
  }
}

void br_app_loop(BrApp *app, int max_fps) {
  assert(app);
  (void)max_fps;

  // A frame rate of 0 follows the screen's refresh rate. The last argument
  // makes this call never return, so that main() does not go on to shut down
  // the app while the browser still runs its frames.
  emscripten_set_main_loop_arg(run_frame, app, 0, true);
}
