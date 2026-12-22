#ifndef BR_APP_H
#define BR_APP_H

#include "borka_app.h"

// Runs one frame of the loop given to br_app_run().
void br_app_step(BrApp *app);

// Calls br_app_step() until app->should_shutdown is set. Each platform
// implements it, since not every platform lets the engine own the loop.
void br_app_loop(BrApp *app, int max_fps);

#endif // BR_APP_H
