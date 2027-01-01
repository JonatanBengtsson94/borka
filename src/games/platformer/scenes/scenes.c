#include "scenes.h"
#include "constants.h"
#include "entities/entities.h"
#include "render_layer.h"

typedef enum {
  ENTITY_CAMERA,
  ENTITY_PLAYER,
  ENTITY_POWERUP_AIRSTRAFE,
  ENTITY_CAVE_BACKGROUND,
  ENTITY_MENU_BACKGROUND,
  ENTITY_MENU_SPLASH,
  ENTITY_MENU_PROMPT,
} EntityType;

static const char *const ENTITY_NAMES[] = {
    [ENTITY_CAMERA] = "camera",
    [ENTITY_PLAYER] = "player",
    [ENTITY_POWERUP_AIRSTRAFE] = "powerup_airstrafe",
    [ENTITY_CAVE_BACKGROUND] = "cave_background",
    [ENTITY_MENU_BACKGROUND] = "menu_background",
    [ENTITY_MENU_SPLASH] = "menu_splash",
    [ENTITY_MENU_PROMPT] = "menu_prompt",
};

void scenes_register(Game *game) {
  assert(game);
  assert(game->app);
  BrSceneSetup setup = {
      .entity_names = ENTITY_NAMES,
      .entity_type_count = sizeof(ENTITY_NAMES) / sizeof(ENTITY_NAMES[0]),
      .tile_types = game->assets.tile_types,
      .tile_type_count = TILE_TYPE_COUNT,
      .tile_size = TILE_SIZE,
      .tile_draw_layer = RENDER_LAYER_TERRAIN,
  };
  br_scene_manager_setup(game->app->scene_manager, &setup);
}

static bool create_entity(Game *game, EntityType type, BrVec2 position) {
  const Textures *textures = &game->assets.textures;

  switch (type) {
  case ENTITY_CAMERA:
    return br_camera_create(game->app->registry, position,
                            (BrVec2){GAME_WIDTH, GAME_HEIGHT}) !=
           BR_INVALID_ENTITY;
  case ENTITY_PLAYER:
    return player_create(game, position);
  case ENTITY_POWERUP_AIRSTRAFE:
    return powerup_pickup_create(game, POWERUP_AIRSTRAFE,
                                 textures->airstrafe_texture, position);
  case ENTITY_CAVE_BACKGROUND:
    return cave_background_create(game, position);
  case ENTITY_MENU_BACKGROUND:
    return background_create(game, textures->menu_background_texture, position);
  case ENTITY_MENU_SPLASH:
    return menu_splash_create(game, position);
  case ENTITY_MENU_PROMPT:
    return menu_prompt_create(game, position);
  }
  return false;
}

void scene_create(Game *game, const BrScene *scene) {
  assert(game);
  assert(scene);

  for (int i = 0; i < scene->entity_count; i++) {
    BrSceneEntity entity = scene->entities[i];
    if (!create_entity(game, entity.type, entity.position))
      BR_LOG_ERROR("Failed to create %s", ENTITY_NAMES[entity.type]);
  }
  BR_LOG_DEBUG("Created scene \"%s\"", scene->name);
}
