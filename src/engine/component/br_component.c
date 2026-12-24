#include "pch.h"

#include "borka_log.h"
#include "br_component.h"

BrComponentTypeId BR_COMPONENT_POSITION = BR_INVALID_COMPONENT_TYPE;
BrComponentTypeId BR_COMPONENT_VELOCITY = BR_INVALID_COMPONENT_TYPE;
BrComponentTypeId BR_COMPONENT_COLLIDER = BR_INVALID_COMPONENT_TYPE;
BrComponentTypeId BR_COMPONENT_RENDERABLE = BR_INVALID_COMPONENT_TYPE;
BrComponentTypeId BR_COMPONENT_ANIMATOR = BR_INVALID_COMPONENT_TYPE;
BrComponentTypeId BR_COMPONENT_CAMERA = BR_INVALID_COMPONENT_TYPE;

bool br_components_register(BrRegistry *registry) {
  assert(registry);

  BR_COMPONENT_POSITION = br_component_register(registry, sizeof(BrPosition));
  BR_COMPONENT_VELOCITY = br_component_register(registry, sizeof(BrVelocity));
  BR_COMPONENT_COLLIDER = br_component_register(registry, sizeof(BrCollider));
  BR_COMPONENT_RENDERABLE =
      br_component_register(registry, sizeof(BrRenderable));
  BR_COMPONENT_ANIMATOR = br_component_register(registry, sizeof(BrAnimator));
  BR_COMPONENT_CAMERA = br_component_register(registry, sizeof(BrCamera));

  BrComponentTypeId ids[] = {BR_COMPONENT_POSITION, BR_COMPONENT_VELOCITY,
                             BR_COMPONENT_COLLIDER, BR_COMPONENT_RENDERABLE,
                             BR_COMPONENT_ANIMATOR, BR_COMPONENT_CAMERA};
  size_t length = sizeof(ids) / sizeof(ids[0]);
  for (size_t i = 0; i < length; i++) {
    if (ids[i] == BR_INVALID_COMPONENT_TYPE) {
      BR_LOG_ERROR("Failed to register the engine's component types");
      return false;
    }
  }

  BR_LOG_DEBUG("Registered the engine's component types");
  return true;
}
