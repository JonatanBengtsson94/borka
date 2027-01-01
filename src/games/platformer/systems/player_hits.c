#include "collision_layer.h"
#include "components/components.h"
#include "systems.h"

static void pick_up(BrRegistry *registry, BrEntity entity, Powerups *powerups) {
  const PowerupPickup *pickup =
      br_component_get(registry, COMPONENT_POWERUP_PICKUP, entity);
  powerups_give(powerups, pickup->type);

  BR_LOG_DEBUG("Destroying picked up powerup entity %u", entity);
  br_entity_destroy(registry, entity);
}

// Only the player has a mask, so a pickup is never part of more than one hit
// and can be destroyed right away.
void system_player_hits(BrRegistry *registry, const BrPhysics *physics,
                        Powerups *powerups) {
  assert(registry);
  assert(physics);
  assert(powerups);

  int count;
  const BrHit *hits = br_physics_get_hits(physics, &count);
  for (int i = 0; i < count; i++) {
    switch (hits[i].layer) {
    case LAYER_DEATHZONE:
      BR_LOG_TRACE("%u is in a deathzone", hits[i].entity);
      // TODO: Kill player
      break;
    case LAYER_POWERUP:
      pick_up(registry, hits[i].other, powerups);
      break;
    }
  }
}
