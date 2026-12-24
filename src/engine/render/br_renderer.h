#ifndef BR_RENDERER_H
#define BR_RENDERER_H

#include "borka_ecs.h"
#include "borka_render.h"
#include "borka_window.h"

BrRenderer *br_renderer_create(BrWindow *window);
void br_renderer_destroy(BrRenderer *renderer);

// Draws every entity that has a BrRenderable and a BrPosition. The world offset
// is what the camera moves them by, except for those in screen space or with a
// depth.
void br_renderer_draw_entities(BrRenderer *renderer, BrRegistry *registry,
                               BrVec2 world_offset);

#endif // BR_RENDERER_H
