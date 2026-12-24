#include "systems.h"
#include "components/components.h"

BrSystemId SYSTEM_INPUT = BR_INVALID_SYSTEM_ID;
BrSystemId SYSTEM_PLAYER_ACTIONS = BR_INVALID_SYSTEM_ID;
BrSystemId SYSTEM_GRAVITY = BR_INVALID_SYSTEM_ID;
BrSystemId SYSTEM_CAMERA = BR_INVALID_SYSTEM_ID;
BrSystemId SYSTEM_ANIMATION = BR_INVALID_SYSTEM_ID;
BrSystemId SYSTEM_ANIMATION_SELECT = BR_INVALID_SYSTEM_ID;

bool systems_register(BrRegistry *registry) {
  BrComponentTypeId input_required[] = {COMPONENT_INPUT_CONTROLLED};
  BrComponentTypeId player_actions_required[] = {
      COMPONENT_INPUT_CONTROLLED, BR_COMPONENT_VELOCITY, COMPONENT_FACING,
      BR_COMPONENT_COLLIDER};
  BrComponentTypeId gravity_required[] = {COMPONENT_GRAVITY,
                                          BR_COMPONENT_VELOCITY};
  BrComponentTypeId camera_required[] = {COMPONENT_INPUT_CONTROLLED,
                                         BR_COMPONENT_POSITION,
                                         BR_COMPONENT_COLLIDER};
  BrComponentTypeId animation_required[] = {COMPONENT_ANIMATOR,
                                            BR_COMPONENT_RENDERABLE};
  BrComponentTypeId animation_select_required[] = {
      COMPONENT_FACING, BR_COMPONENT_VELOCITY, BR_COMPONENT_COLLIDER,
      COMPONENT_ANIMATOR, BR_COMPONENT_RENDERABLE};

  SYSTEM_INPUT = br_system_register(registry, COMPONENT_INPUT_CONTROLLED,
                                    input_required, 1);
  SYSTEM_PLAYER_ACTIONS = br_system_register(
      registry, COMPONENT_INPUT_CONTROLLED, player_actions_required, 4);
  SYSTEM_GRAVITY =
      br_system_register(registry, COMPONENT_GRAVITY, gravity_required, 2);
  SYSTEM_CAMERA = br_system_register(registry, COMPONENT_INPUT_CONTROLLED,
                                     camera_required, 3);
  SYSTEM_ANIMATION =
      br_system_register(registry, COMPONENT_ANIMATOR, animation_required, 2);
  SYSTEM_ANIMATION_SELECT = br_system_register(
      registry, COMPONENT_FACING, animation_select_required, 5);

  BrSystemId ids[] = {SYSTEM_INPUT,
                      SYSTEM_PLAYER_ACTIONS,
                      SYSTEM_GRAVITY,
                      SYSTEM_CAMERA,
                      SYSTEM_ANIMATION,
                      SYSTEM_ANIMATION_SELECT};

  size_t length = sizeof(ids) / sizeof(BrSystemId);
  for (size_t i = 0; i < length; i++) {
    if (ids[i] == BR_INVALID_SYSTEM_ID) {
      BR_LOG_ERROR("Failed to register a system");
      return false;
    }
  }

  return true;
}
