#include "pch.h"

#include "borka_log.h"
#include "br_animation.h"
#include "system/br_system.h"

void br_animator_play(BrAnimator *animator, const BrAnimation *animation) {
  assert(animator);
  assert(animation);
  *animator = (BrAnimator){.animation = animation};
}

static void advance(BrAnimator *animator, double delta_time) {
  const BrAnimation *animation = animator->animation;
  animator->elapsed_time += (float)delta_time;

  while (animator->elapsed_time >= animation->frame_time) {
    animator->elapsed_time -= animation->frame_time;

    if (animator->current_frame < animation->frame_count - 1) {
      animator->current_frame++;
    } else if (animation->on_end == BR_ANIMATION_END_LOOP) {
      animator->current_frame = 0;
    } else {
      animator->finished = true;
      return;
    }
  }
}

static BrTextureRegion get_frame(const BrAnimator *animator) {
  BrTextureRegion frame = animator->animation->first_frame;
  frame.position.x += animator->current_frame * frame.size.x;
  assert(frame.position.x + frame.size.x <= frame.texture->size.x);
  assert(frame.position.y + frame.size.y <= frame.texture->size.y);
  return frame;
}

void br_animation_update(BrRegistry *registry, double delta_time) {
  assert(registry);

  // Destroyed after the loop, since that moves another entity into its place,
  // which the query would skip. A new entity has nothing to draw until it has
  // been here.
  BrEntity ended[MAX_ENTITIES];
  int ended_count = 0;

  BrQuery *query = br_query_begin(registry, BR_SYSTEM_ANIMATION);
  while (br_query_next(query)) {
    BrAnimator *animator = br_query_get_component(query, BR_COMPONENT_ANIMATOR);
    BrRenderable *renderable =
        br_query_get_component(query, BR_COMPONENT_RENDERABLE);
    const BrAnimation *animation = animator->animation;

    assert(renderable->type == BR_RENDERABLE_TEXTURE_REGION);
    assert(animation);
    assert(animation->first_frame.texture);
    assert(animation->frame_count > 0);
    assert(animation->frame_time > 0);
    assert(animator->current_frame >= 0 &&
           animator->current_frame < animation->frame_count);

    int previous_frame = animator->current_frame;
    if (!animator->finished)
      advance(animator, delta_time);
    renderable->region.region = get_frame(animator);

    if (animator->current_frame != previous_frame)
      BR_LOG_TRACE("Entity %u moved to animation frame %d of %d",
                   query->current_entity, animator->current_frame + 1,
                   animation->frame_count);

    if (animator->finished && animation->on_end == BR_ANIMATION_END_DESTROY)
      ended[ended_count++] = query->current_entity;
  }

  for (int i = 0; i < ended_count; i++) {
    BR_LOG_TRACE("Destroying entity %u, its animation is finished", ended[i]);
    br_entity_destroy(registry, ended[i]);
  }
}
