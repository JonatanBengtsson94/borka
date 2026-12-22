#ifndef BR_TERMINAL_H
#define BR_TERMINAL_H

#include <stddef.h>

typedef enum {
  BR_TERMINAL_EMPTY,  // Nothing to read right now.
  BR_TERMINAL_DATA,
  BR_TERMINAL_CLOSED, // There will never be anything more to read.
} BrTerminalStatus;

// Reads whatever input is waiting, without blocking. The data is not null
// terminated and can hold several lines or only part of one. out_length is
// only set for BR_TERMINAL_DATA.
BrTerminalStatus br_terminal_read(char *buffer, size_t size,
                                  size_t *out_length);

#endif // BR_TERMINAL_H
