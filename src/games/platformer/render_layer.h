#ifndef RENDER_LAYER_H
#define RENDER_LAYER_H

#include "constants.h"

// Draw order, back to front.
typedef enum {
  RENDER_LAYER_BACKGROUND,
  // Leaves room for the layers of the cave, which start at the background.
  RENDER_LAYER_TERRAIN = RENDER_LAYER_BACKGROUND + CAVE_LAYER_COUNT,
  RENDER_LAYER_WORLD,
  RENDER_LAYER_FOREGROUND,
  RENDER_LAYER_UI,
} RenderLayer;

#endif // RENDER_LAYER_H
