#ifndef GAME_H
#define GAME_H

#include "assets/assets.h"
#include "borka.h"
#include "tile_grid.h"

typedef struct {
  BrApp *app; // Borrowed, main owns it.
  Assets assets;
  TileGrid tile_grid; // The loaded scene's, borrowed by its tilemap entity.
} Game;

void game_update(Game *game, double delta_time);
void game_handle_event(Game *game, BrEvent event);
// Expects a zeroed Game with app set.
bool game_init(Game *game);
void game_shutdown(Game *game);

#endif // GAME_H
