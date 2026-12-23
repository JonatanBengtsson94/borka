#ifndef BORKA_TILEMAP_H
#define BORKA_TILEMAP_H

#include "borka_math.h"
#include "borka_render.h"
#include "borka_texture.h"
#include <stdint.h>

/**
 * @brief How the pieces of a tile's texture are laid out.
 *
 * The piece that is drawn depends on which neighbours are of the same type.
 * Neighbours outside the map count as the same type, so that tiles look like
 * they continue off screen.
 */
typedef enum {
  BR_TILE_SHEET_EDGES,   /**< 4x4 pieces. The columns are alone, left end,
                            middle and right end, and the rows are the same from
                            top to bottom. */
  BR_TILE_SHEET_SURFACE, /**< Two rows, the surface and what is below it, with
                            one column per animation frame. */
} BrTileSheet;

/**
 * @brief A kind of tile that scene files can place.
 */
typedef struct {
  char symbol;        /**< What scene files call it. Must not be '.', which is
                         an empty tile. */
  BrTexture *texture; /**< Sheet with its pieces. Must not be NULL. */
  BrTileSheet sheet;  /**< How the texture is laid out. */
  float frame_time;   /**< Seconds each animation frame shows. Only used by
                         BR_TILE_SHEET_SURFACE. */
  uint8_t layer;      /**< Collision layer. Only used by the game's own
                         collision handling. */
} BrTileType;

/**
 * @brief Opaque handle to the tiles of a scene.
 *
 * The top left corner of the map is at (0, 0). Created and owned by the
 * BrSceneManager, see br_scene_manager_get_tilemap().
 */
typedef struct BrTilemap BrTilemap;

/**
 * @brief Returns the size of a map.
 *
 * @param map Map to measure. Must not be NULL.
 * @return Number of tiles across and down.
 */
BrVec2 br_tilemap_get_size(const BrTilemap *map);

/**
 * @brief Returns what kind of tile is at a position.
 *
 * @param map Map to look in. Must not be NULL.
 * @param x Column, counted in tiles from the left. Can be outside the map.
 * @param y Row, counted in tiles from the top. Can be outside the map.
 * @return The type, or NULL if the tile is empty or outside the map.
 */
const BrTileType *br_tilemap_get_type(const BrTilemap *map, int x, int y);

/**
 * @brief Moves the tile animations forward.
 *
 * @param map Map to update. Must not be NULL.
 * @param delta_time Seconds since the last update.
 */
void br_tilemap_update(BrTilemap *map, double delta_time);

/**
 * @brief Draws every tile of a map.
 *
 * @param map Map to draw. Must not be NULL.
 * @param renderer Renderer to draw with. Must not be NULL.
 * @param layer Layer to draw on, as for br_renderer_draw_texture().
 */
void br_tilemap_draw(const BrTilemap *map, BrRenderer *renderer, int layer);

#endif // BORKA_TILEMAP_H
