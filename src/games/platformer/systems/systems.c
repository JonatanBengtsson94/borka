#include "systems.h"
#include "components/components.h"

BrSystemId SYSTEM_RENDER = BR_INVALID_SYSTEM_ID;
BrSystemId SYSTEM_RENDER_TILEMAP = BR_INVALID_SYSTEM_ID;
BrSystemId SYSTEM_INPUT = BR_INVALID_SYSTEM_ID;
BrSystemId SYSTEM_PLAYER_ACTIONS = BR_INVALID_SYSTEM_ID;
BrSystemId SYSTEM_MOVEMENT = BR_INVALID_SYSTEM_ID;
BrSystemId SYSTEM_GRAVITY = BR_INVALID_SYSTEM_ID;
BrSystemId SYSTEM_COLLISION_DETECTION = BR_INVALID_SYSTEM_ID;
BrSystemId SYSTEM_COLLISION_TILEMAP = BR_INVALID_SYSTEM_ID;
BrSystemId SYSTEM_ANIMATION = BR_INVALID_SYSTEM_ID;
BrSystemId SYSTEM_ANIMATION_TILEMAP = BR_INVALID_SYSTEM_ID;
BrSystemId SYSTEM_ANIMATION_SELECT = BR_INVALID_SYSTEM_ID;

bool systems_register(BrRegistry *registry) {
  BrComponentTypeId render_required[] = {COMPONENT_RENDERABLE,
                                         COMPONENT_POSITION};
  BrComponentTypeId tilemap_required[] = {COMPONENT_TILEMAP,
                                          COMPONENT_POSITION};
  BrComponentTypeId movement_required[] = {COMPONENT_POSITION,
                                           COMPONENT_VELOCITY};
  BrComponentTypeId input_required[] = {COMPONENT_INPUT_CONTROLLED};
  BrComponentTypeId player_actions_required[] = {COMPONENT_INPUT_CONTROLLED,
                                                 COMPONENT_VELOCITY,
                                                 COMPONENT_FACING,
                                                 COMPONENT_BODY};
  BrComponentTypeId gravity_required[] = {COMPONENT_BODY, COMPONENT_VELOCITY};
  BrComponentTypeId collision_detection_required[] = {COMPONENT_POSITION,
                                                      COMPONENT_COLLIDER};
  BrComponentTypeId animation_required[] = {COMPONENT_ANIMATOR,
                                            COMPONENT_RENDERABLE};
  BrComponentTypeId animation_select_required[] = {
      COMPONENT_FACING, COMPONENT_VELOCITY, COMPONENT_BODY, COMPONENT_ANIMATOR,
      COMPONENT_RENDERABLE};

  SYSTEM_RENDER =
      br_system_register(registry, COMPONENT_RENDERABLE, render_required, 2);
  SYSTEM_RENDER_TILEMAP =
      br_system_register(registry, COMPONENT_TILEMAP, tilemap_required, 2);
  SYSTEM_MOVEMENT =
      br_system_register(registry, COMPONENT_VELOCITY, movement_required, 2);
  SYSTEM_INPUT = br_system_register(registry, COMPONENT_INPUT_CONTROLLED,
                                    input_required, 1);
  SYSTEM_PLAYER_ACTIONS = br_system_register(
      registry, COMPONENT_INPUT_CONTROLLED, player_actions_required, 4);
  SYSTEM_GRAVITY =
      br_system_register(registry, COMPONENT_BODY, gravity_required, 2);
  SYSTEM_COLLISION_DETECTION = br_system_register(
      registry, COMPONENT_COLLIDER, collision_detection_required, 2);
  SYSTEM_COLLISION_TILEMAP =
      br_system_register(registry, COMPONENT_TILEMAP, tilemap_required, 2);
  SYSTEM_ANIMATION =
      br_system_register(registry, COMPONENT_ANIMATOR, animation_required, 2);
  SYSTEM_ANIMATION_TILEMAP =
      br_system_register(registry, COMPONENT_TILEMAP, tilemap_required, 2);
  SYSTEM_ANIMATION_SELECT = br_system_register(
      registry, COMPONENT_FACING, animation_select_required, 5);

  BrSystemId ids[] = {SYSTEM_RENDER,  SYSTEM_MOVEMENT,
                      SYSTEM_INPUT,   SYSTEM_PLAYER_ACTIONS,
                      SYSTEM_GRAVITY, SYSTEM_COLLISION_DETECTION,
                      SYSTEM_ANIMATION, SYSTEM_ANIMATION_SELECT,
                      SYSTEM_RENDER_TILEMAP, SYSTEM_COLLISION_TILEMAP,
                      SYSTEM_ANIMATION_TILEMAP};

  size_t length = sizeof(ids) / sizeof(BrSystemId);
  for (size_t i = 0; i < length; i++) {
    if (ids[i] == BR_INVALID_SYSTEM_ID) {
      BR_LOG_ERROR("Failed to register a system");
      return false;
    }
  }

  return true;
}
