#include "components/components.h"
#include "constants.h"
#include "systems.h"

static void animate_tilemaps(BrRegistry *registry, double delta_time) {
  BrQuery *query = br_query_begin(registry, SYSTEM_ANIMATION_TILEMAP);
  while (br_query_next(query)) {
    Tilemap *t = br_query_get_component(query, COMPONENT_TILEMAP);
    assert(t);

    int previous_frame = t->current_frame;
    t->elapsed_time += (float)delta_time;

    while (t->elapsed_time >= TILE_ANIMATION_FRAME_TIME) {
      t->elapsed_time -= TILE_ANIMATION_FRAME_TIME;
      t->current_frame = (t->current_frame + 1) % TILE_ANIMATION_FRAMES;
    }

    if (t->current_frame != previous_frame)
      BR_LOG_TRACE("Tilemap %u moved to animation frame %d of %d",
                   query->current_entity, t->current_frame + 1,
                   TILE_ANIMATION_FRAMES);
  }
}

void system_animation(BrRegistry *registry, double delta_time) {
  assert(registry);

  animate_tilemaps(registry, delta_time);

  BrQuery *query = br_query_begin(registry, SYSTEM_ANIMATION);
  while (br_query_next(query)) {
    Animator *a = br_query_get_component(query, COMPONENT_ANIMATOR);
    Renderable *r = br_query_get_component(query, COMPONENT_RENDERABLE);

    assert(a);
    assert(r);
    assert(r->type == RENDERABLE_TEXTURE_REGION);
    assert(a->animations);
    assert(a->current < ANIMATION_COUNT);

    const Animation *animation = &a->animations[a->current];
    assert(animation->first_frame.texture);
    assert(animation->number_of_frames > 0);
    assert(animation->frame_time > 0);

    if (a->finished)
      continue;

    int previous_frame = a->current_frame;
    a->elapsed_time += (float)delta_time;

    while (a->elapsed_time >= animation->frame_time) {
      a->elapsed_time -= animation->frame_time;
      a->current_frame++;

      if (a->current_frame >= animation->number_of_frames) {
        if (animation->on_end == ANIMATION_END_LOOP) {
          a->current_frame = 0;
        } else {
          a->current_frame = animation->number_of_frames - 1;
          a->finished = true;
          break;
        }
      }
    }

    BrTextureRegion frame = animation->first_frame;
    frame.position.x += a->current_frame * frame.size.x;
    assert(frame.position.x + frame.size.x <= frame.texture->size.x);
    r->region.region = frame;

    if (a->current_frame != previous_frame)
      BR_LOG_TRACE("Entity %u moved to animation frame %d of %d",
                   query->current_entity, a->current_frame + 1,
                   animation->number_of_frames);

    if (a->finished && animation->on_end == ANIMATION_END_DESTROY) {
      BR_LOG_TRACE("Destroying finished animation entity %u",
                   query->current_entity);
      br_entity_destroy(registry, query->current_entity);
    }
  }
}
