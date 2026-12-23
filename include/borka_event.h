#ifndef BORKA_EVENT_H
#define BORKA_EVENT_H

#include "borka_scene.h"

/**
 * @brief Describes the type of event.
 */
typedef enum {
  BR_EVENT_WINDOW_CLOSE,  /**< The window has been requested to close. The app
                             shuts down after this frame, unless the game sets
                             should_shutdown in the BrApp back to false. */
  BR_EVENT_WINDOW_RESIZE, /**< The window size has changed. The renderer has
                             already been resized. */
  BR_EVENT_KEY_PRESSED,   /**< A key has been pressed. */
  BR_EVENT_KEY_RELEASED,  /**< A key has been released. */
  BR_EVENT_SCENE_LOADED,  /**< The scene was switched. Every entity is gone, and
                             the game should create those of the new scene. */
} BrEventType;

/**
 * @brief Something that happened in a BrApp, from br_app_poll_event().
 *
 * The union contains event-specific data. Only fields corresponding to the
 * value of @ref type are valid.
 */
typedef struct {
  BrEventType type; /**< The type of event. */

  union {
    /** Data for resize events. */
    struct {
      int width;  /**< The new width of the window in pixels. */
      int height; /**< The new height of the window in pixels. */
    } resize;

    /** Data for key events. */
    int keycode; /**< The key code associated with the event (raw evdev). */

    /** Data for scene events. Valid until the next switch. */
    const BrScene *scene;

  } data;
} BrEvent;

#endif // BORKA_EVENT_H
