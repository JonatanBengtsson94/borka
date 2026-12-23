#ifndef BR_CONSOLE_H
#define BR_CONSOLE_H

#include "borka_console.h"

BrConsole *br_console_create(void);
// Accepts NULL and does nothing. Registered variables are left untouched.
void br_console_destroy(BrConsole *console);
// Runs lines typed in the terminal the game was started from. Never blocks.
// Does nothing on other platforms than Linux.
void br_console_poll_terminal(BrConsole *console);

#endif // BR_CONSOLE_H
