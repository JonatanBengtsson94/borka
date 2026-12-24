#ifndef COMPONENTS_H
#define COMPONENTS_H

#include "borka.h"

#include "animator.h"
#include "brick.h"
#include "input_controlled.h"
#include "movement_config.h"
#include "trail.h"

extern BrComponentTypeId COMPONENT_ANIMATOR;
extern BrComponentTypeId COMPONENT_TRAIL;
extern BrComponentTypeId COMPONENT_MOVEMENT_CONFIG;
extern BrComponentTypeId COMPONENT_INPUT_CONTROLLED;
extern BrComponentTypeId COMPONENT_BRICK;

bool components_register(BrRegistry *registry);

#endif // COMPONENTS_H
