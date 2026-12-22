#include "pch.h"

#include "borka_log.h"
#include "console/br_terminal.h"
#include <emscripten/emscripten.h>

// A page has no terminal. Instead, borka("help") in the browser's developer
// tools queues a line as if it had been typed in one.
EM_JS(void, terminal_open, (void), {
  Module.terminalInput = [];
  globalThis.borka = (line) => {
    Module.terminalInput.push(...new TextEncoder().encode(line + "\n"));
  };
});

EM_JS(int, terminal_read, (char *buffer, int size), {
  const bytes = Module.terminalInput.splice(0, size);
  HEAPU8.set(bytes, buffer);
  return bytes.length;
});

BrTerminalStatus br_terminal_read(char *buffer, size_t size,
                                  size_t *out_length) {
  assert(buffer && size > 0 && out_length);

  static bool is_open = false;
  if (!is_open) {
    terminal_open();
    is_open = true;
    BR_LOG_INFO("Type borka(\"help\") here to use the console");
  }

  int length = terminal_read(buffer, size);
  if (length == 0)
    return BR_TERMINAL_EMPTY;

  *out_length = length;
  return BR_TERMINAL_DATA;
}
