#include "components/components.h"
#include "entities.h"

BrEntity background_create(BrRegistry *registry, BrTexture *texture) {
  assert(registry);
  assert(texture);

  BrEntity background = br_entity_create(registry);
  if (background == BR_INVALID_ENTITY) {
    BR_LOG_ERROR("Failed to create background entity");
    return BR_INVALID_ENTITY;
  }

  Position pos = {0, 0};
  Renderable ren = {.type = RENDERABLE_TEXTURE,
                    .layer = RENDER_LAYER_BACKGROUND,
                    .texture.texture = texture};

  if (!br_component_add(registry, background, COMPONENT_POSITION, &pos)) {
    BR_LOG_ERROR("Failed to add position component");
    goto error;
  }
  if (!br_component_add(registry, background, COMPONENT_RENDERABLE, &ren)) {
    BR_LOG_ERROR("Failed to add renderable component");
    goto error;
  }

  BR_LOG_DEBUG("Created %dx%d background entity %u", texture->size.x,
               texture->size.y, background);
  return background;

error:
  br_entity_destroy(registry, background);
  return BR_INVALID_ENTITY;
}
