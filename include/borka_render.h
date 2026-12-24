#ifndef BORKA_RENDER_H
#define BORKA_RENDER_H

#include "borka_font.h"
#include "borka_math.h"
#include "borka_texture.h"
#include <stdbool.h>

/**
 * @brief Opaque renderer handle.
 *
 * Draw calls are not drawn straight away. They are recorded with a layer and
 * drawn when br_renderer_present() is called: lower layers first, and draws
 * in the same layer in the order they were made. The order of the calls
 * themselves therefore does not matter across layers.
 *
 * Games with a BrApp rarely need this, since br_app_update() draws everything
 * with a BrRenderable. They can still draw during their update, but must leave
 * br_renderer_present() to br_app_update(). Positions are on the screen, so use
 * br_camera_get_offset() to draw in the world.
 *
 * Each layer can be given an offset with br_renderer_set_layer_offset().
 *
 * Textures passed to draw calls, including a font's atlas, are only read at
 * present, so they must stay alive until then. Text and fonts themselves are
 * only read during the call, so the text may be a temporary.
 */
typedef struct BrRenderer BrRenderer;

/**
 * @brief Starts a new frame, cleared to the specified color.
 *
 * Discards anything drawn since the last present, and clears the frame to the
 * color before any draws are made at present.
 *
 * @param renderer The renderer to clear. Must not be NULL.
 * @param color 32-bit ARGB color value (0xAARRGGBB format).
 */
void br_renderer_clear(BrRenderer *renderer, int color);

/**
 * @brief Offsets every draw on a layer.
 *
 * The offset is added to the position of each draw on the layer when the
 * frame is presented, so it applies to the whole layer however the draws
 * were ordered. It stays in effect across frames until it is changed; set it
 * to {0, 0} to stop offsetting the layer. It is added on top of what the camera
 * does. For parallax, set the depth of a BrRenderable instead.
 *
 * @param renderer Renderer to offset a layer of. Must not be NULL.
 * @param layer Layer to offset.
 * @param offset Pixels to move the layer by.
 *
 * @note Up to 16 distinct layers can have an offset. Offsetting another layer
 * beyond that logs a warning and is ignored.
 */
void br_renderer_set_layer_offset(BrRenderer *renderer, int layer,
                                  BrVec2 offset);

/**
 * @brief Draws a filled rectangle.
 *
 * @param renderer Renderer to draw with. Must not be NULL.
 * @param layer Draw order, lower layers are drawn first.
 * @param position Position of upper-left corner of the rectangle.
 * @param size Size of the rectangle in pixels.
 * @param color Fill color in 32-bit ARGB format (0xAARRGGBB).
 *
 * @note Only supports axis-aligned rectangles.
 * @note Nothing is drawn until br_renderer_present() is called.
 */
void br_renderer_draw_rectangle_filled(BrRenderer *renderer, int layer,
                                       BrVec2 position, BrVec2 size,
                                       int color);

/**
 * @brief Draws a rectangle outline.
 *
 * @param renderer Renderer to draw with. Must not be NULL.
 * @param layer Draw order, lower layers are drawn first.
 * @param position Position of upper-left corner of the rectangle.
 * @param size Size of the rectangle in pixels.
 * @param color Fill color in 32-bit ARGB format (0xAARRGGBB).
 *
 * @note Only supports axis-aligned rectangles.
 * @note Nothing is drawn until br_renderer_present() is called.
 */
void br_renderer_draw_rectangle_outlined(BrRenderer *renderer, int layer,
                                         BrVec2 position, BrVec2 size,
                                         int color);

/**
 * @brief Draws a texture at the specified position.
 *
 * @param renderer Renderer to draw with. Must not be NULL.
 * @param layer Draw order, lower layers are drawn first.
 * @param position Position of upper-left corner of the texture.
 * @param texture Texture to draw. Must not be NULL, and must stay alive until
 * br_renderer_present() is called.
 * @param flip_x Whether to draw it mirrored left to right. The position is
 * still the upper-left corner.
 *
 * @note Nothing is drawn until br_renderer_present() is called.
 */
void br_renderer_draw_texture(BrRenderer *renderer, int layer, BrVec2 position,
                              const BrTexture *texture, bool flip_x);

/**
 * @brief Draws a region of a texture at the specified position.
 *
 * @param renderer Renderer to draw with. Must not be NULL.
 * @param layer Draw order, lower layers are drawn first.
 * @param position Position of upper-left corner of the region.
 * @param region Texture region to draw. Its texture must not be NULL, and
 * must stay alive until br_renderer_present() is called.
 * @param flip_x Whether to draw it mirrored left to right. The position is
 * still the upper-left corner.
 *
 * @note Nothing is drawn until br_renderer_present() is called.
 */
void br_renderer_draw_texture_region(BrRenderer *renderer, int layer,
                                     BrVec2 position, BrTextureRegion region,
                                     bool flip_x);

/**
 * @brief Draws a single line of text at the specified position.
 *
 * Each glyph is drawn as a region of the font's atlas. Every character
 * advances by the glyph width plus the horizontal spacing, so
 * br_font_text_width() gives the drawn width. Characters the font has no
 * glyph for are left blank.
 *
 * @param renderer Renderer to draw with. Must not be NULL.
 * @param layer Draw order, lower layers are drawn first.
 * @param font Font to use, set up with br_font_init(). Must not be NULL. Only
 * read during this call, but its atlas must stay alive until
 * br_renderer_present() is called.
 * @param text Text to render. Must not be NULL. Only read during this call.
 * @param position Position of the upper-left corner of the first character.
 *
 * @note Nothing is drawn until br_renderer_present() is called.
 * @note If the queue cannot fit the whole text this frame, none of it is
 * drawn.
 */
void br_renderer_draw_text(BrRenderer *renderer, int layer, const BrFont *font,
                           const char *text, BrVec2 position);

/**
 * @brief Draws everything recorded this frame and presents it to the window.
 *
 * Draws are made layer by layer, then the frame is shown and a new one
 * started. If the window is not ready for a new frame, the frame is dropped.
 *
 * @param renderer Renderer to present. Must not be NULL.
 */
void br_renderer_present(BrRenderer *renderer);

/**
 * @brief Resizes the renderer and recreates its buffers.
 *
 * @param renderer BrRenderer instance to resize. Must not be NULL.
 * @param width New width in pixels. Must be positive.
 * @param height New height in pixels. Must be positive.
 */
void br_renderer_resize(BrRenderer *renderer, int width, int height);

#endif // BORKA_RENDER_H
