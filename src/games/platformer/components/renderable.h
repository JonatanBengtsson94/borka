#include "borka.h"

typedef enum {
  RENDERABLE_TEXTURE,
  RENDERABLE_TEXTURE_REGION,
  RENDERABLE_TEXT,
} RenderType;

// Draw order, back to front, passed to the renderer as the draw layer.
typedef enum {
  RENDER_LAYER_BACKGROUND,
  RENDER_LAYER_TERRAIN,
  RENDER_LAYER_WORLD,
  RENDER_LAYER_FOREGROUND,
  RENDER_LAYER_UI,
} RenderLayer;

typedef struct {
  RenderType type;
  RenderLayer layer;
  BrVec2 offset; // Drawn this far from the entity's position.
  bool flip_x;
  union {
    struct {
      BrTexture *texture;
    } texture;

    struct {
      BrTextureRegion region;
    } region;

    struct {
      const BrFont *font;
      const char *text; // Borrowed, so it has to outlive the entity.
    } text;
  };
} Renderable;
