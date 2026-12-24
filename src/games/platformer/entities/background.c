#include "components/components.h"
#include "entities.h"
#include "render_layer.h"

// From back to front.
static const float CAVE_DEPTHS[CAVE_LAYER_COUNT] = {0.8f, 0.6f, 0.4f, 0.2f};

static bool create_layer(Game *game, BrTexture *texture, BrVec2 position,
                         int layer, float depth) {
  BrRegistry *registry = game->app->registry;

  BrEntity background = br_entity_create(registry);
  if (background == BR_INVALID_ENTITY) {
    BR_LOG_ERROR("Failed to create background entity");
    return false;
  }

  BrPosition pos = {position.x, position.y};
  BrRenderable ren = {.type = BR_RENDERABLE_TEXTURE,
                      .layer = layer,
                      .depth = depth,
                      .texture.texture = texture};

  if (!br_component_add(registry, background, BR_COMPONENT_POSITION, &pos)) {
    BR_LOG_ERROR("Failed to add position component");
    goto error;
  }
  if (!br_component_add(registry, background, BR_COMPONENT_RENDERABLE, &ren)) {
    BR_LOG_ERROR("Failed to add renderable component");
    goto error;
  }

  BR_LOG_DEBUG("Created %dx%d background entity %u at (%.1f, %.1f), depth %.1f",
               texture->size.x, texture->size.y, background, pos.x, pos.y,
               depth);
  return true;

error:
  br_entity_destroy(registry, background);
  return false;
}

bool background_create(Game *game, BrTexture *texture, BrVec2 position) {
  assert(game);
  assert(texture);
  return create_layer(game, texture, position, RENDER_LAYER_BACKGROUND, 0);
}

bool cave_background_create(Game *game, BrVec2 position) {
  assert(game);

  for (int i = 0; i < CAVE_LAYER_COUNT; i++) {
    if (!create_layer(game, game->assets.textures.cave_textures[i], position,
                      RENDER_LAYER_BACKGROUND + i, CAVE_DEPTHS[i]))
      return false;
  }
  return true;
}
