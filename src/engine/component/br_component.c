#include "pch.h"

#include "borka_log.h"
#include "br_component.h"

BrComponentTypeId BR_COMPONENT_POSITION = BR_INVALID_COMPONENT_TYPE;
BrComponentTypeId BR_COMPONENT_RENDERABLE = BR_INVALID_COMPONENT_TYPE;
BrComponentTypeId BR_COMPONENT_CAMERA = BR_INVALID_COMPONENT_TYPE;

bool br_components_register(BrRegistry *registry) {
  assert(registry);

  BR_COMPONENT_POSITION = br_component_register(registry, sizeof(BrPosition));
  BR_COMPONENT_RENDERABLE =
      br_component_register(registry, sizeof(BrRenderable));
  BR_COMPONENT_CAMERA = br_component_register(registry, sizeof(BrCamera));

  if (BR_COMPONENT_POSITION == BR_INVALID_COMPONENT_TYPE ||
      BR_COMPONENT_RENDERABLE == BR_INVALID_COMPONENT_TYPE ||
      BR_COMPONENT_CAMERA == BR_INVALID_COMPONENT_TYPE) {
    BR_LOG_ERROR("Failed to register the engine's component types");
    return false;
  }

  BR_LOG_DEBUG("Registered the engine's component types");
  return true;
}
