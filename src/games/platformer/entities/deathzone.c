#include "constants.h"
#include "entities.h"

bool deathzone_create(BrRegistry *registry, const Assets *assets) {
  assert(registry);
  assert(assets);

  if (!tile_row_create(registry, assets->textures.deathzone_texture,
                       LAYER_DEATHZONE, DEATHZONE_Y, DEATHZONE_TILES)) {
    BR_LOG_ERROR("Failed to create deathzone tiles");
    return false;
  }

  BR_LOG_DEBUG("Created %d deathzone tiles at y %d", DEATHZONE_TILES,
               DEATHZONE_Y);
  return true;
}
