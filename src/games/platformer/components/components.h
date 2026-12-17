#ifndef COMPONENTS_H
#define COMPONENTS_H

#include "borka.h"

#include "animator.h"
#include "body.h"
#include "collider.h"
#include "facing.h"
#include "input_controlled.h"
#include "position.h"
#include "renderable.h"
#include "tilemap.h"
#include "velocity.h"

extern BrComponentTypeId COMPONENT_POSITION;
extern BrComponentTypeId COMPONENT_RENDERABLE;
extern BrComponentTypeId COMPONENT_VELOCITY;
extern BrComponentTypeId COMPONENT_INPUT_CONTROLLED;
extern BrComponentTypeId COMPONENT_BODY;
extern BrComponentTypeId COMPONENT_COLLIDER;
extern BrComponentTypeId COMPONENT_ANIMATOR;
extern BrComponentTypeId COMPONENT_FACING;
extern BrComponentTypeId COMPONENT_TILEMAP;

bool components_register(BrRegistry *registry);

#endif // COMPONENTS_H
