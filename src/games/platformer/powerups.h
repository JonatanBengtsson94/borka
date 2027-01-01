#ifndef POWERUPS_H
#define POWERUPS_H

#include "borka.h"

typedef enum {
  POWERUP_AIRSTRAFE,
} PowerupType;

// What the player has picked up so far.
typedef struct {
  bool airstrafe; // Can steer while airborne.
} Powerups;

// Adds the "powerup" command to the console. The powerups are borrowed, and
// must outlive the console.
bool powerups_register(Powerups *powerups, BrConsole *console);
void powerups_give(Powerups *powerups, PowerupType type);

#endif // POWERUPS_H
