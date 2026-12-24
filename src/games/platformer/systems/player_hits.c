#include "collision_layer.h"
#include "systems.h"

void system_player_hits(const BrPhysics *physics) {
  assert(physics);

  int count;
  const BrHit *hits = br_physics_get_hits(physics, &count);
  for (int i = 0; i < count; i++) {
    if (hits[i].layer == LAYER_DEATHZONE) {
      BR_LOG_TRACE("%u is in a deathzone", hits[i].entity);
      // TODO: Kill player
    }
  }
}
