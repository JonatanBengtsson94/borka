#include "pch.h"

#include "borka_log.h"
#include "render/software/br_software_output.h"
#include "window/br_window.h"
#include <emscripten/emscripten.h>

struct BrSoftwareOutput {
  BrVec2 size;
  uint8_t *rgba;
};

EM_JS(bool, canvas_has_context, (void), {
  return Module["canvas"].getContext("2d", {alpha : false}) !== null;
});

// The view is made anew each time, since the old one stops working whenever
// the program's memory grows.
EM_JS(void, canvas_put, (const uint8_t *rgba, int width, int height), {
  const bytes = new Uint8ClampedArray(HEAPU8.buffer, rgba, width * height * 4);
  const image = new ImageData(bytes, width, height);
  Module["canvas"].getContext("2d").putImageData(image, 0, 0);
});

BrSoftwareOutput *br_software_output_create(BrWindow *window) {
  assert(window);

  if (!canvas_has_context()) {
    BR_LOG_ERROR("The canvas does not support 2D drawing");
    return NULL;
  }

  BrSoftwareOutput *output = calloc(1, sizeof(BrSoftwareOutput));
  if (!output) {
    BR_LOG_ERROR("Failed to allocate canvas output");
    return NULL;
  }

  output->size = br_window_get_size(window);
  output->rgba = malloc(output->size.x * output->size.y * 4);
  if (!output->rgba) {
    BR_LOG_ERROR("Failed to allocate canvas pixels");
    br_software_output_destroy(output);
    return NULL;
  }

  BR_LOG_DEBUG("Canvas output created: %dx%d", output->size.x,
               output->size.y);
  return output;
}

void br_software_output_destroy(BrSoftwareOutput *output) {
  if (!output)
    return;
  free(output->rgba);
  free(output);
  BR_LOG_DEBUG("Canvas output destroyed");
}

// The canvas always has the game's size, and the page scales it.
void br_software_output_resize(BrSoftwareOutput *output, BrVec2 size) {
  assert(output);
  (void)output;
  (void)size;
}

void br_software_output_present(BrSoftwareOutput *output, const int *pixels,
                                BrVec2 size) {
  assert(output);
  assert(pixels);
  assert(size.x == output->size.x && size.y == output->size.y);

  for (int i = 0; i < size.x * size.y; i++) {
    uint32_t color = pixels[i];
    output->rgba[i * 4] = (color >> 16) & 0xFF;
    output->rgba[i * 4 + 1] = (color >> 8) & 0xFF;
    output->rgba[i * 4 + 2] = color & 0xFF;
    output->rgba[i * 4 + 3] = 0xFF;
  }

  canvas_put(output->rgba, size.x, size.y);
}
