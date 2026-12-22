#ifndef BR_CONSOLE_H
#define BR_CONSOLE_H

#include "borka_console.h"

BrConsole *br_console_create(void);
// Accepts NULL and does nothing. Registered variables are left untouched.
void br_console_destroy(BrConsole *console);

#endif // BR_CONSOLE_H
