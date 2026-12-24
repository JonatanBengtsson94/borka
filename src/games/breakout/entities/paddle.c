#include "collision_layer.h"
#include "components/components.h"
#include "constants.h"
#include "entities.h"
#include "render_layer.h"

bool paddle_create(GameState *game, BrVec2 position) {
  assert(game);
  BrRegistry *registry = game->app->registry;

  BrEntity paddle = br_entity_create(registry);
  if (paddle == BR_INVALID_ENTITY)
    return false;

  BrPosition paddle_pos = {position.x, position.y};
  BrVelocity paddle_vel = {0, 0};
  BrRenderable paddle_sprite = {.type = BR_RENDERABLE_TEXTURE_REGION,
                                .layer = RENDER_LAYER_WORLD};
  // Rests on the undipped paddle until the ball hits it.
  BrAnimator paddle_animator = {.animation = &game->animations.paddle_recoil,
                                .current_frame = PADDLE_RECOIL_FRAMES - 1,
                                .finished = true};
  InputControlled paddle_input_control = {false, false};
  MovementConfig paddle_movement_conf = {PADDLE_SPEED};
  BrCollider paddle_col = {.size = {PADDLE_WIDTH, 1},
                           .layer = LAYER_PADDLE};
  br_component_add(registry, paddle, BR_COMPONENT_POSITION, &paddle_pos);
  br_component_add(registry, paddle, BR_COMPONENT_VELOCITY, &paddle_vel);
  br_component_add(registry, paddle, BR_COMPONENT_RENDERABLE, &paddle_sprite);
  br_component_add(registry, paddle, COMPONENT_INPUT_CONTROLLED,
                   &paddle_input_control);
  br_component_add(registry, paddle, COMPONENT_MOVEMENT_CONFIG,
                   &paddle_movement_conf);
  br_component_add(registry, paddle, BR_COMPONENT_COLLIDER, &paddle_col);
  br_component_add(registry, paddle, BR_COMPONENT_ANIMATOR, &paddle_animator);
  return true;
}
