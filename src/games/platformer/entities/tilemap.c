#include "components/components.h"
#include "entities.h"

BrEntity tilemap_create(BrRegistry *registry, const TileGrid *grid) {
  assert(registry);
  assert(grid);
  assert(grid->tiles);

  BrEntity entity = br_entity_create(registry);
  if (entity == BR_INVALID_ENTITY) {
    BR_LOG_ERROR("Failed to create tilemap entity");
    return BR_INVALID_ENTITY;
  }

  Position pos = {0, 0};
  Tilemap tilemap = {.grid = grid};

  if (!br_component_add(registry, entity, COMPONENT_POSITION, &pos)) {
    BR_LOG_ERROR("Failed to add position component");
    goto error;
  }
  if (!br_component_add(registry, entity, COMPONENT_TILEMAP, &tilemap)) {
    BR_LOG_ERROR("Failed to add tilemap component");
    goto error;
  }

  BR_LOG_DEBUG("Created %dx%d tilemap entity %u at (%.1f, %.1f)", grid->size.x,
               grid->size.y, entity, pos.x, pos.y);
  return entity;

error:
  br_entity_destroy(registry, entity);
  return BR_INVALID_ENTITY;
}
