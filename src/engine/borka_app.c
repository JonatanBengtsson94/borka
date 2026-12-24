#include "borka_app.h"
#include "animation/br_animation.h"
#include "audio/br_audio.h"
#include "borka_camera.h"
#include "borka_log.h"
#include "borka_time.h"
#include "component/br_component.h"
#include "console/br_console.h"
#include "ecs/br_registry.h"
#include "log/br_logger.h"
#include "physics/br_physics.h"
#include "render/br_renderer.h"
#include "scene/br_scene_manager.h"
#include "system/br_system.h"
#include "tilemap/br_tilemap.h"
#include "window/br_window.h"

#define MAX_FPS 500
// Seconds. A longer step can move things so far that they end up on the other
// side of what they should have collided with.
#define MAX_DELTA_TIME 0.05
// Shown where nothing is drawn.
#define CLEAR_COLOR 0xFF000000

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
  br_physics_destroy(app->physics);
  br_scene_manager_destroy(app->scene_manager);
  br_console_destroy(app->console);
  br_audio_shutdown();
  br_logger_shutdown();
  free(app);
}

static bool execute_quit(const char *arguments, void *user_data) {
  (void)arguments;
  BrApp *app = user_data;

  BR_LOG_INFO("Quitting");
  app->should_shutdown = true;
  return true;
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

  if (!br_components_register(registry) || !br_systems_register(registry)) {
    BR_LOG_ERROR("Failed to set up the engine's part of the registry");
    goto error;
  }

  app->console = br_console_create();
  if (!app->console) {
    BR_LOG_ERROR("Failed to create console");
    goto error;
  }

  if (!br_audio_register_command(app->console)) {
    BR_LOG_ERROR("Failed to register volume command");
    goto error;
  }

  if (!br_console_register_command(app->console, "quit", "Close the game",
                                   execute_quit, app)) {
    BR_LOG_ERROR("Failed to register quit command");
    goto error;
  }

  app->scene_manager = br_scene_manager_create(app->registry, app->console);
  if (!app->scene_manager) {
    BR_LOG_ERROR("Failed to create scene manager");
    goto error;
  }

  app->physics = br_physics_create();
  if (!app->physics) {
    BR_LOG_ERROR("Failed to create physics");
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

static void update_animations(BrApp *app) {
  double delta_time = app->delta_time;
  if (app->paused)
    delta_time = 0;

  br_animation_update(app->registry, delta_time);
  BrTilemap *map = br_scene_manager_get_tilemap(app->scene_manager);
  if (map)
    br_tilemap_update(map, delta_time);
}

static void draw_frame(BrApp *app) {
  BrVec2 world_offset = br_camera_get_offset(app->registry);
  br_scene_manager_draw_tiles(app->scene_manager, app->renderer, world_offset);
  br_renderer_draw_entities(app->renderer, app->registry, world_offset);
  br_renderer_present(app->renderer);
}

static void limit_frame_rate(double frame_start) {
  double time_left = 1.0 / MAX_FPS - (br_time_get() - frame_start);
  if (time_left > 0)
    br_time_sleep(time_left * 1e9);
}

bool br_app_update(BrApp *app) {
  assert(app);

  // The first frame has none before it, and shouldn't count the time it took to
  // start the game.
  bool is_first = app->frame_start == 0;
  if (!is_first) {
    // After the game's update, so that what it starts to play is drawn at once.
    update_animations(app);
    draw_frame(app);
    limit_frame_rate(app->frame_start);
  }
  // Not in draw_frame(), since clearing there would discard what the game has
  // drawn itself during its update.
  br_renderer_clear(app->renderer, CLEAR_COLOR);

  double now = br_time_get();
  app->delta_time = 0;
  if (!is_first)
    app->delta_time = now - app->frame_start;
  if (app->delta_time > MAX_DELTA_TIME) {
    BR_LOG_DEBUG("Slow frame of %.0f ms, counted as %.0f ms",
                 app->delta_time * 1000, MAX_DELTA_TIME * 1000);
    app->delta_time = MAX_DELTA_TIME;
  }
  app->frame_start = now;

  br_console_poll_terminal(app->console);

  if (app->paused)
    br_physics_clear_hits(app->physics);
  else
    br_physics_update(app->physics, app->registry,
                      br_scene_manager_get_tilemap(app->scene_manager),
                      app->delta_time);

  if (app->should_shutdown)
    BR_LOG_DEBUG("App is shutting down");
  return !app->should_shutdown;
}

static BrEvent handle_window_event(BrApp *app, BrWindowEvent window_event) {
  BrEvent event = {0};
  switch (window_event.type) {
  case BR_WINDOW_EVENT_CLOSE:
    BR_LOG_DEBUG("Window close requested");
    app->should_shutdown = true;
    event.type = BR_EVENT_WINDOW_CLOSE;
    break;
  case BR_WINDOW_EVENT_RESIZE:
    BR_LOG_TRACE("Window resized to %dx%d", window_event.data.resize.width,
                 window_event.data.resize.height);
    br_renderer_resize(app->renderer, window_event.data.resize.width,
                       window_event.data.resize.height);
    event.type = BR_EVENT_WINDOW_RESIZE;
    event.data.resize.width = window_event.data.resize.width;
    event.data.resize.height = window_event.data.resize.height;
    break;
  case BR_WINDOW_EVENT_KEY_PRESSED:
    event.type = BR_EVENT_KEY_PRESSED;
    event.data.keycode = window_event.data.keycode;
    break;
  case BR_WINDOW_EVENT_KEY_RELEASED:
    event.type = BR_EVENT_KEY_RELEASED;
    event.data.keycode = window_event.data.keycode;
    break;
  }
  return event;
}

bool br_app_poll_event(BrApp *app, BrEvent *out_event) {
  assert(app);
  assert(out_event);

  BrWindowEvent window_event;
  if (br_window_poll_events(app->window, &window_event)) {
    *out_event = handle_window_event(app, window_event);
    return true;
  }

  // Last, so that a scene loaded by one of the events above starts this frame.
  const BrScene *scene = br_scene_manager_poll(app->scene_manager);
  if (!scene)
    return false;
  br_physics_clear_hits(app->physics); // Their entities are gone.
  *out_event = (BrEvent){.type = BR_EVENT_SCENE_LOADED, .data.scene = scene};
  return true;
}
