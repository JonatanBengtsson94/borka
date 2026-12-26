#ifndef GAME_H
#define GAME_H

#include "assets/assets.h"
#include "borka.h"
#include "powerups.h"

typedef struct {
  BrApp *app; // Borrowed, main owns it.
  Assets assets;
  Powerups powerups;
} Game;

void game_update(Game *game, double delta_time);
void game_handle_event(Game *game, BrEvent event);
// Expects a zeroed Game with app set.
bool game_init(Game *game);
void game_shutdown(Game *game);

#endif // GAME_H
