#include "br_app.h"
#include "audio/br_audio.h"
#include "borka_log.h"
#include "borka_time.h"
#include "console/br_console.h"
#include "ecs/br_registry.h"
#include "log/br_logger.h"
#include "render/br_renderer.h"
#include "window/br_window.h"

// Seconds. A longer frame, e.g. while the process was paused, would move things
// so far at once that they pass through whatever they should collide with.
#define MAX_DELTA_TIME 0.05

static BrAppLoop app_loop;
static double last_frame;

static void app_cleanup(BrApp *app) {
  if (!app) {
    return;
  }
  if (app->renderer) {
    br_renderer_destroy(app->renderer);
  }
  if (app->window) {
    br_window_destroy(app->window);
  }
  if (app->registry) {
    br_registry_destroy(app->registry);
  }
  br_console_destroy(app->console);
  br_audio_shutdown();
  br_logger_shutdown();
  free(app);
}

BrApp *br_app_create(const char *title, int width, int height) {
  assert(title);
  assert(width > 0 && height > 0);

  if (!br_logger_init(title)) {
    BR_LOG_ERROR("Failed to initialize logging system");
    return NULL;
  }

  if (!br_audio_init()) {
    BR_LOG_ERROR("Failed to initialize audio system");
    return NULL;
  }

  BrApp *app = calloc(1, sizeof(BrApp));
  if (!app) {
    BR_LOG_ERROR("Failed to allocate app");
    goto error;
  }
  app->should_shutdown = false;

  BrRegistry *registry = br_registry_create();
  if (!registry) {
    BR_LOG_ERROR("Failed to create registry");
    goto error;
  }
  app->registry = registry;

  app->console = br_console_create();
  if (!app->console) {
    BR_LOG_ERROR("Failed to create console");
    goto error;
  }

  app->window = br_window_create(title, width, height);
  if (!app->window) {
    BR_LOG_ERROR("Failed to create window");
    goto error;
  }

  app->renderer = br_renderer_create(app->window);
  if (!app->renderer) {
    BR_LOG_ERROR("Failed to create renderer");
    goto error;
  }

  return app;

error:
  app_cleanup(app);
  return NULL;
}

void br_app_destroy(BrApp *app) { app_cleanup(app); }

void br_app_step(BrApp *app) {
  assert(app);

  double now = br_time_get();
  double delta_time = now - last_frame;
  last_frame = now;

  if (delta_time > MAX_DELTA_TIME) {
    BR_LOG_TRACE("Frame took %.3f s, capping it at %.3f s", delta_time,
                 MAX_DELTA_TIME);
    delta_time = MAX_DELTA_TIME;
  }

  BrEvent e;
  while (br_window_poll_events(app->window, &e)) {
    switch (e.type) {
    case BR_EVENT_WINDOW_CLOSE:
      app->should_shutdown = true;
      break;

    case BR_EVENT_WINDOW_RESIZE:
      br_renderer_resize(app->renderer, e.data.resize.width,
                         e.data.resize.height);
      break;

    default:
      app_loop.handle_event(app_loop.data, e);
      break;
    }
  }

  br_console_poll_terminal(app->console);
  app_loop.update(app_loop.data, delta_time);
}

void br_app_run(BrApp *app, BrAppLoop loop) {
  assert(app);
  assert(loop.handle_event && loop.update);
  // Every frame would be longer than the cap, and the game in slow motion.
  assert(loop.max_fps > 1 / MAX_DELTA_TIME);

  BR_LOG_DEBUG("Starting main loop, at most %d frames per second",
               loop.max_fps);
  app_loop = loop;
  last_frame = br_time_get();
  br_app_loop(app, loop.max_fps);
  BR_LOG_DEBUG("Main loop ended");
}
