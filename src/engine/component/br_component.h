#ifndef BR_COMPONENT_H
#define BR_COMPONENT_H

#include "borka_component.h"

// Has to be called before br_systems_register().
bool br_components_register(BrRegistry *registry);

#endif // BR_COMPONENT_H
