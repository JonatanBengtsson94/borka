#ifndef BORKA_APP_H
#define BORKA_APP_H

#include "borka_console.h"
#include "borka_ecs.h"
#include "borka_event.h"
#include "borka_physics.h"
#include "borka_render.h"
#include "borka_scene.h"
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
  BrSceneManager *scene_manager; /**< Switches between scenes. */
  BrPhysics *physics;   /**< Moves entities and finds out what they hit. */
  bool should_shutdown; /**< Boolean indicating wether the app should shutdown.
                         */
  bool paused;          /**< Set by the game to stop the engine from moving and
                           animating things. Everything is still drawn, and the
                           game still has to skip its own updates. */
  double delta_time;    /**< Seconds since the last frame, but at most 0.05, so
                           a slow frame slows the game down instead of moving
                           things too far at once. Set by br_app_update(). */
  double frame_start;   /**< When this frame began. Only for the engine. */
} BrApp;

/**
 * @brief Creates a new BrApp instance.
 *
 * This function initializes the application logger, creates a window, sets
 * up a renderer associated with that window and creates the registry for the
 * ECS, the console, the scene manager and the physics. The components in
 * borka_component.h are registered.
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
 * This function cleans up the renderer, window, scene manager, console and
 * logger subsystems and frees the memory used by the BrApp structure itself.
 *
 * @param The BrApp instance to destroy. Passing NULL is safe and does nothing.
 */
void br_app_destroy(BrApp *app);

/**
 * @brief Starts a new frame.
 *
 * Moves the animations forward and draws what the game has just updated: the
 * tiles of the scene and every entity with a BrRenderable and a BrPosition,
 * seen through the camera. Then waits if the frame was short, to limit the
 * frame rate, sets delta_time and runs what has been typed in the console.
 * Last, it moves entities and finds out what they hit, see borka_physics.h. The
 * main loop of a game is:
 *
 * @code
 * while (br_app_update(app)) {
 *   BrEvent event;
 *   while (br_app_poll_event(app, &event))
 *     game_handle_event(&game, event);
 *
 *   game_update(&game, app->delta_time);
 * }
 * @endcode
 *
 * Typing "quit" in the console ends the loop right away, without a
 * BR_EVENT_WINDOW_CLOSE that the game could use to keep running.
 *
 * @param app App to update. Must not be NULL.
 * @return true if the game should go on, false if it should shut down.
 */
bool br_app_update(BrApp *app);

/**
 * @brief Retrieves the next event for the game.
 *
 * What every game needs is done before the game gets the event: closing the
 * window sets should_shutdown, resizing it resizes the renderer, and a loaded
 * scene is switched to. The game can ignore the events it has no use for.
 *
 * To keep running when the window is closed, for example to ask about unsaved
 * changes, set should_shutdown back to false:
 *
 * @code
 * case BR_EVENT_WINDOW_CLOSE:
 *   if (game->has_unsaved_changes)
 *     app->should_shutdown = false;
 *   break;
 * @endcode
 *
 * @param app App to get events from. Must not be NULL.
 * @param out_event Set to the event. Must not be NULL.
 * @return true if there was an event, false when there are no more this frame.
 *
 * @note Can destroy every entity, so it must not be called while a system goes
 * through its query.
 */
bool br_app_poll_event(BrApp *app, BrEvent *out_event);

#endif // BORKA_APP_H
