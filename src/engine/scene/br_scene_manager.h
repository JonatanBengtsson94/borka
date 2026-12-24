#ifndef BR_SCENE_MANAGER_H
#define BR_SCENE_MANAGER_H

#include "borka_console.h"
#include "borka_ecs.h"
#include "borka_render.h"
#include "borka_scene.h"

// Adds the "scene" command to the console. The registry and console are
// borrowed, and the manager must outlive its use in the console.
BrSceneManager *br_scene_manager_create(BrRegistry *registry,
                                        BrConsole *console);
// Accepts NULL and does nothing. Entities of the current scene are left alone.
void br_scene_manager_destroy(BrSceneManager *manager);

// Switches to the scene that was loaded last and destroys every entity. Returns
// NULL if there is no new scene. The scene is valid until the next switch.
const BrScene *br_scene_manager_poll(BrSceneManager *manager);

// Draws the tiles of the current scene, if it has any. The position is where on
// the screen the upper-left corner of the map is.
void br_scene_manager_draw_tiles(const BrSceneManager *manager,
                                 BrRenderer *renderer, BrVec2 position);

#endif // BR_SCENE_MANAGER_H
