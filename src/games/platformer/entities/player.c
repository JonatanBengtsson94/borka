#include "components/components.h"
#include "constants.h"
#include "entities.h"

BrEntity player_create(BrRegistry *registry, const Assets *assets) {
  assert(registry);
  assert(assets);
  BrEntity player = br_entity_create(registry);
  if (player == BR_INVALID_ENTITY) {
    BR_LOG_ERROR("Failed to create player entity");
    return BR_INVALID_ENTITY;
  }

  const BrTextureRegion *idle = assets->animations.player_idle;
  assert(idle[0].texture);

  Position pos = {GAME_WIDTH / 2.0, GAME_HEIGHT / 2.0};
  Renderable ren = {
      .type = RENDERABLE_TEXTURE_REGION,
      .layer = RENDER_LAYER_WORLD,
      // The character stands at the bottom centre of its sprite sheet cell.
      .offset = {-(PLAYER_FRAME_SIZE - PLAYER_WIDTH) / 2,
                 -(PLAYER_FRAME_SIZE - PLAYER_HEIGHT)},
      .region.region = idle[0],
  };
  Animator animator = {.frames = idle,
                       .number_of_frames = PLAYER_IDLE_FRAMES,
                       .frame_time = PLAYER_IDLE_FRAME_TIME,
                       .on_end = ANIMATION_END_LOOP};
  Velocity vel = {0, 0};
  InputControlled control = {};
  Body body = {};
  Facing facing = {.left = false};
  Collider collider = {.size = {PLAYER_WIDTH, PLAYER_HEIGHT},
                       .layer = LAYER_PLAYER,
                       .mask = LAYER_DEATHZONE | LAYER_TERRAIN};

  if (!br_component_add(registry, player, COMPONENT_POSITION, &pos)) {
    BR_LOG_ERROR("Failed to add position component");
    goto error;
  }
  if (!br_component_add(registry, player, COMPONENT_RENDERABLE, &ren)) {
    BR_LOG_ERROR("Failed to add renderable component");
    goto error;
  }
  if (!br_component_add(registry, player, COMPONENT_VELOCITY, &vel)) {
    BR_LOG_ERROR("Failed to add velocity component");
    goto error;
  }
  if (!br_component_add(registry, player, COMPONENT_INPUT_CONTROLLED,
                        &control)) {
    BR_LOG_ERROR("Failed to add input controlled component");
    goto error;
  }
  if (!br_component_add(registry, player, COMPONENT_BODY, &body)) {
    BR_LOG_ERROR("Failed to add body component");
    goto error;
  }
  if (!br_component_add(registry, player, COMPONENT_COLLIDER, &collider)) {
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
  return player;

error:
  br_entity_destroy(registry, player);
  return BR_INVALID_ENTITY;
}
