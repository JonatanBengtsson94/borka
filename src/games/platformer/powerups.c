#include "powerups.h"
#include <string.h>

static const char *get_state_name(bool active) {
  if (active)
    return "on";
  return "off";
}

static bool execute_powerup(const char *arguments, void *user_data) {
  Powerups *powerups = user_data;
  struct {
    const char *name;
    bool *active;
  } all[] = {{"airstrafe", &powerups->airstrafe}};
  size_t length = sizeof(all) / sizeof(all[0]);

  if (arguments[0] == '\0') {
    BR_LOG_WARN("Missing powerup name, try \"powerup list\"");
    return false;
  }

  if (strcmp(arguments, "list") == 0) {
    for (size_t i = 0; i < length; i++)
      BR_LOG_INFO("%s = %s", all[i].name, get_state_name(*all[i].active));
    return true;
  }

  for (size_t i = 0; i < length; i++) {
    if (strcmp(arguments, all[i].name) != 0)
      continue;
    *all[i].active = !*all[i].active;
    BR_LOG_INFO("%s = %s", all[i].name, get_state_name(*all[i].active));
    return true;
  }

  BR_LOG_WARN("Unknown powerup \"%s\", try \"powerup list\"", arguments);
  return false;
}

bool powerups_register(Powerups *powerups, BrConsole *console) {
  assert(powerups);
  assert(console);
  return br_console_register_command(
      console, "powerup",
      "\"powerup list\" shows every powerup, \"powerup <name>\" turns one on "
      "or off",
      execute_powerup, powerups);
}

void powerups_give(Powerups *powerups, PowerupType type) {
  assert(powerups);

  switch (type) {
  case POWERUP_AIRSTRAFE:
    powerups->airstrafe = true;
    BR_LOG_INFO("Player got airstrafe");
    break;
  }
}
