#ifndef RENDER_LAYER_H
#define RENDER_LAYER_H

// Draw order, back to front.
typedef enum {
  RENDER_LAYER_BACKGROUND,
  RENDER_LAYER_BEHIND, // Effects behind the world, such as the ball trail.
  RENDER_LAYER_WORLD,  // Paddle, ball and bricks.
  RENDER_LAYER_UI,
} RenderLayer;

#endif // RENDER_LAYER_H
