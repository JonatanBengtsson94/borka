#ifndef BORKA_APP_H
#define BORKA_APP_H

#include "borka_console.h"
#include "borka_ecs.h"
#include "borka_event.h"
#include "borka_render.h"
#include "borka_window.h"

/**
 * @brief Represents an application instance containing a window and a render.
 *
 * The BrApp structure is a high-level container. It is typically created once
 * per application.
 *
 */
typedef struct BrApp {
  BrWindow *window;     /**< The window instance used by the application. */
  BrRenderer *renderer; /**< The renderer responsible for drawing. */
  BrRegistry *
      registry; /**< The central data store for the Enitity Component System. */
  BrConsole *console; /**< Changes registered variables while running. */
  bool should_shutdown; /**< Boolean indicating wether the app should shutdown.
                         */
} BrApp;

/**
 * @brief Creates a new BrApp instance.
 *
 * This function initializes the application logger, creates a window, sets
 * up a renderer associated with that window and creates the registry for the
 * ECS and the console.
 *
 * @param title The title used for the application window and the logfile dir
 * name. Must not be NULL.
 * @param width The width of the application window in pixels. Must be
 * positive.
 * @param height The height of the application window in pixels. Must be
 * positive.
 * @return The newly created BrApp instance, or NULL if a subsystem fails to
 * start.
 *
 * @note Should be destroyed with br_app_destroy() when no longer needed.
 */
BrApp *br_app_create(const char *title, int width, int height);

/**
 * @brief Destroys a BrApp instance and releases all allocated resources.
 *
 * This function cleans up the renderer, window, console and logger subsystems
 * and frees the memory used by the BrApp structure itself.
 *
 * @param The BrApp instance to destroy. Passing NULL is safe and does nothing.
 */
void br_app_destroy(BrApp *app);

/**
 * @brief What a game does each frame, passed to br_app_run().
 */
typedef struct {
  /** Called for each event the engine does not handle itself, which is every
   * event except closing and resizing the window. Must not be NULL. */
  void (*handle_event)(void *data, BrEvent event);
  /** Called once per frame, after its events. delta_time is the time since the
   * last frame in seconds, but never more than 0.05. Must not be NULL. */
  void (*update)(void *data, double delta_time);
  void *data;  /**< Passed to both functions, typically the game's state. */
  int max_fps; /**< Most frames per second to run. Must be above 20. Ignored on
                  the web, where the browser sets the pace. */
} BrAppLoop;

/**
 * @brief Runs the main loop until app->should_shutdown is set.
 *
 * Every frame polls the window for events, runs typed lines in the app's
 * console, and updates the game. Closing the window sets should_shutdown, and
 * resizing it resizes the renderer.
 *
 * On Linux, lines are typed in the terminal the game was started from. On the
 * web, they are passed to borka() in the browser's developer tools, for example
 * borka("help").
 *
 * @param app App to run. Must not be NULL.
 * @param loop What to do each frame. Copied, but its data is only borrowed.
 *
 * @note On the web this never returns, so nothing after it runs. The browser
 * frees everything when the page is closed.
 */
void br_app_run(BrApp *app, BrAppLoop loop);

#endif // BORKA_APP_H
