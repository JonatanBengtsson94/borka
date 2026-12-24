#ifndef BR_SYSTEM_H
#define BR_SYSTEM_H

#include "borka_ecs.h"
#include <stdbool.h>

extern BrSystemId BR_SYSTEM_MOVEMENT;
extern BrSystemId BR_SYSTEM_COLLISION;
extern BrSystemId BR_SYSTEM_ANIMATION;
extern BrSystemId BR_SYSTEM_RENDER;
extern BrSystemId BR_SYSTEM_CAMERA;

// Has to be called after br_components_register().
bool br_systems_register(BrRegistry *registry);

#endif // BR_SYSTEM_H
