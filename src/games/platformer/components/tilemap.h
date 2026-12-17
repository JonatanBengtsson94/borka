#ifndef TILEMAP_H
#define TILEMAP_H

#include "tile_grid.h"

// The entity's Position is the top left corner of the grid.
typedef struct {
  const TileGrid *grid; // Borrowed from Game.
} Tilemap;

#endif // TILEMAP_H
