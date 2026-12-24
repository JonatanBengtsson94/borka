#ifndef BORKA_CAMERA_H
#define BORKA_CAMERA_H

#include "borka_component.h"
#include "borka_ecs.h"
#include "borka_math.h"

/**
 * @brief Creates an entity with a BrCamera and a BrPosition.
 *
 * It is destroyed when the scene is switched, like every other entity. A scene
 * without a camera shows the world from (0, 0).
 *
 * To make the camera follow something, center on it every frame after it has
 * moved:
 *
 * @code
 * BrEntity camera = br_camera_find(registry);
 * br_camera_center_on(registry, camera, *player_position, player_size);
 * @endcode
 *
 * @param registry Registry to create it in. Must not be NULL.
 * @param position What part of the world is in the upper-left corner of the
 * screen.
 * @param view_size How much of the world is shown, in pixels. Normally the size
 * passed to br_app_create(). Must be positive.
 * @return The camera, or BR_INVALID_ENTITY if it can't be created.
 */
BrEntity br_camera_create(BrRegistry *registry, BrVec2 position,
                          BrVec2 view_size);

/**
 * @brief Returns the camera that the world is seen through.
 *
 * Only one camera is used at a time. If there are more, it is not defined which
 * one this is.
 *
 * @param registry Registry to look in. Must not be NULL.
 * @return The camera, or BR_INVALID_ENTITY if there is none.
 */
BrEntity br_camera_find(BrRegistry *registry);

/**
 * @brief Moves a camera so that something is in the middle of the screen.
 *
 * Moves there right away, and doesn't stop at the edges of a tilemap.
 *
 * @param registry Registry the camera is in. Must not be NULL.
 * @param camera Entity with a BrCamera and a BrPosition.
 * @param position Position of what to center on.
 * @param size Size of what to center on, in pixels. Use {0, 0} for a point.
 */
void br_camera_center_on(BrRegistry *registry, BrEntity camera,
                         BrPosition position, BrVec2 size);

/**
 * @brief Returns how far the camera moves the world on the screen.
 *
 * Entities and tilemaps are already moved by it. Only add it to the position of
 * what the game draws in the world itself, with br_renderer_draw_texture() for
 * example.
 *
 * @param registry Registry to look for the camera in. Must not be NULL.
 * @return Pixels to add, which is where the world's (0, 0) is on the screen.
 * {0, 0} if there is no camera.
 */
BrVec2 br_camera_get_offset(BrRegistry *registry);

#endif // BORKA_CAMERA_H
