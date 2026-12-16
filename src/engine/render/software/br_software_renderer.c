#include "br_software_renderer.h"
#include "borka_log.h"
#include "borka_math.h"
#include "borka_texture.h"
#include <assert.h>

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

void software_clear(int *pixels, BrVec2 canvas_dimensions, int color) {
  assert(pixels);

  for (int i = 0; i < canvas_dimensions.x * canvas_dimensions.y; ++i) {
    pixels[i] = color;
  }
}

void software_draw_rectangle_filled(int *pixels, BrVec2 canvas_dimensions,
                                    BrVec2 position, BrVec2 size, int color) {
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

void software_draw_rectangle_outlined(int *pixels, BrVec2 canvas_dimensions,
                                      BrVec2 position, BrVec2 size, int color) {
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

void software_draw_texture(int *pixels, BrVec2 canvas_dimensions,
                           BrVec2 position, const BrTexture *texture,
                           bool flip_x) {
  assert(pixels && texture && texture->pixels);

  BrVec2 src_pos = {0, 0};
  blit(pixels, canvas_dimensions, position, texture, src_pos, texture->size,
       flip_x);
}

void software_draw_texture_region(int *pixels, BrVec2 canvas_dimensions,
                                  BrVec2 position, BrTextureRegion region,
                                  bool flip_x) {
  assert(pixels && region.texture && region.texture->pixels);
  blit(pixels, canvas_dimensions, position, region.texture, region.position,
       region.size, flip_x);
}
