#ifndef POWERUP_PICKUP_H
#define POWERUP_PICKUP_H

#include "powerups.h"

// Gives the player a powerup when they touch it.
typedef struct {
  PowerupType type;
} PowerupPickup;

#endif // POWERUP_PICKUP_H
