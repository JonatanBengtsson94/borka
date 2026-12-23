#ifndef ENTITIES_H
#define ENTITIES_H

#include "borka.h"
#include "components/components.h"
#include "game.h"

// These return false if the registry is full.
bool background_create(GameState *game, BrVec2 position);
bool paddle_create(GameState *game, BrVec2 position);
bool ball_create(GameState *game, BrVec2 position);
bool brick_create(GameState *game, BrickType type, BrVec2 position);
// Around the edges of the screen, with a floor that ends the game.
bool walls_create(GameState *game);
// Centered on center.x, with its top at center.y. The text is borrowed and must
// outlive the entity.
bool text_create(GameState *game, char *text, BrVec2 center);

#endif // ENTITIES_H
