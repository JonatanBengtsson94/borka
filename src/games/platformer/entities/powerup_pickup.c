#include "collision_layer.h"
#include "components/components.h"
#include "constants.h"
#include "entities.h"
#include "render_layer.h"

bool powerup_pickup_create(Game *game, PowerupType type, BrTexture *texture,
                           BrVec2 position) {
  assert(game);
  assert(texture);
  BrRegistry *registry = game->app->registry;

  BrEntity entity = br_entity_create(registry);
  if (entity == BR_INVALID_ENTITY) {
    BR_LOG_ERROR("Failed to create powerup pickup entity");
    return false;
  }

  BrPosition pos = {position.x, position.y};
  BrRenderable ren = {.type = BR_RENDERABLE_TEXTURE,
                      .layer = RENDER_LAYER_WORLD,
                      .texture.texture = texture};
  BrCollider collider = {.size = {POWERUP_PICKUP_SIZE, POWERUP_PICKUP_SIZE},
                         .layer = LAYER_POWERUP};
  PowerupPickup pickup = {.type = type};

  if (!br_component_add(registry, entity, BR_COMPONENT_POSITION, &pos)) {
    BR_LOG_ERROR("Failed to add position component");
    goto error;
  }
  if (!br_component_add(registry, entity, BR_COMPONENT_RENDERABLE, &ren)) {
    BR_LOG_ERROR("Failed to add renderable component");
    goto error;
  }
  if (!br_component_add(registry, entity, BR_COMPONENT_COLLIDER, &collider)) {
    BR_LOG_ERROR("Failed to add collider component");
    goto error;
  }
  if (!br_component_add(registry, entity, COMPONENT_POWERUP_PICKUP, &pickup)) {
    BR_LOG_ERROR("Failed to add powerup pickup component");
    goto error;
  }

  BR_LOG_DEBUG("Created powerup pickup entity %u of type %d at (%.1f, %.1f)",
               entity, type, pos.x, pos.y);
  return true;

error:
  br_entity_destroy(registry, entity);
  return false;
}
