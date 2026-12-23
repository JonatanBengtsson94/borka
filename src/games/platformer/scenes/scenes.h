#ifndef SCENES_H
#define SCENES_H

#include "game.h"

// Names of files in assets/scenes, without the extension.
#define SCENE_MAIN_MENU "main_menu"
#define SCENE_SANDBOX "sandbox"

// Has to be called before a scene is loaded, and after the assets are.
void scenes_register(Game *game);
// Creates every entity in a scene. The ones that fail are logged and left out.
void scene_create(Game *game, const BrScene *scene);

#endif // SCENES_H
