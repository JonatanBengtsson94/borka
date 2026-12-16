#include "components/components.h"
#include "constants.h"
#include "systems.h"

void system_player_actions(BrRegistry *registry) {
  assert(registry);

  BrQuery *query = br_query_begin(registry, SYSTEM_PLAYER_ACTIONS);
  while (br_query_next(query)) {
    InputControlled *ic =
        br_query_get_component(query, COMPONENT_INPUT_CONTROLLED);
    Velocity *v = br_query_get_component(query, COMPONENT_VELOCITY);
    Facing *f = br_query_get_component(query, COMPONENT_FACING);

    assert(ic);
    assert(v);
    assert(f);

    int horizontal = 0;

    if (ic->left_pressed && !ic->right_pressed)
      horizontal = -1;
    else if (ic->right_pressed && !ic->left_pressed)
      horizontal = 1;
    else
      horizontal = 0;

    v->vx = horizontal * BASE_SPEED;

    // Standing still keeps the last direction.
    bool left = horizontal < 0;
    if (horizontal != 0 && f->left != left) {
      f->left = left;
      BR_LOG_TRACE("Entity %u turned, facing left: %d", query->current_entity,
                   f->left);
    }

    // TODO: Jumping
  }
}
