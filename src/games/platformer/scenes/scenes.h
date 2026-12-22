#ifndef SCENES_H
#define SCENES_H

#include "game.h"
#include "scene.h"

// Replaces the current scene. On failure no scene is loaded.
bool scene_load(Game *game, SceneId scene);

#endif // SCENES_H
