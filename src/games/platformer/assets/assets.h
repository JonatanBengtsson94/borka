#ifndef ASSETS_H
#define ASSETS_H

#include "borka.h"
#include "constants.h"

typedef struct {
  BrTexture *player_texture;
  BrTexture *ground_texture;
  BrTexture *lava_texture;
  BrTexture *airstrafe_texture;
  BrTexture *cave_textures[CAVE_LAYER_COUNT]; // From back to front.
  BrTexture *menu_background_texture;
  BrTexture *menu_splash_texture;
} Textures;

typedef struct {
  BrAnimation player_idle;
  BrAnimation player_run;
  BrAnimation player_jump;
  BrAnimation player_fall;
} Animations;

typedef struct {
  Textures textures;
  Animations animations;
  BrTileType tile_types[TILE_TYPE_COUNT];
  BrFont font;
} Assets;

// Expects a zeroed Assets, so a partial load can be cleaned up.
bool assets_load(Assets *assets);
void assets_destroy(Assets *assets);

#endif // ASSETS_H
