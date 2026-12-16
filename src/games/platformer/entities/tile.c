#include "components/components.h"
#include "constants.h"
#include "entities.h"

bool tile_row_create(BrRegistry *registry, BrTexture *texture, Layer layer,
                     int y, int count) {
  assert(registry);
  assert(texture);
  assert(texture->size.x == TILE_SIZE && texture->size.y == TILE_SIZE);
  assert(count > 0 && count <= MAX_ENTITIES);

  Renderable ren = {.type = RENDERABLE_TEXTURE,
                    .layer = RENDER_LAYER_TERRAIN,
                    .texture.texture = texture};
  Collider col = {.size = {TILE_SIZE, TILE_SIZE},
                  .layer = layer,
                  .mask = LAYER_PLAYER};

  // Every tile created so far, so a failure can undo the whole row.
  BrEntity tiles[MAX_ENTITIES];
  int created = 0;

  for (int i = 0; i < count; i++) {
    BrEntity tile = br_entity_create(registry);
    if (tile == BR_INVALID_ENTITY) {
      BR_LOG_ERROR("Failed to create tile entity");
      goto error;
    }
    tiles[created++] = tile;

    Position pos = {i * TILE_SIZE, y};

    if (!br_component_add(registry, tile, COMPONENT_POSITION, &pos)) {
      BR_LOG_ERROR("Failed to add position component");
      goto error;
    }
    if (!br_component_add(registry, tile, COMPONENT_RENDERABLE, &ren)) {
      BR_LOG_ERROR("Failed to add renderable component");
      goto error;
    }
    if (!br_component_add(registry, tile, COMPONENT_COLLIDER, &col)) {
      BR_LOG_ERROR("Failed to add collider component");
      goto error;
    }
    BR_LOG_TRACE("Created tile %u on layer %d at (%.1f, %.1f)", tile, layer,
                 pos.x, pos.y);
  }
  return true;

error:
  BR_LOG_DEBUG("Destroying %d tiles after failure", created);
  for (int i = 0; i < created; i++)
    br_entity_destroy(registry, tiles[i]);
  return false;
}
