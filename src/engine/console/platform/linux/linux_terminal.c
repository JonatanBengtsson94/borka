#include "pch.h"

#include "borka_log.h"
#include "console/br_terminal.h"
#include <errno.h>
#include <poll.h>
#include <unistd.h>

BrTerminalStatus br_terminal_read(char *buffer, size_t size,
                                  size_t *out_length) {
  assert(buffer && size > 0 && out_length);

  struct pollfd pfd = {.fd = STDIN_FILENO, .events = POLLIN};
  if (poll(&pfd, 1, 0) <= 0)
    return BR_TERMINAL_EMPTY;

  // Reading the terminal from a background job (./game &) would make the
  // kernel stop the whole process.
  if (isatty(STDIN_FILENO) && tcgetpgrp(STDIN_FILENO) != getpgrp())
    return BR_TERMINAL_EMPTY;

  ssize_t length = read(STDIN_FILENO, buffer, size);
  if (length < 0) {
    if (errno == EINTR || errno == EAGAIN)
      return BR_TERMINAL_EMPTY;
    BR_LOG_WARN("Failed to read from terminal: %s", strerror(errno));
    return BR_TERMINAL_CLOSED;
  }
  if (length == 0)
    return BR_TERMINAL_CLOSED;

  *out_length = length;
  return BR_TERMINAL_DATA;
}
