#include "components/components.h"
#include "entities.h"
#include "render_layer.h"

bool background_create(GameState *game, BrVec2 position) {
  assert(game);
  BrRegistry *registry = game->app->registry;

  BrEntity background = br_entity_create(registry);
  if (background == BR_INVALID_ENTITY)
    return false;

  BrPosition pos = {position.x, position.y};
  BrRenderable ren = {.type = BR_RENDERABLE_TEXTURE,
                      .layer = RENDER_LAYER_BACKGROUND,
                      // Moving it would show its edges.
                      .screen_space = true,
                      .texture.texture = game->textures.background};
  br_component_add(registry, background, BR_COMPONENT_POSITION, &pos);
  br_component_add(registry, background, BR_COMPONENT_RENDERABLE, &ren);
  return true;
}
