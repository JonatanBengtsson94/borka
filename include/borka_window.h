#ifndef BORKA_WINDOW_H
#define BORKA_WINDOW_H

#include <stdbool.h>

/**
 * @brief Opaque window handle.
 */
typedef struct BrWindow BrWindow;

/**
 * @brief Describes the type of window event.
 */
typedef enum {
  BR_WINDOW_EVENT_CLOSE,        /**< The window has been requested to close. */
  BR_WINDOW_EVENT_RESIZE,       /**< The window size has changed. */
  BR_WINDOW_EVENT_KEY_PRESSED,  /**< A key has been pressed. */
  BR_WINDOW_EVENT_KEY_RELEASED, /**< A key has been released. */
} BrWindowEventType;

/**
 * @brief Something that happened to a window.
 *
 * Games with a BrApp get a BrEvent from br_app_poll_event() instead.
 *
 * The union contains event-specific data. Only fields corresponding to the
 * value of @ref type are valid.
 */
typedef struct {
  BrWindowEventType type; /**< The type of event. */

  union {
    /** Data for resize events. */
    struct {
      int width;  /**< The new width of the window in pixels. */
      int height; /**< The new height of the window in pixels. */
    } resize;

    /** Data for key events. */
    int keycode; /**< The key code associated with the event (raw evdev). */

  } data;
} BrWindowEvent;

/**
 * @brief Polls for window events (non-blocking).
 *
 * This function processess all pending platform events (such as buffer
 * releases, input events, etc.) and returns the next queued window event if
 * available. It should be called once per frame in the main loop.
 *
 * @param window The window to poll events from. Must not be NULL.
 * @param out_event The BrWindowEvent structure to fill with event data. Must
 * not be NULL.
 * @return true if an event was retrieved, false if the queue was empty.
 */
bool br_window_poll_events(BrWindow *window, BrWindowEvent *out_event);

#endif
