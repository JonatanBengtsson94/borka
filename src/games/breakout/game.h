#ifndef GAME_H
#define GAME_H

#include "borka.h"
#include "constants.h"
#include "scenes/scene.h"
#include "screen_shake.h"
#include <stdbool.h>

// Both audio assets are normalised to the same peak, so these only set the
// balance: the music sits well back, leaving room for hits on top of it.
#define MUSIC_VOLUME 0.3f
#define SFX_VOLUME 0.7f

typedef struct {
  BrApp *app; // Borrowed, main owns it.
  BrFont font;

  struct {
    BrTexture *paddle_recoil;
    BrTexture *ball_squash;
    BrTexture *background;
    BrTextureRegion brick_blue;
    BrTextureRegion brick_red;
    BrTextureRegion brick_green;
    BrTextureRegion trail[TRAIL_LENGTH]; // Largest, nearest the ball, first.
  } textures;

  struct {
    BrAnimation brick_blue_break;
    BrAnimation brick_red_break;
    BrAnimation brick_green_break;
    // After a bounce, ending on the round ball.
    BrAnimation ball_squash_vertical;
    BrAnimation ball_squash_horizontal;
    // The paddle dipping down when hit and springing back.
    BrAnimation paddle_recoil;
  } animations;

  struct {
    BrSound *paddle_hit;
    BrSound *wall_hit;
    BrSound *brick_hit;
  } sfx;

  struct {
    BrSound *menu;
    BrSound *gameplay;
  } music;

  Scene scene;
  ScreenShake screen_shake;

  int enemies_alive;
  int score;
  int highscore; // Best score this session. Never reset, so not saved.
  bool won;
  // Backing storage for the game over scene's score lines. Text renderables
  // only borrow their string, so it has to outlive the scene.
  char score_text[32];
  char highscore_text[32];
  bool game_over;
} GameState;

bool game_init(GameState *game);
void game_update(GameState *game, double delta_time);
void game_handle_event(GameState *game, BrEvent event);
void game_shutdown(GameState *game);

#endif // GAME_H
