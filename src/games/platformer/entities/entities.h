#ifndef ENTITIES_H
#define ENTITIES_H

#include "borka.h"
#include "components/components.h"
#include "game.h"

// These return false if the entity can't be created.

// Drawn behind everything else. The texture is borrowed.
bool background_create(Game *game, BrTexture *texture, BrVec2 position);
// Several layers that move at different speeds when the camera does.
bool cave_background_create(Game *game, BrVec2 position);
bool menu_splash_create(Game *game, BrVec2 position);
bool menu_prompt_create(Game *game, BrVec2 position);
bool player_create(Game *game, BrVec2 position);
// The texture is borrowed.
bool powerup_pickup_create(Game *game, PowerupType type, BrTexture *texture,
                           BrVec2 position);

#endif // ENTITIES_H
