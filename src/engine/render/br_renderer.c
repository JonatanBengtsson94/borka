#include "pch.h"

#include "borka_component.h"
#include "borka_log.h"
#include "br_renderer.h"
#include "system/br_system.h"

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

void br_renderer_draw_entities(BrRenderer *renderer, BrRegistry *registry,
                               BrVec2 world_offset) {
  assert(renderer);
  assert(registry);
  BR_LOG_TRACE("Drawing entities with the world moved by (%d, %d)",
               world_offset.x, world_offset.y);

  BrQuery *query = br_query_begin(registry, BR_SYSTEM_RENDER);
  while (br_query_next(query)) {
    const BrRenderable *r =
        br_query_get_component(query, BR_COMPONENT_RENDERABLE);
    const BrPosition *p = br_query_get_component(query, BR_COMPONENT_POSITION);

    BrVec2 position = br_vec2_add((BrVec2){(int)p->x, (int)p->y}, r->offset);
    if (!r->screen_space) {
      position.x += (int)(world_offset.x * (1 - r->depth));
      position.y += (int)(world_offset.y * (1 - r->depth));
    }

    draw(renderer, r, position);
  }
}
