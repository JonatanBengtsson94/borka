#include "components/components.h"
#include "systems.h"

void system_animation_select(BrRegistry *registry) {
  assert(registry);

  BrQuery *query = br_query_begin(registry, SYSTEM_ANIMATION_SELECT);
  while (br_query_next(query)) {
    Facing *f = br_query_get_component(query, COMPONENT_FACING);
    Velocity *v = br_query_get_component(query, COMPONENT_VELOCITY);
    Body *b = br_query_get_component(query, COMPONENT_BODY);
    Animator *a = br_query_get_component(query, COMPONENT_ANIMATOR);
    Renderable *r = br_query_get_component(query, COMPONENT_RENDERABLE);

    assert(f);
    assert(v);
    assert(b);
    assert(a);
    assert(r);

    // Sprites are drawn facing right.
    r->flip_x = f->left;

    AnimationId next = ANIMATION_IDLE;
    if (!b->grounded && v->vy < 0)
      next = ANIMATION_JUMP;
    else if (!b->grounded)
      next = ANIMATION_FALL;
    else if (v->vx != 0)
      next = ANIMATION_RUN;

    // Only restart the animation when it changes.
    if (a->current == next)
      continue;

    BR_LOG_TRACE("Entity %u changed animation from %d to %d",
                 query->current_entity, a->current, next);
    a->current = next;
    a->current_frame = 0;
    a->elapsed_time = 0;
    a->finished = false;
  }
}
