#include "pch.h"

#include "log/br_logger.h"
#include <emscripten/console.h>
#include <stdarg.h>

static const char *level_strings[] = {"TRACE", "DEBUG", "INFO",
                                      "WARN",  "ERROR", "FATAL"};

bool br_logger_init(const char *game_name) {
  (void)game_name;
  return true;
}

void br_logger_shutdown(void) {}

void _br_logger_message(BrLogLevel level, const char *format, ...) {
  char message[MAX_MESSAGE_LENGTH];
  va_list args;
  va_start(args, format);
  vsnprintf(message, sizeof(message), format, args);
  va_end(args);

  char line[MAX_MESSAGE_LENGTH + 16];
  snprintf(line, sizeof(line), "[%s] %s", level_strings[level], message);

  // Not console.debug() for the lowest levels, which browsers hide by default.
  if (level >= BR_LOG_LEVEL_ERROR)
    emscripten_console_error(line);
  else if (level == BR_LOG_LEVEL_WARN)
    emscripten_console_warn(line);
  else
    emscripten_console_log(line);
}
