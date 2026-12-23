#include "borka.h"
#include <stdint.h>

// In a collision the entity with the lowest layer holds the Collision
// component, so the paddle holds its hits on the ball, and the ball holds all
// others.
typedef enum {
  LAYER_PADDLE = 1 << 0,
  LAYER_BALL = 1 << 1,
  LAYER_BRICK = 1 << 2,
  LAYER_WALL = 1 << 3,
  LAYER_FLOOR = 1 << 4,
} Layer;

typedef struct {
  BrVec2 size;
  uint8_t layer;
  uint8_t mask;
} Collider;
