#ifndef COLLISION_LAYER_H
#define COLLISION_LAYER_H

typedef enum {
  LAYER_PADDLE = 1 << 0,
  LAYER_BALL = 1 << 1,
  LAYER_BRICK = 1 << 2,
  LAYER_WALL = 1 << 3,
  LAYER_FLOOR = 1 << 4,
} CollisionLayer;

#endif // COLLISION_LAYER_H
