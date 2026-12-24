#include "components/components.h"
#include "entities.h"
#include "render_layer.h"

bool text_create(GameState *game, char *text, BrVec2 center) {
  assert(game);
  assert(text);
  BrRegistry *registry = game->app->registry;

  BrEntity txt = br_entity_create(registry);
  if (txt == BR_INVALID_ENTITY)
    return false;

  BrPosition pos = {center.x - br_font_text_width(&game->font, text) / 2,
                    center.y};
  BrRenderable ren = {.type = BR_RENDERABLE_TEXT,
                      .layer = RENDER_LAYER_UI,
                      .screen_space = true,
                      .text = {.font = &game->font, .text = text}};
  br_component_add(registry, txt, BR_COMPONENT_POSITION, &pos);
  br_component_add(registry, txt, BR_COMPONENT_RENDERABLE, &ren);
  return true;
}
