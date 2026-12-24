#include "collision_layer.h"
#include "components/components.h"
#include "constants.h"
#include "entities.h"

static bool create_wall(BrRegistry *registry, BrPosition pos, BrVec2 size,
                        CollisionLayer layer) {
  BrEntity wall = br_entity_create(registry);
  if (wall == BR_INVALID_ENTITY)
    return false;

  BrCollider col = {.size = size, .layer = layer};
  br_component_add(registry, wall, BR_COMPONENT_POSITION, &pos);
  br_component_add(registry, wall, BR_COMPONENT_COLLIDER, &col);
  return true;
}

bool walls_create(GameState *game) {
  assert(game);
  BrRegistry *registry = game->app->registry;
  BrVec2 side = {1, GAME_HEIGHT};
  BrVec2 flat = {GAME_WIDTH, 1};
  return create_wall(registry, (BrPosition){0, 0}, side, LAYER_WALL) &&
         create_wall(registry, (BrPosition){GAME_WIDTH, 0}, side, LAYER_WALL) &&
         create_wall(registry, (BrPosition){0, -1}, flat, LAYER_WALL) &&
         create_wall(registry, (BrPosition){0, GAME_HEIGHT}, flat, LAYER_FLOOR);
}
