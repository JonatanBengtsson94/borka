#include "constants.h"
#include "entities.h"

bool ground_create(BrRegistry *registry, const Assets *assets) {
  assert(registry);
  assert(assets);

  if (!tile_row_create(registry, assets->textures.ground_texture,
                       LAYER_TERRAIN, GROUND_Y, GROUND_TILES)) {
    BR_LOG_ERROR("Failed to create ground tiles");
    return false;
  }

  BR_LOG_DEBUG("Created %d ground tiles at y %d", GROUND_TILES, GROUND_Y);
  return true;
}
