#include "pch.h"

#include "borka_log.h"
#include "render/software/br_software_output.h"
#include "window/platform/wayland/wayland_shm.h"
#include "window/platform/wayland/wayland_window.h"
#include <wayland-client.h>

struct BrSoftwareOutput {
  struct wl_shm *wl_shm;
  struct wl_surface *wl_surface;
  ShmBufferPair *buffers;
  BrVec2 size;
  int front_buffer_index;
  int back_buffer_index;
};

static void scale_render_target(const int *source_pixels, int *target_pixels,
                                BrVec2 source_size, BrVec2 target_size) {
  assert(source_pixels);
  assert(target_pixels);
  assert(source_size.x > 0 && source_size.y > 0);
  assert(target_size.x > 0 && target_size.y > 0);

  int scale_factor_x = target_size.x / source_size.x;
  int scale_factor_y = target_size.y / source_size.y;
  int scale_factor = br_int_min(scale_factor_x, scale_factor_y);

  if (scale_factor < 1) {
    BR_LOG_WARN("Render target is smaller then game dimensions");
    scale_factor = 1;
  }

  int scaled_width = source_size.x * scale_factor;
  int scaled_height = source_size.y * scale_factor;
  int offsetX = (target_size.x - scaled_width) / 2;
  int offsetY = (target_size.y - scaled_height) / 2;

  for (int y_source = 0; y_source < source_size.y; ++y_source) {
    for (int x_source = 0; x_source < source_size.x; ++x_source) {
      int color = source_pixels[y_source * source_size.x + x_source];

      int x_target_start = offsetX + x_source * scale_factor;
      int y_target_start = offsetY + y_source * scale_factor;

      for (int dy = 0; dy < scale_factor; ++dy) {
        int y_target = y_target_start + dy;
        int target_row_start = y_target * target_size.x;

        for (int dx = 0; dx < scale_factor; ++dx) {
          int x_target = x_target_start + dx;
          target_pixels[target_row_start + x_target] = color;
        }
      }
    }
  }
}

BrSoftwareOutput *br_software_output_create(BrWindow *window) {
  assert(window);
  // br_window_create() fails without a surface, so a live window has one.
  assert(window->wl_surface);

  if (!window->wl_shm) {
    BR_LOG_ERROR("shm not available for renderer");
    return NULL;
  }

  BrSoftwareOutput *output = calloc(1, sizeof(BrSoftwareOutput));
  if (!output) {
    BR_LOG_ERROR("Failed to allocate Wayland output");
    return NULL;
  }

  output->wl_shm = window->wl_shm;
  output->wl_surface = window->wl_surface;
  output->size = (BrVec2){window->width, window->height};
  output->front_buffer_index = 0;
  output->back_buffer_index = 1;

  output->buffers = wayland_shm_buffer_pair_create(
      output->wl_shm, output->size.x, output->size.y);
  if (!output->buffers) {
    BR_LOG_ERROR("Failed to create shm buffers");
    br_software_output_destroy(output);
    return NULL;
  }

  BR_LOG_DEBUG("Wayland output created: %dx%d", output->size.x,
               output->size.y);
  return output;
}

void br_software_output_destroy(BrSoftwareOutput *output) {
  if (!output)
    return;
  if (output->buffers)
    wayland_shm_buffer_pair_destroy(output->buffers);
  free(output);
  BR_LOG_DEBUG("Wayland output destroyed");
}

void br_software_output_resize(BrSoftwareOutput *output, BrVec2 size) {
  assert(output);
  assert(size.x > 0 && size.y > 0);

  if (output->buffers && output->size.x == size.x &&
      output->size.y == size.y) {
    return;
  }

  BR_LOG_DEBUG("Renderer resizing: %dx%d -> %dx%d", output->size.x,
               output->size.y, size.x, size.y);

  if (output->buffers) {
    wayland_shm_buffer_pair_destroy(output->buffers);
  }

  output->size = size;
  output->buffers =
      wayland_shm_buffer_pair_create(output->wl_shm, size.x, size.y);

  if (!output->buffers) {
    BR_LOG_ERROR("Failed to recreate buffers during resize");
    return;
  }

  output->front_buffer_index = 0;
  output->back_buffer_index = 1;
}

void br_software_output_present(BrSoftwareOutput *output, const int *pixels,
                                BrVec2 size) {
  assert(output);
  assert(pixels);

  // The last resize failed. The next one tries again.
  if (!output->buffers) {
    BR_LOG_TRACE("No buffers to present to, dropping frame");
    return;
  }

  int back = output->back_buffer_index;

  if (output->buffers->buffer_busy[back]) {
    BR_LOG_TRACE("Back buffer is busy, dropping frame");
    return;
  }

  scale_render_target(pixels, output->buffers->buffer_data[back], size,
                      output->size);

  output->buffers->buffer_busy[back] = true;
  wl_surface_attach(output->wl_surface, output->buffers->wl_buffers[back], 0,
                    0);
  wl_surface_damage_buffer(output->wl_surface, 0, 0, output->size.x,
                           output->size.y);
  wl_surface_commit(output->wl_surface);

  int temp = output->front_buffer_index;
  output->front_buffer_index = output->back_buffer_index;
  output->back_buffer_index = temp;
}
