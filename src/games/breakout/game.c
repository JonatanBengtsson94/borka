#include "game.h"
#include "borka_audio.h"
#include "components/components.h"
#include "entities/entities.h"
#include "scenes/scenes.h"
#include "systems/systems.h"

bool game_init(GameState *game) {
  if (!components_register(game->app->registry)) {
    BR_LOG_ERROR("Failed to register components");
    goto error;
  }

  if (!systems_register(game->app->registry)) {
    BR_LOG_ERROR("Failed to register systems");
    goto error;
  }

  game->textures.paddle = br_texture_create("assets/textures/paddle.png");
  if (!game->textures.paddle) {
    BR_LOG_ERROR("Failed to load paddle texture");
    goto error;
  }

  game->textures.ball = br_texture_create("assets/textures/ball.png");
  if (!game->textures.ball) {
    BR_LOG_ERROR("Failed to load ball texture");
    goto error;
  }

  game->textures.ball_squash =
      br_texture_create("assets/textures/ball_squash.png");
  if (!game->textures.ball_squash) {
    BR_LOG_ERROR("Failed to load ball squash texture");
    goto error;
  }

  BrTextureRegion ball_rest = {
      .texture = game->textures.ball, .position = {0, 0}, .size = {8, 8}};

  // Flattened, for bounces off something above or below the ball.
  game->animations.ball_squash_vertical[0] = (BrTextureRegion){
      .texture = game->textures.ball_squash, .position = {0, 0}, .size = {10, 6}};
  game->animations.ball_squash_vertical[1] = (BrTextureRegion){
      .texture = game->textures.ball_squash, .position = {10, 0}, .size = {9, 7}};
  game->animations.ball_squash_vertical[2] = ball_rest;
  game->animations.ball_squash_vertical_offsets[0] = (BrVec2){-1, 1};
  game->animations.ball_squash_vertical_offsets[1] = (BrVec2){-1, 1};
  game->animations.ball_squash_vertical_offsets[2] = (BrVec2){0, 0};

  // Narrowed, for bounces off something beside the ball.
  game->animations.ball_squash_horizontal[0] = (BrTextureRegion){
      .texture = game->textures.ball_squash, .position = {20, 0}, .size = {6, 10}};
  game->animations.ball_squash_horizontal[1] = (BrTextureRegion){
      .texture = game->textures.ball_squash, .position = {30, 0}, .size = {7, 9}};
  game->animations.ball_squash_horizontal[2] = ball_rest;
  game->animations.ball_squash_horizontal_offsets[0] = (BrVec2){1, -1};
  game->animations.ball_squash_horizontal_offsets[1] = (BrVec2){1, -1};
  game->animations.ball_squash_horizontal_offsets[2] = (BrVec2){0, 0};

  BrTextureRegion paddle_region = {.texture = game->textures.paddle,
                                   .position = {0, 0},
                                   .size = game->textures.paddle->size};
  for (int i = 0; i < 3; i++) {
    game->animations.paddle_recoil[i] = paddle_region;
    game->animations.paddle_recoil_offsets[i] = (BrVec2){0, 2 - i};
  }

  game->textures.background =
      br_texture_create("assets/textures/background.png");
  if (!game->textures.background) {
    BR_LOG_ERROR("Failed to load background texture");
    goto error;
  }

  BrTexture *font_atlas = br_texture_create("assets/fonts/font_atlas.png");
  if (!font_atlas) {
    BR_LOG_ERROR("Failed to load font atlas");
    goto error;
  }

  // Sets font_atlas even on failure, so game_shutdown still frees it.
  if (!br_font_init(&game->font, font_atlas, (BrVec2){8, 8}, (BrVec2){2, 2},
                    "ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789")) {
    BR_LOG_ERROR("Failed to set up font");
    goto error;
  }

  BrTexture *trail_atlas = br_texture_create("assets/textures/trail.png");
  if (!trail_atlas) {
    BR_LOG_ERROR("Failed to load trail atlas");
    goto error;
  }

  game->textures.trail[0] = (BrTextureRegion){
      .texture = trail_atlas, .position = {0, 0}, .size = {4, 4}};

  game->textures.trail[1] = (BrTextureRegion){
      .texture = trail_atlas, .position = {8, 0}, .size = {2, 2}};

  game->textures.trail[2] = (BrTextureRegion){
      .texture = trail_atlas, .position = {16, 0}, .size = {1, 1}};

  BrTexture *brick_atlas = br_texture_create("assets/textures/bricks.png");
  if (!brick_atlas) {
    BR_LOG_ERROR("Failed to load brick atlas");
    goto error;
  }

  game->textures.brick_green = (BrTextureRegion){
      .texture = brick_atlas, .position = {0, 0}, .size = {16, 8}};

  game->textures.brick_red = (BrTextureRegion){
      .texture = brick_atlas, .position = {0, 8}, .size = {16, 8}};

  game->textures.brick_blue = (BrTextureRegion){
      .texture = brick_atlas, .position = {0, 16}, .size = {16, 8}};

  game->animations.brick_green_break[0] = (BrTextureRegion){
      .texture = brick_atlas, .position = {0, 0}, .size = {16, 8}};

  game->animations.brick_green_break[1] = (BrTextureRegion){
      .texture = brick_atlas, .position = {16, 0}, .size = {16, 8}};

  game->animations.brick_green_break[2] = (BrTextureRegion){
      .texture = brick_atlas, .position = {32, 0}, .size = {16, 8}};

  game->animations.brick_red_break[0] = (BrTextureRegion){
      .texture = brick_atlas, .position = {0, 8}, .size = {16, 8}};

  game->animations.brick_red_break[1] = (BrTextureRegion){
      .texture = brick_atlas, .position = {16, 8}, .size = {16, 8}};

  game->animations.brick_red_break[2] = (BrTextureRegion){
      .texture = brick_atlas, .position = {32, 8}, .size = {16, 8}};

  game->animations.brick_blue_break[0] = (BrTextureRegion){
      .texture = brick_atlas, .position = {0, 16}, .size = {16, 8}};

  game->animations.brick_blue_break[1] = (BrTextureRegion){
      .texture = brick_atlas, .position = {16, 16}, .size = {16, 8}};

  game->animations.brick_blue_break[2] = (BrTextureRegion){
      .texture = brick_atlas, .position = {32, 16}, .size = {16, 8}};

  game->sfx.paddle_hit = br_sound_create("assets/sfx/paddle.flac");
  if (!game->sfx.paddle_hit) {
    BR_LOG_ERROR("Failed to load paddle sfx");
    goto error;
  }

  game->sfx.wall_hit = br_sound_create("assets/sfx/wall.flac");
  if (!game->sfx.wall_hit) {
    BR_LOG_ERROR("Failed to load wall sfx");
    goto error;
  }

  game->sfx.brick_hit = br_sound_create("assets/sfx/brick.flac");
  if (!game->sfx.brick_hit) {
    BR_LOG_ERROR("Failed to load brick sfx");
    goto error;
  }

  game->music.menu = br_sound_create("assets/music/background.flac");
  if (!game->music.menu) {
    BR_LOG_ERROR("Failed to load menu music");
    goto error;
  }

  game->music.gameplay = br_sound_create("assets/music/gameplay.flac");
  if (!game->music.gameplay) {
    BR_LOG_ERROR("Failed to load gameplay music");
    goto error;
  }

  game->enemies_alive = 0;

  scenes_register(game);
  if (!br_scene_manager_load(game->app->scene_manager, SCENE_START)) {
    BR_LOG_ERROR("Failed to load start scene");
    goto error;
  }

  return true;

error:
  game_shutdown(game);
  return false;
}

void game_shutdown(GameState *game) {
  if (game->textures.paddle)
    br_texture_destroy(game->textures.paddle);
  if (game->textures.ball)
    br_texture_destroy(game->textures.ball);
  if (game->textures.ball_squash)
    br_texture_destroy(game->textures.ball_squash);
  if (game->textures.background)
    br_texture_destroy(game->textures.background);
  if (game->font.font_atlas) {
    br_texture_destroy(game->font.font_atlas);
  }
  if (game->textures.brick_green.texture) {
    br_texture_destroy(game->textures.brick_green.texture);
  }
  if (game->textures.trail[0].texture)
    br_texture_destroy(game->textures.trail[0].texture);
  if (game->sfx.paddle_hit)
    br_sound_destroy(game->sfx.paddle_hit);
  if (game->sfx.wall_hit)
    br_sound_destroy(game->sfx.wall_hit);
  if (game->sfx.brick_hit)
    br_sound_destroy(game->sfx.brick_hit);
  if (game->music.menu)
    br_sound_destroy(game->music.menu);
  if (game->music.gameplay)
    br_sound_destroy(game->music.gameplay);
}

void game_handle_event(GameState *game, BrEvent event) {
  if (event.type == BR_EVENT_SCENE_LOADED) {
    scene_create(game, event.data.scene);
    return;
  }
  if (event.type != BR_EVENT_KEY_PRESSED &&
      event.type != BR_EVENT_KEY_RELEASED)
    return;

  // Only a press starts a run, so releasing a key still held when the last
  // run ended does not skip the game over screen. The key is not forwarded
  // either, or starting with space would pause the new level. Presses are
  // ignored until the menu shows its prompt, see scene_update().
  if (game->scene.prompt) {
    if (event.type == BR_EVENT_KEY_PRESSED && game->scene.input_ready &&
        !br_scene_manager_load(game->app->scene_manager, SCENE_LEVEL_01))
      BR_LOG_ERROR("Failed to start level 1");
    return;
  }

  system_input(game, event);
}

// The engine has just moved everything. This reacts to that first, and then
// decides how things move next.
void game_update(GameState *game, double delta_time) {
  scene_update(game, delta_time);
  screen_shake_update(&game->screen_shake, game->app->registry, delta_time);
  if (game->game_over) {
    // The level has ended, so there is no scene to fall back on.
    if (!br_scene_manager_load(game->app->scene_manager, SCENE_GAME_OVER)) {
      BR_LOG_ERROR("Failed to load game over scene");
      game->app->should_shutdown = true;
    }
    return;
  }

  // Before the pause, which can start in the same frame as a hit. The engine
  // only tells about it once.
  system_collision_handling(game);
  if (game->app->paused)
    return;

  system_animation(game->app->registry, delta_time);
  system_trail(game->app->registry);
  system_player_movement(game->app->registry);
}
