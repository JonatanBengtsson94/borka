#include "borka.h"
#include "collision_layer.h"
#include "components/components.h"
#include "entities.h"
#include "render_layer.h"

bool brick_create(GameState *game, BrickType type, BrVec2 position) {
  assert(game);
  BrRegistry *registry = game->app->registry;

  BrEntity brick = br_entity_create(registry);
  if (brick == BR_INVALID_ENTITY)
    return false;

  BrTextureRegion region = {0};
  switch (type) {
  case BRICK_RED:
    region = game->textures.brick_red;
    break;
  case BRICK_GREEN:
    region = game->textures.brick_green;
    break;
  case BRICK_BLUE:
    region = game->textures.brick_blue;
    break;
  }
  assert(region.texture);

  BrPosition pos = {position.x, position.y};
  BrRenderable brick_sprite = {.type = BR_RENDERABLE_TEXTURE_REGION,
                               .layer = RENDER_LAYER_WORLD,
                               .region.region = region};
  BrCollider brick_collider = {.size = region.size, .layer = LAYER_BRICK};
  Brick brick_data = {.type = type};
  br_component_add(registry, brick, BR_COMPONENT_POSITION, &pos);
  br_component_add(registry, brick, BR_COMPONENT_RENDERABLE, &brick_sprite);
  br_component_add(registry, brick, BR_COMPONENT_COLLIDER, &brick_collider);
  br_component_add(registry, brick, COMPONENT_BRICK, &brick_data);
  game->enemies_alive++;
  return true;
}
