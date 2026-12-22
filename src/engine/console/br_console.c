#include "pch.h"

#include "borka_log.h"
#include "br_console.h"
#include "br_terminal.h"
#include <errno.h>

#define MAX_VARS 64
#define MAX_COMMANDS 32
#define MAX_LINE_LENGTH 256

typedef struct {
  const char *name;
  const char *description;
  BrConsoleCommandFn function;
  void *user_data;
} Command;

struct BrConsole {
  BrConsoleInt *vars[MAX_VARS];
  int var_count;
  Command commands[MAX_COMMANDS];
  int command_count;

  // Terminal input can arrive in pieces, so a line is collected here until its
  // newline shows up.
  char line[MAX_LINE_LENGTH];
  size_t line_length;
  bool line_too_long; // Skipping the rest of a line that did not fit.
  bool terminal_closed;
};

static BrConsoleInt *find_var(const BrConsole *console, const char *name) {
  for (int i = 0; i < console->var_count; i++) {
    if (strcmp(console->vars[i]->name, name) == 0)
      return console->vars[i];
  }
  return NULL;
}

static const Command *find_command(const BrConsole *console,
                                   const char *name) {
  for (int i = 0; i < console->command_count; i++) {
    if (strcmp(console->commands[i].name, name) == 0)
      return &console->commands[i];
  }
  return NULL;
}

static void log_var(const BrConsoleInt *var) {
  (void)var; // Info logs are compiled out in release builds.
  BR_LOG_INFO("%s = %d (default %d, min %d, max %d) - %s", var->name,
              var->value, var->default_value, var->min, var->max,
              var->description);
}

static bool set_var(BrConsoleInt *var, const char *text) {
  char *end;
  errno = 0;
  long value = strtol(text, &end, 10);
  if (end == text || *end != '\0') {
    BR_LOG_WARN("Invalid value for %s: \"%s\" is not a whole number",
                var->name, text);
    return false;
  }

  if (errno == ERANGE || value < var->min || value > var->max) {
    BR_LOG_WARN("Invalid value for %s: %s is not between %d and %d", var->name,
                text, var->min, var->max);
    return false;
  }

  BR_LOG_INFO("%s = %ld (was %d)", var->name, value, var->value);
  var->value = value;
  return true;
}

static void reset_var(BrConsoleInt *var) {
  BR_LOG_INFO("%s = %d (was %d)", var->name, var->default_value, var->value);
  var->value = var->default_value;
}

static void execute_help(const BrConsole *console) {
  BR_LOG_INFO("help - Show this list");
  BR_LOG_INFO("var list - Show every variable");
  BR_LOG_INFO("var <name> - Show a variable");
  BR_LOG_INFO("var <name>=<value> - Set a variable");
  BR_LOG_INFO("var <name> reset - Restore a variable to its default");
  for (int i = 0; i < console->command_count; i++)
    BR_LOG_INFO("%s - %s", console->commands[i].name,
                console->commands[i].description);
}

// Modifies arguments, which is everything after "var ".
static bool execute_var(BrConsole *console, char *arguments) {
  if (*arguments == '\0') {
    BR_LOG_WARN("Missing variable name, try \"help\"");
    return false;
  }

  if (strcmp(arguments, "list") == 0) {
    for (int i = 0; i < console->var_count; i++)
      log_var(console->vars[i]);
    return true;
  }

  char *value = strchr(arguments, '=');
  char *action = NULL;
  if (value) {
    *value++ = '\0';
  } else {
    action = strchr(arguments, ' ');
    if (action)
      *action++ = '\0';
  }

  BrConsoleInt *var = find_var(console, arguments);
  if (!var) {
    BR_LOG_WARN("Unknown variable \"%s\", try \"var list\"", arguments);
    return false;
  }

  if (value)
    return set_var(var, value);

  if (!action) {
    log_var(var);
    return true;
  }

  if (strcmp(action, "reset") == 0) {
    reset_var(var);
    return true;
  }

  BR_LOG_WARN("Unknown action \"%s\" for variable %s, try \"help\"", action,
              var->name);
  return false;
}

static void line_finish(BrConsole *console) {
  if (console->line_too_long) {
    BR_LOG_WARN("Console line is longer than %d characters, ignored it",
                MAX_LINE_LENGTH - 1);
  } else {
    console->line[console->line_length] = '\0';
    br_console_execute(console, console->line);
  }
  console->line_length = 0;
  console->line_too_long = false;
}

BrConsole *br_console_create(void) {
  BrConsole *console = calloc(1, sizeof(BrConsole));
  if (!console) {
    BR_LOG_ERROR("Failed to allocate console");
    return NULL;
  }
  BR_LOG_DEBUG("Console created");
  return console;
}

void br_console_destroy(BrConsole *console) {
  if (!console)
    return;
  free(console);
  BR_LOG_DEBUG("Console destroyed");
}

bool br_console_register_int(BrConsole *console, BrConsoleInt *var) {
  assert(console && var && var->name && var->description);
  assert(var->name[0] != '\0' && !strpbrk(var->name, "= \t\r\n"));
  assert(strcmp(var->name, "list") != 0);
  assert(!find_var(console, var->name));
  assert(var->value >= var->min && var->value <= var->max);

  if (console->var_count >= MAX_VARS) {
    BR_LOG_ERROR("Console is full, could not register %s", var->name);
    return false;
  }

  var->default_value = var->value;
  console->vars[console->var_count++] = var;
  BR_LOG_DEBUG("Registered console variable %s = %d", var->name, var->value);
  return true;
}

bool br_console_register_command(BrConsole *console, const char *name,
                                 const char *description,
                                 BrConsoleCommandFn function, void *user_data) {
  assert(console && name && description && function);
  assert(name[0] != '\0' && !strpbrk(name, " \t\r\n"));
  assert(strcmp(name, "help") != 0 && strcmp(name, "var") != 0);
  assert(!find_command(console, name));

  if (console->command_count >= MAX_COMMANDS) {
    BR_LOG_ERROR("Console is full, could not register command %s", name);
    return false;
  }

  console->commands[console->command_count++] =
      (Command){.name = name,
                .description = description,
                .function = function,
                .user_data = user_data};
  BR_LOG_DEBUG("Registered console command %s", name);
  return true;
}

bool br_console_execute(BrConsole *console, const char *line) {
  assert(console && line);
  BR_LOG_TRACE("Executing console line \"%s\"", line);

  char buffer[MAX_LINE_LENGTH];
  size_t length = strlen(line);
  if (length >= sizeof(buffer)) {
    BR_LOG_WARN("Console line is longer than %d characters, ignored it",
                MAX_LINE_LENGTH - 1);
    return false;
  }
  memcpy(buffer, line, length + 1);

  if (length == 0)
    return true;

  char *arguments = strchr(buffer, ' ');
  if (arguments)
    *arguments++ = '\0';
  else
    arguments = buffer + length;

  if (strcmp(buffer, "help") == 0) {
    execute_help(console);
    return true;
  }

  if (strcmp(buffer, "var") == 0)
    return execute_var(console, arguments);

  const Command *command = find_command(console, buffer);
  if (command) {
    BR_LOG_TRACE("Running command %s with arguments \"%s\"", buffer,
                 arguments);
    return command->function(arguments, command->user_data);
  }

  BR_LOG_WARN("Unknown command \"%s\", try \"help\"", buffer);
  return false;
}

void br_console_poll_terminal(BrConsole *console) {
  assert(console);

  if (console->terminal_closed)
    return;

  char input[MAX_LINE_LENGTH];
  size_t length = 0;
  switch (br_terminal_read(input, sizeof(input), &length)) {
  case BR_TERMINAL_EMPTY:
    return;

  case BR_TERMINAL_CLOSED:
    BR_LOG_DEBUG("Terminal input closed, console stops reading it");
    console->terminal_closed = true;
    // The last line of piped input may lack a newline.
    line_finish(console);
    return;

  case BR_TERMINAL_DATA:
    break;
  }

  BR_LOG_TRACE("Read %zu bytes from the terminal", length);
  for (size_t i = 0; i < length; i++) {
    if (input[i] == '\n')
      line_finish(console);
    else if (console->line_length < MAX_LINE_LENGTH - 1)
      console->line[console->line_length++] = input[i];
    else
      console->line_too_long = true;
  }
}
