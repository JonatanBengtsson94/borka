#include "pch.h"

#include "borka_log.h"
#include "borka_math.h"
#include "borka_texture.h"
#include "br_software_output.h"
#include "render/br_render_queue.h"
#include "render/br_renderer.h"
#include "window/br_window.h"

struct BrRenderer {
  BrRenderQueue *queue;
  BrSoftwareOutput *output;
  int *game_pixels;
  // Stays the same when the window is resized, frames are scaled up instead.
  BrVec2 game_dimensions;
};

// --- DRAWING PIXELS ---

static void blit(int *pixels, BrVec2 canvas_dim, BrVec2 dst_pos,
                 const BrTexture *src, BrVec2 src_rect_pos,
                 BrVec2 src_rect_size, bool flip_x) {
  int tex_stride = src->size.x;

  int startX = br_int_clamp(-dst_pos.x, 0, src_rect_size.x);
  int startY = br_int_clamp(-dst_pos.y, 0, src_rect_size.y);
  int endX = br_int_clamp(canvas_dim.x - dst_pos.x, 0, src_rect_size.x);
  int endY = br_int_clamp(canvas_dim.y - dst_pos.y, 0, src_rect_size.y);

  for (int y = startY; y < endY; ++y) {
    int screenY = dst_pos.y + y;
    int dst_offset = screenY * canvas_dim.x + dst_pos.x;
    int src_offset = (src_rect_pos.y + y) * tex_stride + src_rect_pos.x;

    for (int x = startX; x < endX; ++x) {
      int src_x = x;
      if (flip_x)
        src_x = src_rect_size.x - 1 - x;
      int color = src->pixels[src_offset + src_x];
      if (((color >> 24) & 0xFF) == 0)
        continue;

      pixels[dst_offset + x] = color;
    }
  }
}

static void software_clear(int *pixels, BrVec2 canvas_dimensions, int color) {
  assert(pixels);

  for (int i = 0; i < canvas_dimensions.x * canvas_dimensions.y; ++i) {
    pixels[i] = color;
  }
}

static void software_draw_rectangle_filled(int *pixels,
                                           BrVec2 canvas_dimensions,
                                           BrVec2 position, BrVec2 size,
                                           int color) {
  assert(pixels);

  int minX = br_int_clamp(position.x, 0, canvas_dimensions.x - 1);
  int maxX = br_int_clamp(position.x + size.x, 0, canvas_dimensions.x - 1);
  int minY = br_int_clamp(position.y, 0, canvas_dimensions.y - 1);
  int maxY = br_int_clamp(position.y + size.y, 0, canvas_dimensions.y - 1);

  for (int y = minY; y <= maxY; ++y) {
    int rowOffset = y * canvas_dimensions.x;
    for (int x = minX; x <= maxX; ++x) {
      pixels[rowOffset + x] = color;
    }
  }
}

static void software_draw_rectangle_outlined(int *pixels,
                                             BrVec2 canvas_dimensions,
                                             BrVec2 position, BrVec2 size,
                                             int color) {
  assert(pixels);

  int minX = br_int_clamp(position.x, 0, canvas_dimensions.x - 1);
  int maxX = br_int_clamp(position.x + size.x, 0, canvas_dimensions.x - 1);
  int minY = br_int_clamp(position.y, 0, canvas_dimensions.y - 1);
  int maxY = br_int_clamp(position.y + size.y, 0, canvas_dimensions.y - 1);

  for (int x = minX; x <= maxX; ++x) {
    pixels[minY * canvas_dimensions.x + x] = color;
    pixels[maxY * canvas_dimensions.x + x] = color;
  }

  for (int y = minY; y <= maxY; ++y) {
    pixels[y * canvas_dimensions.x + minX] = color;
    pixels[y * canvas_dimensions.x + maxX] = color;
  }
}

static void software_draw_texture(int *pixels, BrVec2 canvas_dimensions,
                                  BrVec2 position, const BrTexture *texture,
                                  bool flip_x) {
  assert(pixels && texture && texture->pixels);

  BrVec2 src_pos = {0, 0};
  blit(pixels, canvas_dimensions, position, texture, src_pos, texture->size,
       flip_x);
}

static void software_draw_texture_region(int *pixels, BrVec2 canvas_dimensions,
                                         BrVec2 position,
                                         BrTextureRegion region, bool flip_x) {
  assert(pixels && region.texture && region.texture->pixels);
  blit(pixels, canvas_dimensions, position, region.texture, region.position,
       region.size, flip_x);
}

// --- INTERNAL HELPERS ---

static bool on_screen(const struct BrRenderer *renderer, int maxX, int minX,
                      int maxY, int minY) {
  assert(renderer);
  assert(renderer->game_pixels);

  if (minX > renderer->game_dimensions.x || maxX < 0 ||
      minY > renderer->game_dimensions.y || maxY < 0)
    return false;

  return true;
}

static void execute(struct BrRenderer *renderer, const BrDrawCommand *c,
                    BrVec2 layer_offset) {
  int *pixels = renderer->game_pixels;
  BrVec2 dims = renderer->game_dimensions;
  BrVec2 pos = {c->position.x + layer_offset.x, c->position.y + layer_offset.y};

  switch (c->type) {
  case BR_DRAW_RECTANGLE_FILLED:
    if (on_screen(renderer, pos.x + c->rectangle.size.x, pos.x,
                  pos.y + c->rectangle.size.y, pos.y))
      software_draw_rectangle_filled(pixels, dims, pos, c->rectangle.size,
                                     c->rectangle.color);
    break;

  case BR_DRAW_RECTANGLE_OUTLINED:
    if (on_screen(renderer, pos.x + c->rectangle.size.x, pos.x,
                  pos.y + c->rectangle.size.y, pos.y))
      software_draw_rectangle_outlined(pixels, dims, pos, c->rectangle.size,
                                       c->rectangle.color);
    break;

  case BR_DRAW_TEXTURE:
    if (on_screen(renderer, pos.x + c->texture->size.x, pos.x,
                  pos.y + c->texture->size.y, pos.y))
      software_draw_texture(pixels, dims, pos, c->texture, c->flip_x);
    break;

  case BR_DRAW_TEXTURE_REGION:
    if (on_screen(renderer, pos.x + c->region.size.x, pos.x,
                  pos.y + c->region.size.y, pos.y))
      software_draw_texture_region(pixels, dims, pos, c->region, c->flip_x);
    break;
  }
}

// --- PUBLIC API ---

void br_renderer_destroy(struct BrRenderer *renderer) {
  BR_LOG_INFO("Software renderer destroyed");
  if (!renderer) {
    return;
  }
  br_software_output_destroy(renderer->output);
  free(renderer->game_pixels);
  free(renderer->queue);
  free(renderer);
}

struct BrRenderer *br_renderer_create(struct BrWindow *window) {
  assert(window);

  struct BrRenderer *renderer = calloc(1, sizeof(struct BrRenderer));
  if (!renderer) {
    BR_LOG_ERROR("Failed to allocate renderer");
    return NULL;
  }

  renderer->game_dimensions = br_window_get_size(window);

  renderer->game_pixels = calloc(
      renderer->game_dimensions.x * renderer->game_dimensions.y, sizeof(int));
  if (!renderer->game_pixels) {
    BR_LOG_ERROR("Failed to allocate game pixel buffer");
    goto error;
  }

  renderer->queue = calloc(1, sizeof(BrRenderQueue));
  if (!renderer->queue) {
    BR_LOG_ERROR("Failed to allocate render queue");
    goto error;
  }
  BR_LOG_DEBUG("Render queue created: %d commands", BR_RENDER_QUEUE_CAPACITY);

  renderer->output = br_software_output_create(window);
  if (!renderer->output) {
    BR_LOG_ERROR("Failed to create output for renderer");
    goto error;
  }

  BR_LOG_INFO("Software renderer created");
  return renderer;

error:
  br_renderer_destroy(renderer);
  return NULL;
}

void br_renderer_clear(struct BrRenderer *renderer, int color) {
  assert(renderer);

  br_render_queue_reset(renderer->queue);
  renderer->queue->clear_color = color;
  renderer->queue->clear_requested = true;
}

void br_renderer_set_layer_offset(struct BrRenderer *renderer, int layer,
                                  BrVec2 offset) {
  assert(renderer);
  br_render_queue_set_layer_offset(renderer->queue, layer, offset);
  BR_LOG_TRACE("Layer %d offset set to (%d, %d)", layer, offset.x, offset.y);
}

void br_renderer_draw_rectangle_filled(struct BrRenderer *renderer, int layer,
                                       BrVec2 position, BrVec2 size,
                                       int color) {
  assert(renderer);

  BrDrawCommand *command = br_render_queue_push(
      renderer->queue, layer, BR_DRAW_RECTANGLE_FILLED, position);
  if (command) {
    command->rectangle.size = size;
    command->rectangle.color = color;
  }
}

void br_renderer_draw_rectangle_outlined(struct BrRenderer *renderer,
                                         int layer, BrVec2 position,
                                         BrVec2 size, int color) {
  assert(renderer);

  BrDrawCommand *command = br_render_queue_push(
      renderer->queue, layer, BR_DRAW_RECTANGLE_OUTLINED, position);
  if (command) {
    command->rectangle.size = size;
    command->rectangle.color = color;
  }
}

void br_renderer_draw_texture(struct BrRenderer *renderer, int layer,
                              BrVec2 position, const BrTexture *texture,
                              bool flip_x) {
  assert(renderer);
  assert(texture);

  BrDrawCommand *command =
      br_render_queue_push(renderer->queue, layer, BR_DRAW_TEXTURE, position);
  if (command) {
    command->texture = texture;
    command->flip_x = flip_x;
  }
}

void br_renderer_draw_texture_region(struct BrRenderer *renderer, int layer,
                                     BrVec2 position, BrTextureRegion region,
                                     bool flip_x) {
  assert(renderer);
  assert(region.texture);

  BrDrawCommand *command = br_render_queue_push(
      renderer->queue, layer, BR_DRAW_TEXTURE_REGION, position);
  if (command) {
    command->region = region;
    command->flip_x = flip_x;
  }
}

void br_renderer_draw_text(struct BrRenderer *renderer, int layer,
                           const BrFont *font, const char *text,
                           BrVec2 position) {
  assert(renderer);
  br_render_queue_push_text(renderer->queue, layer, font, text, position);
}

void br_renderer_present(struct BrRenderer *renderer) {
  assert(renderer);

  BrRenderQueue *queue = renderer->queue;
  br_render_queue_sort(queue);
  BR_LOG_TRACE("Presenting %d draw commands", queue->count);

  if (queue->clear_requested)
    software_clear(renderer->game_pixels, renderer->game_dimensions,
                   queue->clear_color);
  // Commands are sorted by layer, so each layer's offset is looked up once.
  BrVec2 layer_offset = {0, 0};
  for (int i = 0; i < queue->count; i++) {
    const BrDrawCommand *command = &queue->commands[i];
    if (i == 0 || command->layer != queue->commands[i - 1].layer)
      layer_offset = br_render_queue_layer_offset(queue, command->layer);
    execute(renderer, command, layer_offset);
  }
  br_render_queue_reset(queue);

  br_software_output_present(renderer->output, renderer->game_pixels,
                             renderer->game_dimensions);
}

void br_renderer_resize(struct BrRenderer *renderer, int width, int height) {
  assert(renderer);
  assert(width > 0 && height > 0);

  br_software_output_resize(renderer->output, (BrVec2){width, height});
}
