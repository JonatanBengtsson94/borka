#ifndef COMPONENTS_H
#define COMPONENTS_H

#include "borka.h"

#include "facing.h"
#include "gravity.h"
#include "input_controlled.h"
#include "powerup_pickup.h"

extern BrComponentTypeId COMPONENT_INPUT_CONTROLLED;
extern BrComponentTypeId COMPONENT_FACING;
extern BrComponentTypeId COMPONENT_GRAVITY;
extern BrComponentTypeId COMPONENT_POWERUP_PICKUP;

bool components_register(BrRegistry *registry);

#endif // COMPONENTS_H
