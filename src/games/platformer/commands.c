#include "commands.h"
#include "scenes/scenes.h"
#include <string.h>

static const struct {
  const char *name;
  SceneId id;
} SCENES[] = {
    {"main_menu", SCENE_MAIN_MENU},
    {"sandbox", SCENE_SANDBOX},
};
static const size_t SCENES_LENGTH = sizeof(SCENES) / sizeof(SCENES[0]);

static void list_scenes(const Game *game) {
  for (size_t i = 0; i < SCENES_LENGTH; i++) {
    if (SCENES[i].id == game->scene)
      BR_LOG_INFO("%s (current)", SCENES[i].name);
    else
      BR_LOG_INFO("%s", SCENES[i].name);
  }
}

static bool execute_scene(const char *name, void *user_data) {
  Game *game = user_data;
  assert(game);

  if (strcmp(name, "list") == 0) {
    list_scenes(game);
    return true;
  }

  if (name[0] == '\0') {
    BR_LOG_WARN("Missing scene name, try \"scene list\"");
    return false;
  }

  SceneId scene = SCENE_NONE;
  for (size_t i = 0; i < SCENES_LENGTH; i++) {
    if (strcmp(SCENES[i].name, name) == 0)
      scene = SCENES[i].id;
  }
  if (scene == SCENE_NONE) {
    BR_LOG_WARN("Unknown scene \"%s\", try \"scene list\"", name);
    return false;
  }

  if (!scene_load(game, scene)) {
    BR_LOG_ERROR("Failed to load scene %s, shutting down", name);
    game->app->should_shutdown = true;
    return false;
  }

  BR_LOG_INFO("Switched to scene %s", name);
  return true;
}

bool commands_register(Game *game) {
  assert(game);
  assert(game->app);

  if (!br_console_register_command(
          game->app->console, "scene",
          "\"scene list\" shows every scene, \"scene <name>\" loads one",
          execute_scene, game)) {
    BR_LOG_ERROR("Failed to register scene command");
    return false;
  }
  return true;
}
