#ifndef FACING_H
#define FACING_H

#include <stdbool.h>

// The way an entity is turned. Not the same as the way it moves, which can
// differ, for example when it is knocked back.
typedef struct {
  bool left;
} Facing;

#endif // FACING_H
