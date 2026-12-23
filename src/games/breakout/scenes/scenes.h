#ifndef SCENES_H
#define SCENES_H

#include "game.h"

// Names of files in assets/scenes, without the extension.
#define SCENE_START "start"
#define SCENE_LEVEL_01 "level_01"
#define SCENE_GAME_OVER "game_over"

// Has to be called before a scene is loaded. The game must have its app set.
void scenes_register(GameState *game);
// Resets the game and creates every entity in a scene. The ones that fail are
// logged and left out.
void scene_create(GameState *game, const BrScene *scene);
void scene_update(GameState *game, double delta_time);

#endif // SCENES_H
