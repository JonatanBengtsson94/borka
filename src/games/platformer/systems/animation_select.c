#include "components/components.h"
#include "systems.h"

void system_animation_select(BrRegistry *registry) {
  assert(registry);

  BrQuery *query = br_query_begin(registry, SYSTEM_ANIMATION_SELECT);
  while (br_query_next(query)) {
    Facing *f = br_query_get_component(query, COMPONENT_FACING);
    Renderable *r = br_query_get_component(query, COMPONENT_RENDERABLE);

    assert(f);
    assert(r);

    // Sprites are drawn facing right.
    r->flip_x = f->left;
  }
}
