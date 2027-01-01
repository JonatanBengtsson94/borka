#include "assets.h"
#include "collision_layer.h"
#include "components/components.h"

static const char *const CAVE_TEXTURE_PATHS[CAVE_LAYER_COUNT] = {
    "assets/textures/cave_glow.png",
    "assets/textures/cave_far_pillars.png",
    "assets/textures/cave_near_pillars.png",
    "assets/textures/cave_rock.png",
};

void assets_destroy(Assets *assets) {
  assert(assets);
  BR_LOG_DEBUG("Destroying assets");
  if (assets->textures.player_texture) {
    br_texture_destroy(assets->textures.player_texture);
    assets->textures.player_texture = NULL;
  }
  if (assets->textures.ground_texture) {
    br_texture_destroy(assets->textures.ground_texture);
    assets->textures.ground_texture = NULL;
  }
  if (assets->textures.lava_texture) {
    br_texture_destroy(assets->textures.lava_texture);
    assets->textures.lava_texture = NULL;
  }
  if (assets->textures.airstrafe_texture) {
    br_texture_destroy(assets->textures.airstrafe_texture);
    assets->textures.airstrafe_texture = NULL;
  }
  for (int i = 0; i < CAVE_LAYER_COUNT; i++) {
    br_texture_destroy(assets->textures.cave_textures[i]);
    assets->textures.cave_textures[i] = NULL;
  }
  if (assets->textures.menu_background_texture) {
    br_texture_destroy(assets->textures.menu_background_texture);
    assets->textures.menu_background_texture = NULL;
  }
  if (assets->textures.menu_splash_texture) {
    br_texture_destroy(assets->textures.menu_splash_texture);
    assets->textures.menu_splash_texture = NULL;
  }
  if (assets->font.font_atlas) {
    br_texture_destroy(assets->font.font_atlas);
    assets->font.font_atlas = NULL;
  }
}

bool assets_load(Assets *assets) {
  assert(assets);
  BR_LOG_DEBUG("Loading assets");

  assets->textures.player_texture =
      br_texture_create("assets/textures/player.png");
  if (!assets->textures.player_texture) {
    BR_LOG_ERROR("Failed to load player texture");
    goto error;
  }
  BR_LOG_TRACE("Loaded player texture");

  // Each row of the sprite sheet is one animation.
  BrVec2 frame_size = {PLAYER_FRAME_SIZE, PLAYER_FRAME_SIZE};
  assets->animations.player_idle = (BrAnimation){
      .first_frame = {.texture = assets->textures.player_texture,
                      .position = {0, 0},
                      .size = frame_size},
      .frame_count = PLAYER_IDLE_FRAMES,
      .frame_time = PLAYER_IDLE_FRAME_TIME,
      .on_end = BR_ANIMATION_END_LOOP};
  assets->animations.player_run = (BrAnimation){
      .first_frame = {.texture = assets->textures.player_texture,
                      .position = {0, PLAYER_FRAME_SIZE},
                      .size = frame_size},
      .frame_count = PLAYER_RUN_FRAMES,
      .frame_time = PLAYER_RUN_FRAME_TIME,
      .on_end = BR_ANIMATION_END_LOOP};
  assets->animations.player_jump = (BrAnimation){
      .first_frame = {.texture = assets->textures.player_texture,
                      .position = {0, 3 * PLAYER_FRAME_SIZE},
                      .size = frame_size},
      .frame_count = PLAYER_JUMP_FRAMES,
      .frame_time = PLAYER_JUMP_FRAME_TIME,
      .on_end = BR_ANIMATION_END_HOLD};
  assets->animations.player_fall = (BrAnimation){
      .first_frame = {.texture = assets->textures.player_texture,
                      .position = {0, 4 * PLAYER_FRAME_SIZE},
                      .size = frame_size},
      .frame_count = PLAYER_FALL_FRAMES,
      .frame_time = PLAYER_FALL_FRAME_TIME,
      .on_end = BR_ANIMATION_END_HOLD};
  BR_LOG_TRACE("Set up player animations");

  assets->textures.ground_texture =
      br_texture_create("assets/textures/ground.png");
  if (!assets->textures.ground_texture) {
    BR_LOG_ERROR("Failed to load ground texture");
    goto error;
  }
  BR_LOG_TRACE("Loaded ground texture");

  assets->textures.lava_texture = br_texture_create("assets/textures/lava.png");
  if (!assets->textures.lava_texture) {
    BR_LOG_ERROR("Failed to load lava texture");
    goto error;
  }
  BR_LOG_TRACE("Loaded lava texture");

  assets->tile_types[0] = (BrTileType){.symbol = '#',
                                       .texture =
                                           assets->textures.ground_texture,
                                       .sheet = BR_TILE_SHEET_EDGES,
                                       .collision_layer = LAYER_TERRAIN};
  assets->tile_types[1] = (BrTileType){.symbol = 'x',
                                       .texture = assets->textures.lava_texture,
                                       .sheet = BR_TILE_SHEET_SURFACE,
                                       .frame_time = LAVA_FRAME_TIME,
                                       .collision_layer = LAYER_DEATHZONE};

  assets->textures.airstrafe_texture =
      br_texture_create("assets/textures/placeholder_airstrafe.png");
  if (!assets->textures.airstrafe_texture) {
    BR_LOG_ERROR("Failed to load airstrafe texture");
    goto error;
  }
  BR_LOG_TRACE("Loaded airstrafe texture");

  for (int i = 0; i < CAVE_LAYER_COUNT; i++) {
    assets->textures.cave_textures[i] =
        br_texture_create(CAVE_TEXTURE_PATHS[i]);
    if (!assets->textures.cave_textures[i]) {
      BR_LOG_ERROR("Failed to load cave texture %d", i);
      goto error;
    }
  }
  BR_LOG_TRACE("Loaded cave textures");

  assets->textures.menu_background_texture =
      br_texture_create("assets/textures/menu_background.png");
  if (!assets->textures.menu_background_texture) {
    BR_LOG_ERROR("Failed to load menu background texture");
    goto error;
  }
  BR_LOG_TRACE("Loaded menu background texture");

  assets->textures.menu_splash_texture =
      br_texture_create("assets/textures/menu_splash.png");
  if (!assets->textures.menu_splash_texture) {
    BR_LOG_ERROR("Failed to load menu splash texture");
    goto error;
  }
  BR_LOG_TRACE("Loaded menu splash texture");

  BrTexture *font_atlas = br_texture_create("assets/fonts/font_atlas.png");
  if (!font_atlas) {
    BR_LOG_ERROR("Failed to load font atlas");
    goto error;
  }

  // Stores the atlas even on failure, so assets_destroy still frees it.
  if (!br_font_init(&assets->font, font_atlas, (BrVec2){8, 8}, (BrVec2){2, 2},
                    "ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789")) {
    BR_LOG_ERROR("Failed to set up font");
    goto error;
  }
  BR_LOG_TRACE("Loaded font");

  return true;

error:
  assets_destroy(assets);
  return false;
}
