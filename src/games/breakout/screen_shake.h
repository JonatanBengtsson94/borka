#ifndef SCREEN_SHAKE_H
#define SCREEN_SHAKE_H

#include "borka.h"

typedef struct {
  float time_left;      // Seconds.
  float step_time_left; // Seconds until the camera is moved again.
} ScreenShake;

// Starts a shake, or restarts one already running.
void screen_shake_start(ScreenShake *shake);
// Decides where the camera is, which is at (0, 0) when nothing shakes. Does
// nothing in scenes without a camera.
void screen_shake_update(ScreenShake *shake, BrRegistry *registry,
                         double delta_time);

#endif // SCREEN_SHAKE_H
