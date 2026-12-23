#include "components/components.h"
#include "entities.h"

bool background_create(GameState *game, BrVec2 position) {
  assert(game);
  BrRegistry *registry = game->app->registry;

  BrEntity background = br_entity_create(registry);
  if (background == BR_INVALID_ENTITY)
    return false;

  Position pos = {position.x, position.y};
  Renderable ren = {.type = RENDERABLE_TEXTURE,
                    .layer = RENDER_LAYER_BACKGROUND,
                    .texture.texture = game->textures.background};
  br_component_add(registry, background, COMPONENT_POSITION, &pos);
  br_component_add(registry, background, COMPONENT_RENDERABLE, &ren);
  return true;
}
