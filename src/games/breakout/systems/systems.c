#include "systems.h"
#include "components/components.h"

BrSystemId SYSTEM_INPUT = BR_INVALID_SYSTEM_ID;
BrSystemId SYSTEM_PLAYER_MOVEMENT = BR_INVALID_SYSTEM_ID;
BrSystemId SYSTEM_MOVEMENT = BR_INVALID_SYSTEM_ID;
BrSystemId SYSTEM_COLLISION_DETECTION = BR_INVALID_SYSTEM_ID;
BrSystemId SYSTEM_COLLISION_HANDLING = BR_INVALID_SYSTEM_ID;
BrSystemId SYSTEM_ANIMATION = BR_INVALID_SYSTEM_ID;
BrSystemId SYSTEM_TRAIL = BR_INVALID_SYSTEM_ID;

bool systems_register(BrRegistry *registry) {
  BrComponentTypeId input_required[] = {COMPONENT_INPUT_CONTROLLED};
  BrComponentTypeId physics_required[] = {COMPONENT_VELOCITY,
                                          BR_COMPONENT_POSITION};
  BrComponentTypeId player_movement_required[] = {
      COMPONENT_INPUT_CONTROLLED, COMPONENT_MOVEMENT_CONFIG, COMPONENT_VELOCITY,
      COMPONENT_COLLIDER};
  BrComponentTypeId collision_detection_required[] = {BR_COMPONENT_POSITION,
                                                      COMPONENT_COLLIDER};
  BrComponentTypeId collision_handling_required[] = {COMPONENT_COLLISION,
                                                     COMPONENT_COLLIDER};
  BrComponentTypeId animation_required[] = {COMPONENT_ANIMATOR,
                                            BR_COMPONENT_RENDERABLE};
  BrComponentTypeId trail_required[] = {
      COMPONENT_TRAIL, BR_COMPONENT_POSITION, COMPONENT_VELOCITY};

  SYSTEM_INPUT = br_system_register(registry, COMPONENT_INPUT_CONTROLLED,
                                    input_required, 1);
  SYSTEM_MOVEMENT =
      br_system_register(registry, COMPONENT_VELOCITY, physics_required, 2);
  SYSTEM_PLAYER_MOVEMENT = br_system_register(
      registry, COMPONENT_INPUT_CONTROLLED, player_movement_required, 4);
  SYSTEM_COLLISION_DETECTION = br_system_register(
      registry, COMPONENT_COLLIDER, collision_detection_required, 2);
  SYSTEM_COLLISION_HANDLING = br_system_register(
      registry, COMPONENT_COLLISION, collision_handling_required, 2);
  SYSTEM_ANIMATION =
      br_system_register(registry, COMPONENT_ANIMATOR, animation_required, 2);
  SYSTEM_TRAIL =
      br_system_register(registry, COMPONENT_TRAIL, trail_required, 3);

  BrSystemId ids[] = {SYSTEM_INPUT,
                      SYSTEM_MOVEMENT,
                      SYSTEM_PLAYER_MOVEMENT,
                      SYSTEM_COLLISION_DETECTION,
                      SYSTEM_COLLISION_HANDLING,
                      SYSTEM_ANIMATION,
                      SYSTEM_TRAIL};

  size_t length = sizeof(ids) / sizeof(BrSystemId);
  for (size_t i = 0; i < length; i++) {
    if (ids[i] == BR_INVALID_SYSTEM_ID) {
      BR_LOG_ERROR("Failed to register a system");
      return false;
    }
  }

  return true;
}
