#ifndef ASSETS_H
#define ASSETS_H

#include "borka.h"
#include "components/animator.h"
#include "constants.h"

typedef struct {
  BrTexture *player_texture;
  BrTexture *ground_texture;
  BrTexture *deathzone_texture;
} Textures;

// One array per kind of entity, indexed by AnimationId.
typedef struct {
  Animation player[ANIMATION_COUNT];
} Animations;

typedef struct {
  Textures textures;
  Animations animations;
} Assets;

// Expects a zeroed Assets, so a partial load can be cleaned up.
bool assets_load(Assets *assets);
void assets_destroy(Assets *assets);

#endif // ASSETS_H
