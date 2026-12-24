#include "collision_layer.h"
#include "components/components.h"
#include "constants.h"
#include "entities.h"
#include "render_layer.h"

bool player_create(Game *game, BrVec2 position) {
  assert(game);
  BrRegistry *registry = game->app->registry;

  BrEntity player = br_entity_create(registry);
  if (player == BR_INVALID_ENTITY) {
    BR_LOG_ERROR("Failed to create player entity");
    return false;
  }

  const Animation *animations = game->assets.animations.player;
  assert(animations[ANIMATION_IDLE].first_frame.texture);

  BrRenderable ren = {
      .type = BR_RENDERABLE_TEXTURE_REGION,
      .layer = RENDER_LAYER_WORLD,
      // The character stands at the bottom centre of its sprite sheet cell.
      .offset = {-(PLAYER_FRAME_SIZE - PLAYER_WIDTH) / 2,
                 -(PLAYER_FRAME_SIZE - PLAYER_HEIGHT)},
      .region.region = animations[ANIMATION_IDLE].first_frame,
  };
  Animator animator = {.animations = animations, .current = ANIMATION_IDLE};
  BrPosition pos = {position.x, position.y};
  BrVelocity vel = {0, 0};
  InputControlled control = {};
  Gravity gravity = {.scale = 1};
  Facing facing = {.left = false};
  BrCollider collider = {.size = {PLAYER_WIDTH, PLAYER_HEIGHT},
                         .layer = LAYER_PLAYER,
                         .mask = LAYER_DEATHZONE,
                         .solid_mask = LAYER_TERRAIN};

  if (!br_component_add(registry, player, BR_COMPONENT_POSITION, &pos)) {
    BR_LOG_ERROR("Failed to add position component");
    goto error;
  }
  if (!br_component_add(registry, player, BR_COMPONENT_RENDERABLE, &ren)) {
    BR_LOG_ERROR("Failed to add renderable component");
    goto error;
  }
  if (!br_component_add(registry, player, BR_COMPONENT_VELOCITY, &vel)) {
    BR_LOG_ERROR("Failed to add velocity component");
    goto error;
  }
  if (!br_component_add(registry, player, COMPONENT_INPUT_CONTROLLED,
                        &control)) {
    BR_LOG_ERROR("Failed to add input controlled component");
    goto error;
  }
  if (!br_component_add(registry, player, COMPONENT_GRAVITY, &gravity)) {
    BR_LOG_ERROR("Failed to add gravity component");
    goto error;
  }
  if (!br_component_add(registry, player, BR_COMPONENT_COLLIDER, &collider)) {
    BR_LOG_ERROR("Failed to add collider component");
    goto error;
  }
  if (!br_component_add(registry, player, COMPONENT_ANIMATOR, &animator)) {
    BR_LOG_ERROR("Failed to add animator component");
    goto error;
  }
  if (!br_component_add(registry, player, COMPONENT_FACING, &facing)) {
    BR_LOG_ERROR("Failed to add facing component");
    goto error;
  }

  BR_LOG_DEBUG("Created player entity at (%.1f, %.1f)", pos.x, pos.y);
  return true;

error:
  br_entity_destroy(registry, player);
  return false;
}
