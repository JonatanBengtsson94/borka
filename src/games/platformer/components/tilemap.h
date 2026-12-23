#ifndef TILEMAP_H
#define TILEMAP_H

#include "tile_grid.h"

// The entity's Position is the top left corner of the grid.
typedef struct {
  const TileGrid *grid; // Borrowed from Game.
  // Shared by every animated tile, so that neighbours line up.
  int current_frame;
  float elapsed_time;
} Tilemap;

#endif // TILEMAP_H
