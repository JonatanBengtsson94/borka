#include "components.h"

BrComponentTypeId COMPONENT_INPUT_CONTROLLED = BR_INVALID_COMPONENT_TYPE;
BrComponentTypeId COMPONENT_ANIMATOR = BR_INVALID_COMPONENT_TYPE;
BrComponentTypeId COMPONENT_FACING = BR_INVALID_COMPONENT_TYPE;
BrComponentTypeId COMPONENT_GRAVITY = BR_INVALID_COMPONENT_TYPE;

bool components_register(BrRegistry *registry) {
  COMPONENT_INPUT_CONTROLLED =
      br_component_register(registry, sizeof(InputControlled));
  COMPONENT_ANIMATOR = br_component_register(registry, sizeof(Animator));
  COMPONENT_FACING = br_component_register(registry, sizeof(Facing));
  COMPONENT_GRAVITY = br_component_register(registry, sizeof(Gravity));

  BrComponentTypeId ids[] = {COMPONENT_INPUT_CONTROLLED, COMPONENT_ANIMATOR,
                             COMPONENT_FACING, COMPONENT_GRAVITY};

  size_t length = sizeof(ids) / sizeof(BrComponentTypeId);
  for (size_t i = 0; i < length; i++) {
    if (ids[i] == BR_INVALID_COMPONENT_TYPE) {
      BR_LOG_ERROR("Failed to register a component type");
      return false;
    }
  }

  return true;
}
