#include "components/components.h"
#include "entities.h"
#include "render_layer.h"

static bool create_menu_entity(BrRegistry *registry, const char *name,
                               BrVec2 position, BrRenderable ren) {
  BrPosition pos = {position.x, position.y};
  BrEntity entity = br_entity_create(registry);
  if (entity == BR_INVALID_ENTITY) {
    BR_LOG_ERROR("Failed to create main menu %s entity", name);
    return false;
  }

  if (!br_component_add(registry, entity, BR_COMPONENT_POSITION, &pos)) {
    BR_LOG_ERROR("Failed to add position component to main menu %s", name);
    goto error;
  }
  if (!br_component_add(registry, entity, BR_COMPONENT_RENDERABLE, &ren)) {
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

bool menu_splash_create(Game *game, BrVec2 position) {
  assert(game);
  BrTexture *splash = game->assets.textures.menu_splash_texture;
  assert(splash);

  return create_menu_entity(game->app->registry, "splash", position,
                            (BrRenderable){.type = BR_RENDERABLE_TEXTURE,
                                           .layer = RENDER_LAYER_WORLD,
                                           .texture.texture = splash});
}

bool menu_prompt_create(Game *game, BrVec2 position) {
  assert(game);
  const BrFont *font = &game->assets.font;
  assert(font->font_atlas);

  return create_menu_entity(
      game->app->registry, "prompt", position,
      (BrRenderable){.type = BR_RENDERABLE_TEXT,
                     .layer = RENDER_LAYER_UI,
                     .screen_space = true,
                     .text = {.font = font, .text = "PRESS ANY KEY TO START"}});
}
