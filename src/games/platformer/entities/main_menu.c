#include "components/components.h"
#include "constants.h"
#include "entities.h"

static bool create_menu_entity(BrRegistry *registry, const char *name,
                               Position pos, Renderable ren) {
  BrEntity entity = br_entity_create(registry);
  if (entity == BR_INVALID_ENTITY) {
    BR_LOG_ERROR("Failed to create main menu %s entity", name);
    return false;
  }

  if (!br_component_add(registry, entity, COMPONENT_POSITION, &pos)) {
    BR_LOG_ERROR("Failed to add position component to main menu %s", name);
    goto error;
  }
  if (!br_component_add(registry, entity, COMPONENT_RENDERABLE, &ren)) {
    BR_LOG_ERROR("Failed to add renderable component to main menu %s", name);
    goto error;
  }

  BR_LOG_DEBUG("Created main menu %s entity %u at (%.1f, %.1f)", name, entity,
               pos.x, pos.y);
  return true;

error:
  br_entity_destroy(registry, entity);
  return false;
}

bool main_menu_create(BrRegistry *registry, const Assets *assets) {
  assert(registry);
  assert(assets);

  if (background_create(registry, assets->textures.menu_background_texture) ==
      BR_INVALID_ENTITY) {
    BR_LOG_ERROR("Failed to create main menu background");
    return false;
  }

  BrTexture *splash = assets->textures.menu_splash_texture;
  assert(splash);
  // The rock in the splash runs off the bottom of the screen.
  Position splash_pos = {(GAME_WIDTH - splash->size.x) / 2,
                         GAME_HEIGHT - splash->size.y};
  if (!create_menu_entity(registry, "splash", splash_pos,
                          (Renderable){.type = RENDERABLE_TEXTURE,
                                       .layer = RENDER_LAYER_WORLD,
                                       .texture.texture = splash}))
    return false;

  const BrFont *font = &assets->font;
  assert(font->font_atlas);
  const char *text = "PRESS ANY KEY TO START";
  Position prompt_pos = {(GAME_WIDTH - br_font_text_width(font, text)) / 2,
                         MENU_PROMPT_Y};
  return create_menu_entity(registry, "prompt", prompt_pos,
                            (Renderable){.type = RENDERABLE_TEXT,
                                         .layer = RENDER_LAYER_UI,
                                         .text = {.font = font, .text = text}});
}
