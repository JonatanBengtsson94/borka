#include "constants.h"
#include "game.h"

static void handle_event(void *data, BrEvent event) {
  game_handle_event(data, event);
}

static void update(void *data, double delta_time) {
  game_update(data, delta_time);
}

int main() {
  BrApp *app = br_app_create("Platformer", GAME_WIDTH, GAME_HEIGHT);
  if (!app)
    return -1;

  Game game = {.app = app};
  if (!game_init(&game)) {
    br_app_destroy(app);
    return -1;
  }

  br_app_run(app, (BrAppLoop){.handle_event = handle_event,
                              .update = update,
                              .data = &game,
                              .max_fps = MAX_FPS});

  game_shutdown(&game);
  br_app_destroy(app);
  return 0;
}
