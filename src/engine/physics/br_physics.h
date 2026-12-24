#ifndef BR_PHYSICS_H
#define BR_PHYSICS_H

#include "borka_physics.h"
#include "borka_tilemap.h"

BrPhysics *br_physics_create(void);
// Accepts NULL and does nothing.
void br_physics_destroy(BrPhysics *physics);

// Replaces the hits of the last update. The map is NULL if there are no tiles.
void br_physics_update(BrPhysics *physics, BrRegistry *registry,
                       const BrTilemap *map, double delta_time);
// For when the entities in them are gone, or the game has handled them already.
void br_physics_clear_hits(BrPhysics *physics);

#endif // BR_PHYSICS_H
