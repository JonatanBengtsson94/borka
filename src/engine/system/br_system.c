#include "pch.h"

#include "borka_camera.h"
#include "borka_component.h"
#include "borka_log.h"
#include "br_system.h"

BrSystemId BR_SYSTEM_MOVEMENT = BR_INVALID_SYSTEM_ID;
BrSystemId BR_SYSTEM_COLLISION = BR_INVALID_SYSTEM_ID;
BrSystemId BR_SYSTEM_ANIMATION = BR_INVALID_SYSTEM_ID;
BrSystemId BR_SYSTEM_RENDER = BR_INVALID_SYSTEM_ID;
BrSystemId BR_SYSTEM_CAMERA = BR_INVALID_SYSTEM_ID;

bool br_systems_register(BrRegistry *registry) {
  assert(registry);

  BrComponentTypeId movement_required[] = {BR_COMPONENT_VELOCITY,
                                           BR_COMPONENT_POSITION};
  BrComponentTypeId collision_required[] = {BR_COMPONENT_COLLIDER,
                                            BR_COMPONENT_POSITION};
  BrComponentTypeId animation_required[] = {BR_COMPONENT_ANIMATOR,
                                            BR_COMPONENT_RENDERABLE};
  BrComponentTypeId render_required[] = {BR_COMPONENT_RENDERABLE,
                                         BR_COMPONENT_POSITION};
  BrComponentTypeId camera_required[] = {BR_COMPONENT_CAMERA,
                                         BR_COMPONENT_POSITION};

  BR_SYSTEM_MOVEMENT = br_system_register(registry, BR_COMPONENT_VELOCITY,
                                          movement_required, 2);
  BR_SYSTEM_COLLISION = br_system_register(registry, BR_COMPONENT_COLLIDER,
                                           collision_required, 2);
  BR_SYSTEM_ANIMATION = br_system_register(registry, BR_COMPONENT_ANIMATOR,
                                           animation_required, 2);
  BR_SYSTEM_RENDER =
      br_system_register(registry, BR_COMPONENT_RENDERABLE, render_required, 2);
  BR_SYSTEM_CAMERA =
      br_system_register(registry, BR_COMPONENT_CAMERA, camera_required, 2);

  BrSystemId ids[] = {BR_SYSTEM_MOVEMENT, BR_SYSTEM_COLLISION,
                      BR_SYSTEM_ANIMATION, BR_SYSTEM_RENDER,
                      BR_SYSTEM_CAMERA};
  size_t length = sizeof(ids) / sizeof(ids[0]);
  for (size_t i = 0; i < length; i++) {
    if (ids[i] == BR_INVALID_SYSTEM_ID) {
      BR_LOG_ERROR("Failed to register the engine's systems");
      return false;
    }
  }

  BR_LOG_DEBUG("Registered the engine's systems");
  return true;
}

static void draw(BrRenderer *renderer, const BrRenderable *renderable,
                 BrVec2 position) {
  int layer = renderable->layer;

  switch (renderable->type) {
  case BR_RENDERABLE_TEXTURE:
    br_renderer_draw_texture(renderer, layer, position,
                             renderable->texture.texture, renderable->flip_x);
    break;

  case BR_RENDERABLE_TEXTURE_REGION:
    br_renderer_draw_texture_region(renderer, layer, position,
                                    renderable->region.region,
                                    renderable->flip_x);
    break;

  case BR_RENDERABLE_RECTANGLE:
    if (renderable->rectangle.filled)
      br_renderer_draw_rectangle_filled(renderer, layer, position,
                                        renderable->rectangle.size,
                                        renderable->rectangle.color);
    else
      br_renderer_draw_rectangle_outlined(renderer, layer, position,
                                          renderable->rectangle.size,
                                          renderable->rectangle.color);
    break;

  case BR_RENDERABLE_TEXT:
    assert(renderable->text.font && renderable->text.text);
    br_renderer_draw_text(renderer, layer, renderable->text.font,
                          renderable->text.text, position);
    break;
  }
}

void br_system_render(BrRegistry *registry, BrRenderer *renderer) {
  assert(registry);
  assert(renderer);

  BrVec2 world_offset = br_camera_get_offset(registry);
  BR_LOG_TRACE("Drawing entities with the world moved by (%d, %d)",
               world_offset.x, world_offset.y);

  BrQuery *query = br_query_begin(registry, BR_SYSTEM_RENDER);
  while (br_query_next(query)) {
    const BrRenderable *r =
        br_query_get_component(query, BR_COMPONENT_RENDERABLE);
    const BrPosition *p = br_query_get_component(query, BR_COMPONENT_POSITION);

    BrVec2 position = br_vec2_add((BrVec2){(int)p->x, (int)p->y}, r->offset);
    if (!r->screen_space)
      position = br_vec2_add(position, world_offset);

    draw(renderer, r, position);
  }
}
