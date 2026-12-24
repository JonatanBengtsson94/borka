#ifndef BR_SYSTEM_H
#define BR_SYSTEM_H

#include "borka_ecs.h"
#include "borka_render.h"
#include <stdbool.h>

extern BrSystemId BR_SYSTEM_MOVEMENT;
extern BrSystemId BR_SYSTEM_COLLISION;
extern BrSystemId BR_SYSTEM_ANIMATION;
extern BrSystemId BR_SYSTEM_RENDER;
extern BrSystemId BR_SYSTEM_CAMERA;

// Has to be called after br_components_register().
bool br_systems_register(BrRegistry *registry);

// Draws every entity that has a BrRenderable and a BrPosition, with the world
// seen through the camera.
void br_system_render(BrRegistry *registry, BrRenderer *renderer);

#endif // BR_SYSTEM_H
