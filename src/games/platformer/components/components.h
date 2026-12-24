#ifndef COMPONENTS_H
#define COMPONENTS_H

#include "borka.h"

#include "animator.h"
#include "facing.h"
#include "gravity.h"
#include "input_controlled.h"

extern BrComponentTypeId COMPONENT_INPUT_CONTROLLED;
extern BrComponentTypeId COMPONENT_ANIMATOR;
extern BrComponentTypeId COMPONENT_FACING;
extern BrComponentTypeId COMPONENT_GRAVITY;

bool components_register(BrRegistry *registry);

#endif // COMPONENTS_H
