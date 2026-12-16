#ifndef ENTITIES_H
#define ENTITIES_H

#include "assets/assets.h"
#include "borka.h"
#include "components/components.h"

BrEntity player_create(BrRegistry *registry, const Assets *assets);
bool ground_create(BrRegistry *registry, const Assets *assets);
bool deathzone_create(BrRegistry *registry, const Assets *assets);
// Creates a row of tiles that collide with the player, from the left edge of
// the screen with its top at y. Creates none of them on failure.
bool tile_row_create(BrRegistry *registry, BrTexture *texture, Layer layer,
                     int y, int count);

#endif // ENTITIES_H
