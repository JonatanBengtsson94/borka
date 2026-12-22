#include "pch.h"

#include "console/br_terminal.h"

// TODO: Read from the terminal
BrTerminalStatus br_terminal_read(char *buffer, size_t size,
                                  size_t *out_length) {
  (void)buffer;
  (void)size;
  (void)out_length;
  return BR_TERMINAL_CLOSED;
}
