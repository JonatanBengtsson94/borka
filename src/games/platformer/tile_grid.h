#ifndef TILE_GRID_H
#define TILE_GRID_H

#include "assets/assets.h"
#include "borka.h"
#include <stdbool.h>
#include <stdint.h>

typedef enum {
  TILE_EMPTY,
  TILE_GROUND,
  TILE_DEATHZONE,
  TILE_COUNT,
} TileId;

typedef struct {
  BrTexture *texture; // Borrowed from Assets, NULL if it isn't drawn.
  uint8_t layer;      // Collision layer, 0 if nothing collides with it.
} TileType;

// A grid of TILE_SIZE tiles. Placed in the world by a Tilemap.
typedef struct {
  TileId *tiles; // Row by row, from the top left.
  BrVec2 size;   // In tiles.
  TileType types[TILE_COUNT];
} TileGrid;

// Reads a grid from one string per row, all equally long, with one character
// per tile: '.' is empty, '#' is ground and 'x' is deathzone. The rows are only
// read during the call. Expects a zeroed TileGrid.
bool tile_grid_load(TileGrid *grid, const char *const *rows, int row_count,
                    const Assets *assets);
// Leaves the grid zeroed, so it can be loaded again.
void tile_grid_destroy(TileGrid *grid);

// Everything outside the grid is TILE_EMPTY.
TileId tile_grid_get_tile(const TileGrid *grid, int x, int y);
const TileType *tile_grid_get_type(const TileGrid *grid, int x, int y);
// The part of the tile's texture to draw, which depends on its neighbours. Only
// for tiles that are drawn. The frame is below TILE_ANIMATION_FRAMES and only
// matters for animated tiles.
BrTextureRegion tile_grid_get_region(const TileGrid *grid, int x, int y,
                                     int frame);

#endif // TILE_GRID_H
