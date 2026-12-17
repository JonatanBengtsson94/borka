#include "tile_grid.h"
#include "components/components.h"
#include "constants.h"
#include <string.h>

static TileId tile_from_char(char c) {
  switch (c) {
  case '.':
    return TILE_EMPTY;
  case '#':
    return TILE_GROUND;
  case 'x':
    return TILE_DEATHZONE;
  }
  BR_LOG_ERROR("Unknown tile '%c'", c);
  assert(false);
  return TILE_EMPTY;
}

static void set_type(TileGrid *grid, TileId id, const BrTexture *texture,
                     Layer layer) {
  assert(texture);
  assert(texture->size.x == TILE_SIZE && texture->size.y == TILE_SIZE);
  grid->types[id] = (TileType){.texture = texture, .layer = layer};
}

bool tile_grid_load(TileGrid *grid, const char *const *rows, int row_count,
                    const Assets *assets) {
  assert(grid);
  assert(!grid->tiles);
  assert(rows);
  assert(row_count > 0);
  assert(assets);

  BrVec2 size = {strlen(rows[0]), row_count};
  assert(size.x > 0);
  BR_LOG_DEBUG("Loading %dx%d tile grid", size.x, size.y);

  grid->tiles = malloc(sizeof(TileId) * size.x * size.y);
  if (!grid->tiles) {
    BR_LOG_ERROR("Failed to allocate %dx%d tiles", size.x, size.y);
    return false;
  }
  grid->size = size;

  for (int y = 0; y < size.y; y++) {
    assert(strlen(rows[y]) == (size_t)size.x);
    for (int x = 0; x < size.x; x++)
      grid->tiles[y * size.x + x] = tile_from_char(rows[y][x]);
    BR_LOG_TRACE("Loaded tile row %d: %s", y, rows[y]);
  }

  set_type(grid, TILE_GROUND, assets->textures.ground_texture, LAYER_TERRAIN);
  set_type(grid, TILE_DEATHZONE, assets->textures.deathzone_texture,
           LAYER_DEATHZONE);

  BR_LOG_DEBUG("Loaded tile grid");
  return true;
}

void tile_grid_destroy(TileGrid *grid) {
  assert(grid);
  BR_LOG_DEBUG("Destroying %dx%d tile grid", grid->size.x, grid->size.y);
  free(grid->tiles);
  *grid = (TileGrid){0};
}

TileId tile_grid_get_tile(const TileGrid *grid, int x, int y) {
  assert(grid);
  if (x < 0 || x >= grid->size.x || y < 0 || y >= grid->size.y)
    return TILE_EMPTY;
  return grid->tiles[y * grid->size.x + x];
}

const TileType *tile_grid_get_type(const TileGrid *grid, int x, int y) {
  return &grid->types[tile_grid_get_tile(grid, x, y)];
}
