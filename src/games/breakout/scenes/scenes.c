#include "scenes.h"
#include "constants.h"
#include "entities/entities.h"
#include <stdio.h>
#include <string.h>

typedef enum {
  ENTITY_CAMERA,
  ENTITY_BACKGROUND,
  ENTITY_PADDLE,
  ENTITY_BALL,
  ENTITY_WALLS,
  ENTITY_BRICK_RED,
  ENTITY_BRICK_GREEN,
  ENTITY_BRICK_BLUE,
  ENTITY_MENU_MUSIC,
  ENTITY_GAMEPLAY_MUSIC,
  ENTITY_START_PROMPT,
  ENTITY_REPLAY_PROMPT,
  ENTITY_RESULT,
  ENTITY_SCORE,
  ENTITY_HIGHSCORE,
} EntityType;

static const char *const ENTITY_NAMES[] = {
    [ENTITY_CAMERA] = "camera",
    [ENTITY_BACKGROUND] = "background",
    [ENTITY_PADDLE] = "paddle",
    [ENTITY_BALL] = "ball",
    [ENTITY_WALLS] = "walls",
    [ENTITY_BRICK_RED] = "brick_red",
    [ENTITY_BRICK_GREEN] = "brick_green",
    [ENTITY_BRICK_BLUE] = "brick_blue",
    [ENTITY_MENU_MUSIC] = "menu_music",
    [ENTITY_GAMEPLAY_MUSIC] = "gameplay_music",
    [ENTITY_START_PROMPT] = "start_prompt",
    [ENTITY_REPLAY_PROMPT] = "replay_prompt",
    [ENTITY_RESULT] = "result",
    [ENTITY_SCORE] = "score",
    [ENTITY_HIGHSCORE] = "highscore",
};

void scenes_register(GameState *game) {
  assert(game);
  assert(game->app);
  BrSceneSetup setup = {
      .entity_names = ENTITY_NAMES,
      .entity_type_count = sizeof(ENTITY_NAMES) / sizeof(ENTITY_NAMES[0]),
  };
  br_scene_manager_setup(game->app->scene_manager, &setup);
}

// A track shared by both scenes keeps playing instead of restarting.
static bool switch_music(GameState *game, BrSound *next) {
  BrSound *current = game->scene.music;
  if (current == next)
    return true;
  if (current)
    br_sound_stop(current);
  br_sound_play_looping(next, MUSIC_VOLUME);
  game->scene.music = next;
  return true;
}

static bool set_prompt(GameState *game, char *text, BrVec2 position) {
  game->scene.prompt = text;
  game->scene.prompt_position = position;
  return true;
}

static bool create_result(GameState *game, BrVec2 position) {
  char *text = "GAME OVER";
  if (game->won)
    text = "YOU WIN";
  return text_create(game, text, position);
}

static bool create_score(GameState *game, BrVec2 position) {
  snprintf(game->score_text, sizeof(game->score_text), "SCORE %d", game->score);
  return text_create(game, game->score_text, position);
}

static bool create_highscore(GameState *game, BrVec2 position) {
  snprintf(game->highscore_text, sizeof(game->highscore_text), "BEST %d",
           game->highscore);
  return text_create(game, game->highscore_text, position);
}

static bool create_entity(GameState *game, EntityType type, BrVec2 position) {
  switch (type) {
  case ENTITY_CAMERA:
    return br_camera_create(game->app->registry, position,
                            (BrVec2){GAME_WIDTH, GAME_HEIGHT}) !=
           BR_INVALID_ENTITY;
  case ENTITY_BACKGROUND:
    return background_create(game, position);
  case ENTITY_PADDLE:
    return paddle_create(game, position);
  case ENTITY_BALL:
    return ball_create(game, position);
  case ENTITY_WALLS:
    return walls_create(game);
  case ENTITY_BRICK_RED:
    return brick_create(game, BRICK_RED, position);
  case ENTITY_BRICK_GREEN:
    return brick_create(game, BRICK_GREEN, position);
  case ENTITY_BRICK_BLUE:
    return brick_create(game, BRICK_BLUE, position);
  case ENTITY_MENU_MUSIC:
    return switch_music(game, game->music.menu);
  case ENTITY_GAMEPLAY_MUSIC:
    return switch_music(game, game->music.gameplay);
  case ENTITY_START_PROMPT:
    return set_prompt(game, "PRESS ANY KEY TO START", position);
  case ENTITY_REPLAY_PROMPT:
    return set_prompt(game, "PRESS ANY KEY TO PLAY AGAIN", position);
  case ENTITY_RESULT:
    return create_result(game, position);
  case ENTITY_SCORE:
    return create_score(game, position);
  case ENTITY_HIGHSCORE:
    return create_highscore(game, position);
  }
  return false;
}

static void reset_game(GameState *game, const char *scene_name) {
  if (game->score > game->highscore)
    game->highscore = game->score;
  // The game over scene shows how the last level went.
  if (strcmp(scene_name, SCENE_GAME_OVER) != 0) {
    game->score = 0;
    game->won = false;
  }
  game->game_over = false;
  game->app->paused = false;
  game->enemies_alive = 0;
  game->screen_shake = (ScreenShake){0};
  // The music plays on until the scene's own replaces it.
  game->scene = (Scene){.music = game->scene.music};
}

void scene_create(GameState *game, const BrScene *scene) {
  assert(game);
  assert(scene);

  reset_game(game, scene->name);
  for (int i = 0; i < scene->entity_count; i++) {
    BrSceneEntity entity = scene->entities[i];
    if (!create_entity(game, entity.type, entity.position))
      BR_LOG_ERROR("Failed to create %s", ENTITY_NAMES[entity.type]);
  }
  BR_LOG_DEBUG("Created scene \"%s\"", scene->name);
}

// Menus only show their prompt, and only accept a key press, once
// MENU_INPUT_DELAY has passed. Both happen together so the prompt is never
// on screen while presses are still being ignored.
void scene_update(GameState *game, double delta_time) {
  assert(game);
  Scene *scene = &game->scene;
  scene->elapsed += delta_time;

  if (!scene->prompt || scene->input_ready || scene->elapsed < MENU_INPUT_DELAY)
    return;

  BR_LOG_DEBUG("Showing menu prompt \"%s\"", scene->prompt);
  if (!text_create(game, scene->prompt, scene->prompt_position))
    BR_LOG_ERROR("Failed to create menu prompt");
  scene->input_ready = true;
}
