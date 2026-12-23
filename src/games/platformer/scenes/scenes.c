#include "scenes.h"
#include "entities/entities.h"

// See tile_grid_load for what each character is.
static const char *const SANDBOX_ROWS[] = {
    "................",
    "................",
    "................",
    "................",
    "................",
    "................",
    "................",
    "................",
    "................",
    "................",
    "................",
    "................",
    "##############..",
    "................",
    "xxxxxxxxxxxxxxxx",
};

static void unload_scene(Game *game) {
  BR_LOG_DEBUG("Unloading scene %d", game->scene);
  BrRegistry *registry = game->app->registry;
  for (BrEntity entity = 0; entity < MAX_ENTITIES; entity++) {
    if (br_entity_is_alive(registry, entity))
      br_entity_destroy(registry, entity);
  }
  tile_grid_destroy(&game->tile_grid);
  game->scene = SCENE_NONE;
}

bool scene_load(Game *game, SceneId scene) {
  assert(game);
  assert(game->app);
  assert(scene != SCENE_NONE);

  unload_scene(game);
  BR_LOG_DEBUG("Loading scene %d", scene);

  switch (scene) {
  case SCENE_NONE:
    // Ruled out by the assert above.
    break;

  case SCENE_MAIN_MENU:
    if (!main_menu_create(game->app->registry, &game->assets)) {
      BR_LOG_ERROR("Failed to create main menu");
      goto error;
    }
    break;

  case SCENE_SANDBOX:
    if (background_create(game->app->registry,
                          game->assets.textures.cave_background_texture) ==
        BR_INVALID_ENTITY) {
      BR_LOG_ERROR("Failed to create sandbox background");
      goto error;
    }

    if (player_create(game->app->registry, &game->assets) ==
        BR_INVALID_ENTITY) {
      BR_LOG_ERROR("Failed to create player");
      goto error;
    }

    if (!tile_grid_load(&game->tile_grid, SANDBOX_ROWS,
                        sizeof(SANDBOX_ROWS) / sizeof(SANDBOX_ROWS[0]),
                        &game->assets)) {
      BR_LOG_ERROR("Failed to load sandbox tile grid");
      goto error;
    }

    if (tilemap_create(game->app->registry, &game->tile_grid) ==
        BR_INVALID_ENTITY) {
      BR_LOG_ERROR("Failed to create tilemap");
      goto error;
    }
    break;
  }

  game->scene = scene;
  BR_LOG_DEBUG("Loaded scene %d", scene);
  return true;

error:
  BR_LOG_ERROR("Failed to load scene %d", scene);
  unload_scene(game);
  return false;
}
