#ifndef COMMANDS_H
#define COMMANDS_H

#include "game.h"

// Commands that can be run from the console while the game runs. The game must
// outlive its console.
bool commands_register(Game *game);

#endif // COMMANDS_H
