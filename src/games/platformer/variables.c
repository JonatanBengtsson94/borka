#include "variables.h"

BrConsoleInt var_gravity = {.name = "gravity",
                            .description = "Downward acceleration in px/s^2",
                            .value = 600,
                            .min = 0,
                            .max = 5000};
BrConsoleInt var_max_fall_speed = {.name = "max_fall_speed",
                                   .description = "Fastest fall in px/s",
                                   .value = 300,
                                   .min = 0,
                                   .max = 2000};
BrConsoleInt var_jump_power = {.name = "jump_power",
                               .description = "Upward speed of a jump in px/s",
                               .value = 250,
                               .min = 0,
                               .max = 2000};
BrConsoleInt var_base_speed = {.name = "base_speed",
                               .description = "Player walking speed in px/s",
                               .value = 100,
                               .min = 0,
                               .max = 1000};

bool variables_register(BrConsole *console) {
  assert(console);

  BrConsoleInt *vars[] = {&var_gravity, &var_max_fall_speed, &var_jump_power,
                          &var_base_speed};

  size_t length = sizeof(vars) / sizeof(vars[0]);
  for (size_t i = 0; i < length; i++) {
    if (!br_console_register_int(console, vars[i])) {
      BR_LOG_ERROR("Failed to register variable %s", vars[i]->name);
      return false;
    }
  }
  return true;
}
