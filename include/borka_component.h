#ifndef BORKA_COMPONENT_H
#define BORKA_COMPONENT_H

#include "borka_ecs.h"
#include "borka_font.h"
#include "borka_math.h"
#include "borka_texture.h"
#include <stdbool.h>
#include <stdint.h>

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
 * @brief How fast an entity moves, in pixels per second.
 *
 * Every entity that also has a BrPosition is moved by br_app_update(), before
 * the game's own update. See borka_physics.h.
 */
typedef struct {
  float vx; /**< Positive is right. */
  float vy; /**< Positive is down. */
} BrVelocity;

/**
 * @brief Sides of a BrCollider, as bits that can be combined.
 */
typedef enum {
  BR_SIDE_LEFT = 1 << 0,
  BR_SIDE_RIGHT = 1 << 1,
  BR_SIDE_TOP = 1 << 2,
  BR_SIDE_BOTTOM = 1 << 3,
} BrSide;

/**
 * @brief The space an entity takes up, and what it collides with.
 *
 * The space starts at the entity's BrPosition. What an entity collides with is
 * decided by layers, which are bits that the game gives a meaning:
 *
 * @code
 * enum { LAYER_PLAYER = 1 << 0, LAYER_COIN = 1 << 1, LAYER_GROUND = 1 << 2 };
 *
 * BrCollider player = {.size = {16, 32},
 *                      .layer = LAYER_PLAYER,
 *                      .mask = LAYER_COIN,
 *                      .solid_mask = LAYER_GROUND};
 * @endcode
 *
 * Tiles have a layer too, see BrTileType. The masks only matter to the entity
 * that has them. If both should know about a hit, both need the other's layer
 * in their mask.
 */
typedef struct {
  BrVec2 size;        /**< Width and height in pixels. */
  uint8_t layer;      /**< The layer it is on. */
  uint8_t mask;       /**< Layers it gets a BrHit for. */
  uint8_t solid_mask; /**< Layers it can't move into. It is pushed out, and its
                         BrVelocity in that direction is set to 0. */
  uint8_t touching;   /**< The BrSide bits that something solid pushed on this
                         frame. Only set while the entity moves into it, which
                         gravity does with the ground. Set by the engine. */
} BrCollider;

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
  float depth; /**< How far behind the world it is, for backgrounds. 0 moves
                  with the world, 0.5 moves half as much, and 1 is so far away
                  that it stands still. Less than 0 is in front of the world,
                  and moves more. Its position is where it is while the camera
                  is at (0, 0). Not used in screen space. */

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
 * @brief What an animation does after its last frame.
 */
typedef enum {
  BR_ANIMATION_END_LOOP,    /**< Starts over from the first frame. */
  BR_ANIMATION_END_HOLD,    /**< Stays on the last frame. */
  BR_ANIMATION_END_DESTROY, /**< Destroys the entity, for effects that are only
                               shown once. */
} BrAnimationEnd;

/**
 * @brief A row of equally big frames in a texture.
 *
 * Can be shared by any number of entities.
 */
typedef struct {
  BrTextureRegion first_frame; /**< The other frames follow to the right. Its
                                  texture must not be NULL. */
  int frame_count;             /**< Must be positive. */
  float frame_time;            /**< Seconds per frame. Must be positive. */
  BrAnimationEnd on_end;       /**< What happens after the last frame. */
} BrAnimation;

/**
 * @brief Plays an animation on an entity.
 *
 * Every entity that also has a BrRenderable is animated by br_app_update(),
 * right before it is drawn. The type of the BrRenderable has to be
 * BR_RENDERABLE_TEXTURE_REGION. The engine sets its region, so a game doesn't
 * have to.
 *
 * Set animation to play one from the start when the entity is created, and use
 * br_animator_play() to change it later. An entity that shouldn't be animated
 * yet can rest on the last frame:
 *
 * @code
 * BrAnimator animator = {.animation = &animations->hurt,
 *                        .current_frame = animations->hurt.frame_count - 1,
 *                        .finished = true};
 * @endcode
 */
typedef struct {
  const BrAnimation *animation; /**< Borrowed, and has to outlive the entity.
                                   Must not be NULL. */
  int current_frame;            /**< Counted from 0. */
  float elapsed_time;           /**< Seconds spent on the current frame. */
  bool finished;                /**< Whether the last frame has been shown.
                                   Never set when looping. */
} BrAnimator;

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
/** @brief Type of BrVelocity. */
extern BrComponentTypeId BR_COMPONENT_VELOCITY;
/** @brief Type of BrCollider. */
extern BrComponentTypeId BR_COMPONENT_COLLIDER;
/** @brief Type of BrRenderable. */
extern BrComponentTypeId BR_COMPONENT_RENDERABLE;
/** @brief Type of BrAnimator. */
extern BrComponentTypeId BR_COMPONENT_ANIMATOR;
/** @brief Type of BrCamera. */
extern BrComponentTypeId BR_COMPONENT_CAMERA;

#endif // BORKA_COMPONENT_H
