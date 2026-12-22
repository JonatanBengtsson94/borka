#ifndef BORKA_APP_H
#define BORKA_APP_H

#include "borka_console.h"
#include "borka_ecs.h"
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
  BrConsole *console; /**< Runs commands and changes variables while
                         running. */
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

#endif // BORKA_APP_H
