#ifndef COLLISION_LAYER_H
#define COLLISION_LAYER_H

typedef enum {
  LAYER_PLAYER = 1 << 0,
  LAYER_DEATHZONE = 1 << 1,
  LAYER_TERRAIN = 1 << 2,
} CollisionLayer;

#endif // COLLISION_LAYER_H
