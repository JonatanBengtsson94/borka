#include "components/components.h"
#include "systems.h"
#include "variables.h"

void system_gravity(BrRegistry *registry, double delta_time) {
  assert(registry);

  BrQuery *query = br_query_begin(registry, SYSTEM_GRAVITY);
  while (br_query_next(query)) {
    Body *b = br_query_get_component(query, COMPONENT_BODY);
    Velocity *v = br_query_get_component(query, COMPONENT_VELOCITY);

    assert(b);
    assert(v);

    // Collision sets it again if the entity is still standing on something.
    b->grounded = false;

    v->vy += var_gravity.value * delta_time;
    if (v->vy > var_max_fall_speed.value)
      v->vy = var_max_fall_speed.value;
  }
}
