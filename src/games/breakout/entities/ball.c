#include "collision_layer.h"
#include "components/components.h"
#include "constants.h"
#include "entities.h"
#include "render_layer.h"

bool ball_create(GameState *game, BrVec2 position) {
  assert(game);
  BrRegistry *registry = game->app->registry;
  const BrTextureRegion *trail = game->textures.trail;

  BrEntity ball = br_entity_create(registry);
  if (ball == BR_INVALID_ENTITY)
    return false;

  BrPosition ball_pos = {position.x, position.y};
  BrVelocity ball_vel = {0, BALL_SPEED};

  // Every point starts at the ball's center, so the segments sit hidden
  // behind the ball until it has moved.
  Trail ball_trail = {.center_offset = {BALL_SIZE / 2.0f, BALL_SIZE / 2.0f}};
  BrPosition center = {ball_pos.x + ball_trail.center_offset.x,
                       ball_pos.y + ball_trail.center_offset.y};
  for (int i = 0; i < TRAIL_POINTS; i++)
    ball_trail.points[i] = center;

  for (int i = 0; i < TRAIL_LENGTH; i++) {
    BrEntity segment = br_entity_create(registry);
    if (segment == BR_INVALID_ENTITY)
      return false;

    BrRenderable segment_sprite = {.type = BR_RENDERABLE_TEXTURE_REGION,
                                   .layer = RENDER_LAYER_BEHIND,
                                   .region.region = trail[i]};
    br_component_add(registry, segment, BR_COMPONENT_POSITION, &center);
    br_component_add(registry, segment, BR_COMPONENT_RENDERABLE,
                     &segment_sprite);
    ball_trail.segments[i] = segment;
  }

  int margin = (BALL_FRAME_SIZE - BALL_SIZE) / 2;
  BrRenderable ball_sprite = {.type = BR_RENDERABLE_TEXTURE_REGION,
                              .layer = RENDER_LAYER_WORLD,
                              .offset = {-margin, -margin}};
  // Rests on the round ball until it bounces.
  BrAnimator ball_animator = {.animation =
                                  &game->animations.ball_squash_vertical,
                              .current_frame = BALL_SQUASH_FRAMES - 1,
                              .finished = true};
  BrCollider ball_col = {.size = {BALL_SIZE, BALL_SIZE},
                         .layer = LAYER_BALL,
                         .mask = LAYER_WALL | LAYER_PADDLE | LAYER_BRICK |
                                 LAYER_FLOOR};
  br_component_add(registry, ball, BR_COMPONENT_POSITION, &ball_pos);
  br_component_add(registry, ball, BR_COMPONENT_VELOCITY, &ball_vel);
  br_component_add(registry, ball, BR_COMPONENT_RENDERABLE, &ball_sprite);
  br_component_add(registry, ball, BR_COMPONENT_COLLIDER, &ball_col);
  br_component_add(registry, ball, COMPONENT_TRAIL, &ball_trail);
  br_component_add(registry, ball, BR_COMPONENT_ANIMATOR, &ball_animator);
  return true;
}
