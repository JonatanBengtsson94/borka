#include "pch.h"

#include "borka_log.h"
#include "br_tilemap.h"

#define EDGE_CELLS 4
#define SURFACE_ROWS 2

struct BrTilemap {
  const BrTileType **tiles; // Row by row from the top, NULL where empty.
  BrVec2 size;
  int tile_size;       // Width and height of a tile in pixels.
  double elapsed_time; // Shared by every tile, so that neighbours line up.
};

// --- TILE TYPES ---

void br_tile_types_validate(const BrTileType *types, int count, int tile_size) {
  assert(types);
  assert(count > 0);
  assert(tile_size > 0);

  for (int i = 0; i < count; i++) {
    const BrTileType *type = &types[i];
    assert(type->symbol != '\0' && type->symbol != BR_TILE_EMPTY);
    assert(br_tile_type_find(types, i, type->symbol) == NULL);
    assert(type->texture);

    switch (type->sheet) {
    case BR_TILE_SHEET_EDGES:
      assert(type->texture->size.x == EDGE_CELLS * tile_size);
      assert(type->texture->size.y == EDGE_CELLS * tile_size);
      break;
    case BR_TILE_SHEET_SURFACE:
      assert(type->texture->size.x >= tile_size);
      assert(type->texture->size.x % tile_size == 0);
      assert(type->texture->size.y == SURFACE_ROWS * tile_size);
      assert(type->frame_time > 0);
      break;
    }
    BR_LOG_TRACE("Tile '%c' uses a %dx%d texture on collision layer %d",
                 type->symbol, type->texture->size.x, type->texture->size.y,
                 type->collision_layer);
  }
  (void)tile_size; // Only read by asserts, which release drops.
}

const BrTileType *br_tile_type_find(const BrTileType *types, int count,
                                    char symbol) {
  for (int i = 0; i < count; i++) {
    if (types[i].symbol == symbol)
      return &types[i];
  }
  return NULL;
}

// --- MAP ---

BrTilemap *br_tilemap_create(const char *symbols, BrVec2 size,
                             const BrTileType *types, int type_count,
                             int tile_size) {
  assert(symbols);
  assert(size.x > 0 && size.y > 0);
  assert(types);
  assert(tile_size > 0);

  BrTilemap *map = calloc(1, sizeof(BrTilemap));
  if (!map) {
    BR_LOG_ERROR("Failed to allocate tilemap");
    return NULL;
  }

  size_t count = (size_t)size.x * size.y;
  map->tiles = calloc(count, sizeof(BrTileType *));
  if (!map->tiles) {
    BR_LOG_ERROR("Failed to allocate %dx%d tiles", size.x, size.y);
    free(map);
    return NULL;
  }
  map->size = size;
  map->tile_size = tile_size;

  for (size_t i = 0; i < count; i++) {
    if (symbols[i] == BR_TILE_EMPTY)
      continue;
    map->tiles[i] = br_tile_type_find(types, type_count, symbols[i]);
    assert(map->tiles[i]);
  }

  BR_LOG_DEBUG("Created %dx%d tilemap", size.x, size.y);
  return map;
}

void br_tilemap_destroy(BrTilemap *map) {
  if (!map)
    return;
  BR_LOG_DEBUG("Destroying %dx%d tilemap", map->size.x, map->size.y);
  free(map->tiles);
  free(map);
}

static bool is_inside(const BrTilemap *map, int x, int y) {
  return x >= 0 && x < map->size.x && y >= 0 && y < map->size.y;
}

BrVec2 br_tilemap_get_size(const BrTilemap *map) {
  assert(map);
  return map->size;
}

int br_tilemap_get_tile_size(const BrTilemap *map) {
  assert(map);
  return map->tile_size;
}

const BrTileType *br_tilemap_get_type(const BrTilemap *map, int x, int y) {
  assert(map);
  if (!is_inside(map, x, y))
    return NULL;
  return map->tiles[y * map->size.x + x];
}

void br_tilemap_update(BrTilemap *map, double delta_time) {
  assert(map);
  map->elapsed_time += delta_time;
}

// --- DRAWING ---

static bool is_connected(const BrTilemap *map, const BrTileType *type, int x,
                         int y) {
  return !is_inside(map, x, y) || br_tilemap_get_type(map, x, y) == type;
}

static int find_edge_cell(bool connected_before, bool connected_after) {
  if (connected_before && connected_after)
    return 2;
  if (connected_after)
    return 1;
  if (connected_before)
    return 3;
  return 0;
}

// Column and row in the type's sheet.
static BrVec2 find_cell(const BrTilemap *map, const BrTileType *type, int x,
                        int y) {
  BrVec2 cell = {0, 0};
  switch (type->sheet) {
  case BR_TILE_SHEET_EDGES:
    cell.x = find_edge_cell(is_connected(map, type, x - 1, y),
                            is_connected(map, type, x + 1, y));
    cell.y = find_edge_cell(is_connected(map, type, x, y - 1),
                            is_connected(map, type, x, y + 1));
    break;
  case BR_TILE_SHEET_SURFACE:
    cell.x = (int)(map->elapsed_time / type->frame_time) %
             (type->texture->size.x / map->tile_size);
    if (is_connected(map, type, x, y - 1))
      cell.y = 1;
    break;
  }
  return cell;
}

void br_tilemap_draw(const BrTilemap *map, BrRenderer *renderer, int layer,
                     BrVec2 position) {
  assert(map);
  assert(renderer);

  int tile_size = map->tile_size;
  for (int y = 0; y < map->size.y; y++) {
    for (int x = 0; x < map->size.x; x++) {
      const BrTileType *type = br_tilemap_get_type(map, x, y);
      if (!type)
        continue;

      BrVec2 cell = find_cell(map, type, x, y);
      BrTextureRegion region = {
          .texture = type->texture,
          .position = {cell.x * tile_size, cell.y * tile_size},
          .size = {tile_size, tile_size}};
      BrVec2 tile = {position.x + x * tile_size, position.y + y * tile_size};
      br_renderer_draw_texture_region(renderer, layer, tile, region, false);
    }
  }
}
