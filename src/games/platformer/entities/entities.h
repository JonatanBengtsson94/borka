#ifndef ENTITIES_H
#define ENTITIES_H

#include "assets/assets.h"
#include "borka.h"
#include "components/components.h"
#include "tile_grid.h"

// Drawn from the top left of the screen, behind everything else. The texture is
// borrowed and must outlive the entity.
BrEntity background_create(BrRegistry *registry, BrTexture *texture);
// On failure the entities created so far are left for the caller to destroy.
bool main_menu_create(BrRegistry *registry, const Assets *assets);
BrEntity player_create(BrRegistry *registry, const Assets *assets);
// The grid must be loaded, and must outlive the entity.
BrEntity tilemap_create(BrRegistry *registry, const TileGrid *grid);

#endif // ENTITIES_H
