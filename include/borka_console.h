#ifndef BORKA_CONSOLE_H
#define BORKA_CONSOLE_H

#include <stdbool.h>

/**
 * @brief Opaque console handle.
 *
 * Lets variables be read and changed, and commands be run, by name while the
 * game runs. Created and owned by the BrApp.
 */
typedef struct BrConsole BrConsole;

/**
 * @brief A whole number that can be changed from the console.
 *
 * Set every field except default_value, then pass it to
 * br_console_register_int(). Read value wherever the number is needed.
 */
typedef struct {
  const char *name;        /**< What to call it in the console. Must not
                              contain whitespace or '='. */
  const char *description; /**< What the variable does, including its unit. */
  int value;               /**< The current value. */
  int min;                 /**< Lowest value the console accepts. */
  int max;                 /**< Highest value the console accepts. */
  int default_value;       /**< What a reset restores. Set by
                              br_console_register_int() to the value at that
                              time. */
} BrConsoleInt;

/**
 * @brief Makes a whole number available in the console.
 *
 * @param console Console to register with. Must not be NULL.
 * @param var Variable to register. Must not be NULL, and must outlive the
 * console, which only borrows it. Its name must be unique and not "list",
 * its description must not be NULL, and its value must be within min and max.
 * @return true on success, false if the console has no room for more
 * variables.
 */
bool br_console_register_int(BrConsole *console, BrConsoleInt *var);

/**
 * @brief Function that runs a console command.
 *
 * @param arguments What was typed after the command's name and a space, so
 * "scene list" gives "list". Empty if there was nothing more. Never NULL, and
 * only valid during the call.
 * @param user_data The pointer given to br_console_register_command().
 * @return true on success, false if the command failed. The function should
 * log the reason itself.
 */
typedef bool (*BrConsoleCommandFn)(const char *arguments, void *user_data);

/**
 * @brief Makes a command available in the console.
 *
 * @param console Console to register with. Must not be NULL.
 * @param name What to type to run it. Must not be NULL or empty, contain
 * whitespace, be "help" or "var", or already be registered. Must
 * outlive the console, which only borrows it.
 * @param description What the command does, shown by "help". Must not be NULL,
 * and must outlive the console, which only borrows it.
 * @param function Function that runs the command. Must not be NULL. Called
 * from br_console_execute() and br_console_poll_terminal().
 * @param user_data Passed on to function. May be NULL.
 * @return true on success, false if the console has no room for more
 * commands.
 */
bool br_console_register_command(BrConsole *console, const char *name,
                                 const char *description,
                                 BrConsoleCommandFn function, void *user_data);

/**
 * @brief Runs a single line of console input.
 *
 * The result is logged. Supported lines:
 * - "help" shows the available commands.
 * - "var list" shows every variable.
 * - "var name" shows a variable.
 * - "var name=value" sets a variable.
 * - "var name reset" restores a variable to its default.
 * - "name arguments" runs a registered command.
 *
 * @param console Console to run the line in. Must not be NULL.
 * @param line Line to run. Must not be NULL. An empty line does nothing.
 * @return true on success, false if the line is invalid, in which case no
 * variable is changed, or if a registered command failed.
 */
bool br_console_execute(BrConsole *console, const char *line);

/**
 * @brief Runs lines typed in the terminal the game was started from.
 *
 * Never blocks. Call it once per frame.
 *
 * @param console Console to run the lines in. Must not be NULL.
 *
 * @note Only supported on Linux, does nothing on other platforms.
 */
void br_console_poll_terminal(BrConsole *console);

#endif // BORKA_CONSOLE_H
