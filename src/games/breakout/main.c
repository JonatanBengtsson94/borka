#include "constants.h"
#include "game.h"

int main() {
  BrApp *app = br_app_create("Breakout", GAME_WIDTH, GAME_HEIGHT);
  if (!app)
    return -1;
  GameState game = {0};
  game.app = app;

  if (!game_init(&game)) {
    br_app_destroy(app);
    return -1;
  }

  while (br_app_update(app)) {
    BrEvent event;
    while (br_app_poll_event(app, &event))
      game_handle_event(&game, event);

    game_update(&game, app->delta_time);
  }

  game_shutdown(&game);
  br_app_destroy(app);
  return 0;
}
