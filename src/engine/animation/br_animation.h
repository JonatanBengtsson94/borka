#ifndef BR_ANIMATION_H
#define BR_ANIMATION_H

#include "borka_animation.h"
#include "borka_ecs.h"

// Moves every animation forward and sets what its entity looks like. With a
// delta time of 0 it only does the latter, which new entities need before they
// can be drawn.
void br_animation_update(BrRegistry *registry, double delta_time);

#endif // BR_ANIMATION_H
