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

// The sheet size is in tiles.
static void set_type(TileGrid *grid, TileId id, BrTexture *texture,
                     BrVec2 sheet_size, Layer layer) {
  assert(texture);
  assert(texture->size.x == sheet_size.x * TILE_SIZE);
  assert(texture->size.y == sheet_size.y * TILE_SIZE);
  (void)sheet_size; // Only read by asserts and logs, which release drops.
  grid->types[id] = (TileType){.texture = texture, .layer = layer};
  BR_LOG_TRACE("Tile type %d uses a %dx%d sheet on collision layer %d", id,
               sheet_size.x, sheet_size.y, layer);
}

// Tiles at the border count as connected to what is outside the grid, so that
// they look like they continue off screen.
static bool is_connected(const TileGrid *grid, TileId id, int x, int y) {
  if (x < 0 || x >= grid->size.x || y < 0 || y >= grid->size.y)
    return true;
  return tile_grid_get_tile(grid, x, y) == id;
}

// Column of a sheet laid out as: alone, left end, middle, right end. Rows are
// the same from top to bottom.
static int find_edge_cell(bool connected_before, bool connected_after) {
  if (connected_before && connected_after)
    return 2;
  if (connected_after)
    return 1;
  if (connected_before)
    return 3;
  return 0;
}

static BrVec2 find_ground_cell(const TileGrid *grid, int x, int y) {
  return (BrVec2){find_edge_cell(is_connected(grid, TILE_GROUND, x - 1, y),
                                 is_connected(grid, TILE_GROUND, x + 1, y)),
                  find_edge_cell(is_connected(grid, TILE_GROUND, x, y - 1),
                                 is_connected(grid, TILE_GROUND, x, y + 1))};
}

// One column per frame. The first row is the surface, the second is below it.
static BrVec2 find_lava_cell(const TileGrid *grid, int x, int y, int frame) {
  if (is_connected(grid, TILE_DEATHZONE, x, y - 1))
    return (BrVec2){frame, 1};
  return (BrVec2){frame, 0};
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

  set_type(grid, TILE_GROUND, assets->textures.ground_texture, (BrVec2){4, 4},
           LAYER_TERRAIN);
  set_type(grid, TILE_DEATHZONE, assets->textures.lava_texture,
           (BrVec2){TILE_ANIMATION_FRAMES, 2}, LAYER_DEATHZONE);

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

BrTextureRegion tile_grid_get_region(const TileGrid *grid, int x, int y,
                                     int frame) {
  assert(frame >= 0 && frame < TILE_ANIMATION_FRAMES);
  const TileType *type = tile_grid_get_type(grid, x, y);
  assert(type->texture);

  BrVec2 cell = {0, 0};
  switch (tile_grid_get_tile(grid, x, y)) {
  case TILE_GROUND:
    cell = find_ground_cell(grid, x, y);
    break;
  case TILE_DEATHZONE:
    cell = find_lava_cell(grid, x, y, frame);
    break;
  case TILE_EMPTY:
  case TILE_COUNT:
    // Ruled out by the assert above, neither has a texture.
    break;
  }

  return (BrTextureRegion){.texture = type->texture,
                           .position = {cell.x * TILE_SIZE, cell.y * TILE_SIZE},
                           .size = {TILE_SIZE, TILE_SIZE}};
}
