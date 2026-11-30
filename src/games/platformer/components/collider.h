#include "borka.h"
#include <stdint.h>

typedef enum {
  LAYER_PLAYER = 1 << 0,
  LAYER_DEATHZONE = 1 << 1,
  LAYER_TERRAIN = 1 << 2,
} Layer;

typedef struct {
  BrVec2 size;
  uint8_t layer;
  uint8_t mask;
} Collider;
