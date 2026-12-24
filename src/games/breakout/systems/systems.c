#include "systems.h"
#include "components/components.h"

BrSystemId SYSTEM_INPUT = BR_INVALID_SYSTEM_ID;
BrSystemId SYSTEM_PLAYER_MOVEMENT = BR_INVALID_SYSTEM_ID;
BrSystemId SYSTEM_ANIMATION = BR_INVALID_SYSTEM_ID;
BrSystemId SYSTEM_TRAIL = BR_INVALID_SYSTEM_ID;

bool systems_register(BrRegistry *registry) {
  BrComponentTypeId input_required[] = {COMPONENT_INPUT_CONTROLLED};
  BrComponentTypeId player_movement_required[] = {
      COMPONENT_INPUT_CONTROLLED, COMPONENT_MOVEMENT_CONFIG,
      BR_COMPONENT_VELOCITY, BR_COMPONENT_POSITION, BR_COMPONENT_COLLIDER};
  BrComponentTypeId animation_required[] = {COMPONENT_ANIMATOR,
                                            BR_COMPONENT_RENDERABLE};
  BrComponentTypeId trail_required[] = {
      COMPONENT_TRAIL, BR_COMPONENT_POSITION, BR_COMPONENT_VELOCITY};

  SYSTEM_INPUT = br_system_register(registry, COMPONENT_INPUT_CONTROLLED,
                                    input_required, 1);
  SYSTEM_PLAYER_MOVEMENT = br_system_register(
      registry, COMPONENT_INPUT_CONTROLLED, player_movement_required, 5);
  SYSTEM_ANIMATION =
      br_system_register(registry, COMPONENT_ANIMATOR, animation_required, 2);
  SYSTEM_TRAIL =
      br_system_register(registry, COMPONENT_TRAIL, trail_required, 3);

  BrSystemId ids[] = {SYSTEM_INPUT, SYSTEM_PLAYER_MOVEMENT, SYSTEM_ANIMATION,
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
