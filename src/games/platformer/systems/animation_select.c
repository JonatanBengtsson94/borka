#include "assets/assets.h"
#include "components/components.h"
#include "systems.h"

void system_animation_select(BrRegistry *registry,
                             const Animations *animations) {
  assert(registry);
  assert(animations);

  BrQuery *query = br_query_begin(registry, SYSTEM_ANIMATION_SELECT);
  while (br_query_next(query)) {
    Facing *f = br_query_get_component(query, COMPONENT_FACING);
    BrVelocity *v = br_query_get_component(query, BR_COMPONENT_VELOCITY);
    BrCollider *c = br_query_get_component(query, BR_COMPONENT_COLLIDER);
    BrAnimator *a = br_query_get_component(query, BR_COMPONENT_ANIMATOR);
    BrRenderable *r = br_query_get_component(query, BR_COMPONENT_RENDERABLE);

    assert(f);
    assert(v);
    assert(c);
    assert(a);
    assert(r);

    // Sprites are drawn facing right.
    r->flip_x = f->left;

    bool grounded = c->touching & BR_SIDE_BOTTOM;
    const BrAnimation *next = &animations->player_idle;
    if (!grounded && v->vy < 0)
      next = &animations->player_jump;
    else if (!grounded)
      next = &animations->player_fall;
    else if (v->vx != 0)
      next = &animations->player_run;

    if (a->animation == next)
      continue;

    BR_LOG_TRACE("Entity %u changed animation, grounded: %d, velocity: "
                 "(%.1f, %.1f)",
                 query->current_entity, grounded, v->vx, v->vy);
    br_animator_play(a, next);
  }
}
