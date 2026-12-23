#include "components/components.h"
#include "constants.h"
#include "systems.h"

static void draw_tile_grid(const TileGrid *grid, int frame, BrVec2 origin,
                           BrRenderer *renderer) {
  for (int y = 0; y < grid->size.y; y++) {
    for (int x = 0; x < grid->size.x; x++) {
      if (!tile_grid_get_type(grid, x, y)->texture)
        continue;

      BrVec2 position = {origin.x + x * TILE_SIZE, origin.y + y * TILE_SIZE};
      br_renderer_draw_texture_region(renderer, RENDER_LAYER_TERRAIN, position,
                                      tile_grid_get_region(grid, x, y, frame),
                                      false);
    }
  }
}

void system_render(BrRegistry *registry, BrRenderer *renderer) {
  assert(registry);
  assert(renderer);

  br_renderer_clear(renderer, 0xFF000000);

  BrQuery *query = br_query_begin(registry, SYSTEM_RENDER_TILEMAP);
  while (br_query_next(query)) {
    Tilemap *t = br_query_get_component(query, COMPONENT_TILEMAP);
    Position *p = br_query_get_component(query, COMPONENT_POSITION);

    assert(t);
    assert(t->grid);
    assert(p);

    draw_tile_grid(t->grid, t->current_frame, (BrVec2){(int)p->x, (int)p->y},
                   renderer);
  }

  query = br_query_begin(registry, SYSTEM_RENDER);
  while (br_query_next(query)) {
    Renderable *r =
        (Renderable *)br_query_get_component(query, COMPONENT_RENDERABLE);
    Position *p = (Position *)br_query_get_component(query, COMPONENT_POSITION);

    assert(r);
    assert(p);
    BrVec2 int_pos = {(int)p->x + r->offset.x, (int)p->y + r->offset.y};

    switch (r->type) {
    case RENDERABLE_TEXTURE:
      br_renderer_draw_texture(renderer, r->layer, int_pos, r->texture.texture,
                               r->flip_x);
      break;

    case RENDERABLE_TEXTURE_REGION:
      br_renderer_draw_texture_region(renderer, r->layer, int_pos,
                                      r->region.region, r->flip_x);
      break;

    case RENDERABLE_TEXT:
      assert(r->text.font && r->text.text);
      br_renderer_draw_text(renderer, r->layer, r->text.font, r->text.text,
                            int_pos);
      break;
    }
  }
  br_renderer_present(renderer);
}
