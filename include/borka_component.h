#ifndef BORKA_COMPONENT_H
#define BORKA_COMPONENT_H

#include "borka_ecs.h"
#include "borka_font.h"
#include "borka_math.h"
#include "borka_texture.h"
#include <stdbool.h>

/**
 * @file
 * @brief Components that most games need.
 *
 * br_app_create() registers them, so a game only has to register its own. They
 * count towards MAX_COMPONENT_TYPES.
 */

/**
 * @brief Where an entity is in the world, in pixels.
 *
 * This is the upper-left corner of the entity. The y axis points down.
 */
typedef struct {
  float x; /**< Pixels from the left. */
  float y; /**< Pixels from the top. */
} BrPosition;

/**
 * @brief Describes what a BrRenderable draws.
 */
typedef enum {
  BR_RENDERABLE_TEXTURE,        /**< A whole texture. */
  BR_RENDERABLE_TEXTURE_REGION, /**< A part of a texture. */
  BR_RENDERABLE_RECTANGLE,      /**< A filled or outlined rectangle. */
  BR_RENDERABLE_TEXT,           /**< A line of text. */
} BrRenderableType;

/**
 * @brief How an entity looks.
 *
 * Every entity that also has a BrPosition is drawn by br_app_update(). Those on
 * the same layer are drawn in no particular order.
 *
 * The union contains type-specific data. Only the field corresponding to the
 * value of type is valid.
 *
 * Textures, fonts and text are borrowed, and have to outlive the entity.
 */
typedef struct {
  BrRenderableType type; /**< What to draw. */
  int layer;             /**< Draw order, lower layers are drawn first. */
  BrVec2 offset;         /**< Drawn this far from the entity's position. */
  bool flip_x;       /**< Mirrored left to right. Only used by the textures. */
  bool screen_space; /**< Whether the position is on the screen instead of in
                        the world, so that the camera doesn't move it. For
                        example for a user interface. */

  union {
    /** Data for BR_RENDERABLE_TEXTURE. */
    struct {
      const BrTexture *texture; /**< Must not be NULL. */
    } texture;

    /** Data for BR_RENDERABLE_TEXTURE_REGION. */
    struct {
      BrTextureRegion region; /**< Its texture must not be NULL. */
    } region;

    /** Data for BR_RENDERABLE_RECTANGLE. */
    struct {
      BrVec2 size; /**< Width and height in pixels. */
      int color;   /**< 32-bit ARGB color value (0xAARRGGBB format). */
      bool filled; /**< Only the outline is drawn if false. */
    } rectangle;

    /** Data for BR_RENDERABLE_TEXT. */
    struct {
      const BrFont *font; /**< Must not be NULL. */
      const char *text;   /**< Must not be NULL. */
    } text;
  };
} BrRenderable;

/**
 * @brief Shows a part of the world on the screen.
 *
 * The entity's BrPosition is the part of the world that is in the upper-left
 * corner of the screen. See borka_camera.h.
 */
typedef struct {
  BrVec2 view_size; /**< How much of the world is shown, in pixels. Normally
                       the size passed to br_app_create(). */
} BrCamera;

/** @brief Type of BrPosition. */
extern BrComponentTypeId BR_COMPONENT_POSITION;
/** @brief Type of BrRenderable. */
extern BrComponentTypeId BR_COMPONENT_RENDERABLE;
/** @brief Type of BrCamera. */
extern BrComponentTypeId BR_COMPONENT_CAMERA;

#endif // BORKA_COMPONENT_H
