#include "components.h"

BrComponentTypeId COMPONENT_INPUT_CONTROLLED = BR_INVALID_COMPONENT_TYPE;
BrComponentTypeId COMPONENT_FACING = BR_INVALID_COMPONENT_TYPE;
BrComponentTypeId COMPONENT_GRAVITY = BR_INVALID_COMPONENT_TYPE;
BrComponentTypeId COMPONENT_POWERUP_PICKUP = BR_INVALID_COMPONENT_TYPE;

bool components_register(BrRegistry *registry) {
  COMPONENT_INPUT_CONTROLLED =
      br_component_register(registry, sizeof(InputControlled));
  COMPONENT_FACING = br_component_register(registry, sizeof(Facing));
  COMPONENT_GRAVITY = br_component_register(registry, sizeof(Gravity));
  COMPONENT_POWERUP_PICKUP =
      br_component_register(registry, sizeof(PowerupPickup));

  BrComponentTypeId ids[] = {COMPONENT_INPUT_CONTROLLED, COMPONENT_FACING,
                             COMPONENT_GRAVITY, COMPONENT_POWERUP_PICKUP};

  size_t length = sizeof(ids) / sizeof(BrComponentTypeId);
  for (size_t i = 0; i < length; i++) {
    if (ids[i] == BR_INVALID_COMPONENT_TYPE) {
      BR_LOG_ERROR("Failed to register a component type");
      return false;
    }
  }

  return true;
}
