#ifndef BORKA_SCENE_H
#define BORKA_SCENE_H

#include "borka_ecs.h"
#include "borka_math.h"
#include "borka_tilemap.h"
#include <stdbool.h>

/**
 * @brief Longest name of a scene or entity type, including the terminating null
 * character.
 */
#define BR_SCENE_NAME_SIZE 32

/**
 * @brief Something placed in a scene.
 */
typedef struct {
  int type;        /**< What it is, as an index in the entity_names of the
                      BrSceneSetup. */
  BrVec2 position; /**< Where it is, in pixels. */
} BrSceneEntity;

/**
 * @brief The contents of a scene file.
 *
 * Only describes the scene. The game creates its own entities from it.
 */
typedef struct {
  char name[BR_SCENE_NAME_SIZE]; /**< File name without the extension. */
  BrTilemap *tilemap;            /**< NULL if the scene has no tiles. */
  BrSceneEntity entities[MAX_ENTITIES]; /**< What is placed in the scene. */
  int entity_count;                     /**< Number of entities used. */
} BrScene;

/**
 * @brief Opaque scene manager handle.
 *
 * Switches between the scenes in assets/scenes, by file name without the
 * extension. A scene is a JSON file:
 *
 * @code
 * {
 *   "tiles": [
 *     "....",
 *     "####"
 *   ],
 *   "entities": [
 *     { "type": "player", "x": 16, "y": 0 }
 *   ]
 * }
 * @endcode
 *
 * Only this format can be read, not JSON in general. "tiles" and "entities" can
 * both be left out. Tile rows have to be equally long, and '.' is an empty
 * tile.
 *
 * Adds these lines to the console:
 * - "scene list" shows every scene.
 * - "scene name" loads a scene, or restarts the current one.
 *
 * Created and owned by the BrApp.
 */
typedef struct BrSceneManager BrSceneManager;

/**
 * @brief What the scene files of a game can contain.
 *
 * The entity types are easiest to list with an enum:
 *
 * @code
 * enum { ENTITY_PADDLE, ENTITY_BALL };
 *
 * static const char *const ENTITY_NAMES[] = {
 *     [ENTITY_PADDLE] = "paddle",
 *     [ENTITY_BALL] = "ball",
 * };
 * @endcode
 */
typedef struct {
  const char *const *entity_names; /**< What scene files call each entity type.
                                      Must not be NULL. Each name has to be
                                      shorter than BR_SCENE_NAME_SIZE. */
  int entity_type_count;           /**< Must be greater than 0. */
  const BrTileType *tile_types; /**< Every kind of tile. NULL if the game has
                                   no tiles. */
  int tile_type_count;          /**< 0 if the game has no tiles. */
  int tile_size; /**< Width and height of a tile in pixels. Not used if the
                    game has no tiles. */
  int tile_draw_layer; /**< Draw order of the tiles, compared to the layer of
                          each BrRenderable. Not used if the game has no tiles.
                        */
} BrSceneSetup;

/**
 * @brief Tells the manager what the game's scenes can contain.
 *
 * Has to be called before a scene can be loaded.
 *
 * @param manager Manager to set up. Must not be NULL.
 * @param setup What scenes can contain. Must not be NULL. It is copied, but the
 * names and types it points to must outlive the manager.
 */
void br_scene_manager_setup(BrSceneManager *manager, const BrSceneSetup *setup);

/**
 * @brief Reads a scene, to replace the current one.
 *
 * The current scene keeps running until br_app_poll_event() returns a
 * BR_EVENT_SCENE_LOADED, so this is safe to call from anywhere. If it is called
 * again before that, only the last scene is used.
 *
 * @param manager Manager to load with. Must not be NULL, and must have been set
 * up.
 * @param name Name of the scene. Must not be NULL.
 * @return true on success, false if the file is missing or has a mistake in it,
 * such as an unknown entity type or tile. The reason is logged, and the current
 * scene is kept.
 */
bool br_scene_manager_load(BrSceneManager *manager, const char *name);

/**
 * @brief Returns the name of the current scene.
 *
 * Changes with BR_EVENT_SCENE_LOADED, not when br_scene_manager_load() is
 * called.
 *
 * @param manager Manager to ask. Must not be NULL.
 * @return The name, which is empty before the first scene.
 */
const char *br_scene_manager_get_name(const BrSceneManager *manager);

/**
 * @brief Returns the tiles of the current scene.
 *
 * @param manager Manager to ask. Must not be NULL.
 * @return The map, or NULL if the scene has no tiles. Destroyed when the scene
 * is switched, so ask for it again every frame.
 */
BrTilemap *br_scene_manager_get_tilemap(const BrSceneManager *manager);

#endif // BORKA_SCENE_H
