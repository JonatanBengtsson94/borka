#ifndef BR_TILEMAP_H
#define BR_TILEMAP_H

#include "borka_render.h"
#include "borka_tilemap.h"
#include <stdbool.h>

#define BR_TILE_EMPTY '.'

// Asserts that the types can be used with this tile size, in pixels.
void br_tile_types_validate(const BrTileType *types, int count, int tile_size);
// Returns NULL if no type has the symbol.
const BrTileType *br_tile_type_find(const BrTileType *types, int count,
                                    char symbol);

// Creates a map from one symbol per tile, row by row from the top. Each has to
// be empty or one of the types, which are borrowed. Returns NULL if out of
// memory.
BrTilemap *br_tilemap_create(const char *symbols, BrVec2 size,
                             const BrTileType *types, int type_count,
                             int tile_size);
// Accepts NULL and does nothing.
void br_tilemap_destroy(BrTilemap *map);

// In pixels.
int br_tilemap_get_tile_size(const BrTilemap *map);

// Moves the tile animations forward.
void br_tilemap_update(BrTilemap *map, double delta_time);

// The position is where on the screen the upper-left corner of the map is.
void br_tilemap_draw(const BrTilemap *map, BrRenderer *renderer, int layer,
                     BrVec2 position);

#endif // BR_TILEMAP_H
