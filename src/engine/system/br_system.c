#include "pch.h"

#include "borka_component.h"
#include "borka_log.h"
#include "br_system.h"

BrSystemId BR_SYSTEM_MOVEMENT = BR_INVALID_SYSTEM_ID;
BrSystemId BR_SYSTEM_COLLISION = BR_INVALID_SYSTEM_ID;
BrSystemId BR_SYSTEM_ANIMATION = BR_INVALID_SYSTEM_ID;
BrSystemId BR_SYSTEM_RENDER = BR_INVALID_SYSTEM_ID;
BrSystemId BR_SYSTEM_CAMERA = BR_INVALID_SYSTEM_ID;

bool br_systems_register(BrRegistry *registry) {
  assert(registry);

  BrComponentTypeId movement_required[] = {BR_COMPONENT_VELOCITY,
                                           BR_COMPONENT_POSITION};
  BrComponentTypeId collision_required[] = {BR_COMPONENT_COLLIDER,
                                            BR_COMPONENT_POSITION};
  BrComponentTypeId animation_required[] = {BR_COMPONENT_ANIMATOR,
                                            BR_COMPONENT_RENDERABLE};
  BrComponentTypeId render_required[] = {BR_COMPONENT_RENDERABLE,
                                         BR_COMPONENT_POSITION};
  BrComponentTypeId camera_required[] = {BR_COMPONENT_CAMERA,
                                         BR_COMPONENT_POSITION};

  BR_SYSTEM_MOVEMENT = br_system_register(registry, BR_COMPONENT_VELOCITY,
                                          movement_required, 2);
  BR_SYSTEM_COLLISION = br_system_register(registry, BR_COMPONENT_COLLIDER,
                                           collision_required, 2);
  BR_SYSTEM_ANIMATION = br_system_register(registry, BR_COMPONENT_ANIMATOR,
                                           animation_required, 2);
  BR_SYSTEM_RENDER =
      br_system_register(registry, BR_COMPONENT_RENDERABLE, render_required, 2);
  BR_SYSTEM_CAMERA =
      br_system_register(registry, BR_COMPONENT_CAMERA, camera_required, 2);

  BrSystemId ids[] = {BR_SYSTEM_MOVEMENT, BR_SYSTEM_COLLISION,
                      BR_SYSTEM_ANIMATION, BR_SYSTEM_RENDER,
                      BR_SYSTEM_CAMERA};
  size_t length = sizeof(ids) / sizeof(ids[0]);
  for (size_t i = 0; i < length; i++) {
    if (ids[i] == BR_INVALID_SYSTEM_ID) {
      BR_LOG_ERROR("Failed to register the engine's systems");
      return false;
    }
  }

  BR_LOG_DEBUG("Registered the engine's systems");
  return true;
}
