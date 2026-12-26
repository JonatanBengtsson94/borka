#include "components/components.h"
#include "systems.h"
#include "variables.h"

void system_player_actions(BrRegistry *registry, const Powerups *powerups) {
  assert(registry);
  assert(powerups);

  BrQuery *query = br_query_begin(registry, SYSTEM_PLAYER_ACTIONS);
  while (br_query_next(query)) {
    InputControlled *ic =
        br_query_get_component(query, COMPONENT_INPUT_CONTROLLED);
    BrVelocity *v = br_query_get_component(query, BR_COMPONENT_VELOCITY);
    Facing *f = br_query_get_component(query, COMPONENT_FACING);
    BrCollider *c = br_query_get_component(query, BR_COMPONENT_COLLIDER);

    assert(ic);
    assert(v);
    assert(f);
    assert(c);

    int horizontal = 0;

    if (ic->left_pressed && !ic->right_pressed)
      horizontal = -1;
    else if (ic->right_pressed && !ic->left_pressed)
      horizontal = 1;
    else
      horizontal = 0;

    bool grounded = c->touching & BR_SIDE_BOTTOM;
    if (grounded || powerups->airstrafe) {
      v->vx = horizontal * var_base_speed.value;

      bool left = horizontal < 0;
      if (horizontal != 0 && f->left != left) {
        f->left = left;
        BR_LOG_TRACE("Entity %u turned, facing left: %d", query->current_entity,
                     f->left);
      }
    } else if (horizontal != 0) {
      // The speed from when it left the ground is kept until it lands.
      BR_LOG_TRACE("Entity %u can't steer while airborne",
                   query->current_entity);
    }

    if (ic->jump_pressed && grounded) {
      v->vy = -var_jump_power.value;
      // One jump per press, so holding the key doesn't keep jumping.
      ic->jump_pressed = false;
      BR_LOG_TRACE("Entity %u jumped", query->current_entity);
    }
  }
}
