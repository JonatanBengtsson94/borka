#include "components/components.h"
#include "systems.h"
#include "variables.h"

void system_gravity(BrRegistry *registry, double delta_time) {
  assert(registry);

  BrQuery *query = br_query_begin(registry, SYSTEM_GRAVITY);
  while (br_query_next(query)) {
    Gravity *g = br_query_get_component(query, COMPONENT_GRAVITY);
    BrVelocity *v = br_query_get_component(query, BR_COMPONENT_VELOCITY);

    assert(g);
    assert(v);

    v->vy += var_gravity.value * g->scale * delta_time;
    if (v->vy > var_max_fall_speed.value)
      v->vy = var_max_fall_speed.value;
  }
}
