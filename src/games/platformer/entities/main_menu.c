#include "components/components.h"
#include "constants.h"
#include "entities.h"

BrEntity main_menu_create(BrRegistry *registry, const Assets *assets) {
  assert(registry);
  assert(assets);

  const BrFont *font = &assets->font;
  assert(font->font_atlas);

  BrEntity prompt = br_entity_create(registry);
  if (prompt == BR_INVALID_ENTITY) {
    BR_LOG_ERROR("Failed to create main menu prompt entity");
    return BR_INVALID_ENTITY;
  }

  const char *text = "PRESS ANY KEY TO START";
  Position pos = {(GAME_WIDTH - br_font_text_width(font, text)) / 2,
                  (GAME_HEIGHT - font->glyph_size.y) / 2};
  Renderable ren = {.type = RENDERABLE_TEXT,
                    .layer = RENDER_LAYER_UI,
                    .text = {.font = font, .text = text}};

  if (!br_component_add(registry, prompt, COMPONENT_POSITION, &pos)) {
    BR_LOG_ERROR("Failed to add position component");
    goto error;
  }
  if (!br_component_add(registry, prompt, COMPONENT_RENDERABLE, &ren)) {
    BR_LOG_ERROR("Failed to add renderable component");
    goto error;
  }

  BR_LOG_DEBUG("Created main menu prompt entity %u at (%.1f, %.1f)", prompt,
               pos.x, pos.y);
  return prompt;

error:
  br_entity_destroy(registry, prompt);
  return BR_INVALID_ENTITY;
}
