#ifndef ASSETS_H
#define ASSETS_H

#include "borka.h"
#include "constants.h"

typedef struct {
  BrTexture *player_texture;
  BrTexture *ground_texture;
} Textures;

// Frames point into the textures above.
typedef struct {
  BrTextureRegion player_idle[PLAYER_IDLE_FRAMES];
} Animations;

typedef struct {
  Textures textures;
  Animations animations;
} Assets;

// Expects a zeroed Assets, so a partial load can be cleaned up.
bool assets_load(Assets *assets);
void assets_destroy(Assets *assets);

#endif // ASSETS_H
