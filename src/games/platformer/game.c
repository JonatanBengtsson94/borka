#include "game.h"
#include "components/components.h"
#include "scenes/scenes.h"
#include "systems/systems.h"
#include "variables.h"
#include <string.h>

void game_shutdown(Game *game) {
  assert(game);
  BR_LOG_DEBUG("Shutting down game");
  assets_destroy(&game->assets);
}

bool game_init(Game *game) {
  assert(game);
  assert(game->app);
  BR_LOG_DEBUG("Initializing game");

  if (!components_register(game->app->registry)) {
    BR_LOG_ERROR("Failed to register components");
    goto error;
  }

  if (!systems_register(game->app->registry)) {
    BR_LOG_ERROR("Failed to register systems");
    goto error;
  }

  if (!variables_register(game->app->console)) {
    BR_LOG_ERROR("Failed to register variables");
    goto error;
  }

  if (!powerups_register(&game->powerups, game->app->console)) {
    BR_LOG_ERROR("Failed to register powerup command");
    goto error;
  }

  if (!assets_load(&game->assets)) {
    BR_LOG_ERROR("Failed to load assets");
    goto error;
  }

  scenes_register(game);
  if (!br_scene_manager_load(game->app->scene_manager, SCENE_MAIN_MENU)) {
    BR_LOG_ERROR("Failed to load main menu scene");
    goto error;
  }

  BR_LOG_DEBUG("Game initialized");
  return true;

error:
  game_shutdown(game);
  return false;
}

void game_handle_event(Game *game, BrEvent event) {
  assert(game);
  assert(game->app);

  if (event.type == BR_EVENT_SCENE_LOADED) {
    scene_create(game, event.data.scene);
    return;
  }
  if (event.type != BR_EVENT_KEY_PRESSED &&
      event.type != BR_EVENT_KEY_RELEASED) {
    BR_LOG_TRACE("Ignoring non-key event of type %d", event.type);
    return;
  }

  // The key that starts the game is not forwarded, or starting with the jump
  // key would make the player jump.
  BrSceneManager *scenes = game->app->scene_manager;
  if (strcmp(br_scene_manager_get_name(scenes), SCENE_MAIN_MENU) == 0) {
    if (event.type != BR_EVENT_KEY_PRESSED)
      return;

    BR_LOG_DEBUG("Key %d pressed in main menu, starting game",
                 event.data.keycode);
    if (!br_scene_manager_load(scenes, SCENE_SANDBOX))
      BR_LOG_ERROR("Failed to load sandbox scene");
    return;
  }

  system_input(game->app->registry, event);
}

// The engine has just moved everything. This reacts to that first, and then
// decides how things move next.
void game_update(Game *game, double delta_time) {
  system_player_hits(game->app->registry, game->app->physics, &game->powerups);
  system_camera(game->app->registry);
  system_animation_select(game->app->registry, &game->assets.animations);

  system_player_actions(game->app->registry, &game->powerups);
  system_gravity(game->app->registry, delta_time);
}
