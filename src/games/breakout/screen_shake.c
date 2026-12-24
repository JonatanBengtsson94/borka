#include "screen_shake.h"
#include "constants.h"
#include <stdlib.h>

// Restarting rather than adding up keeps several breaks in a row from
// shaking harder and harder.
void screen_shake_start(ScreenShake *shake) {
  assert(shake);
  shake->time_left = SHAKE_DURATION;
  shake->step_time_left = 0.0f;
  BR_LOG_TRACE("Screen shake started");
}

static int random_offset(int range) {
  return rand() % (2 * range + 1) - range;
}

// Picks a new random position every SHAKE_STEP_TIME, so the shake reads as
// movement rather than a blur at high frame rates. Its range fades with the
// time left.
void screen_shake_update(ScreenShake *shake, BrRegistry *registry,
                         double delta_time) {
  assert(shake);
  assert(registry);

  BrEntity camera = br_camera_find(registry);
  if (camera == BR_INVALID_ENTITY)
    return;
  BrPosition *position =
      br_component_get(registry, BR_COMPONENT_POSITION, camera);

  if (shake->time_left <= 0.0f) {
    *position = (BrPosition){0, 0};
    return;
  }

  shake->time_left -= delta_time;
  shake->step_time_left -= delta_time;
  if (shake->step_time_left > 0.0f)
    return;

  shake->step_time_left += SHAKE_STEP_TIME;
  float fade = 0.0f;
  if (shake->time_left > 0.0f)
    fade = shake->time_left / SHAKE_DURATION;
  int range = (int)(SHAKE_STRENGTH * fade + 0.5f);
  *position = (BrPosition){random_offset(range), random_offset(range)};
  BR_LOG_TRACE("Screen shake moved the camera to (%.0f, %.0f)", position->x,
               position->y);
}
