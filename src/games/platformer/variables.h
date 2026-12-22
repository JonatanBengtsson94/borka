#ifndef VARIABLES_H
#define VARIABLES_H

#include "borka.h"

// Numbers that can be changed from the console while the game runs.
extern BrConsoleInt var_gravity;
extern BrConsoleInt var_max_fall_speed;
extern BrConsoleInt var_jump_power;
extern BrConsoleInt var_base_speed;

bool variables_register(BrConsole *console);

#endif // VARIABLES_H
