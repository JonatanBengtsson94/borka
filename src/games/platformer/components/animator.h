#ifndef ANIMATOR_H
#define ANIMATOR_H

#include "borka.h"
#include <stdbool.h>

// What an animation does after its last frame.
typedef enum {
  ANIMATION_END_LOOP,    // Start over from the first frame.
  ANIMATION_END_HOLD,    // Stay on the last frame until restarted.
  ANIMATION_END_DESTROY, // Destroy the entity, for one-off effects.
} AnimationEnd;

// Needs a Renderable of type RENDERABLE_TEXTURE_REGION on the same entity.
typedef struct {
  const BrTextureRegion *frames; // Borrowed, Assets owns them.
  int number_of_frames;
  int current_frame;
  float frame_time; // Seconds each frame is shown.
  float elapsed_time;
  AnimationEnd on_end;
  bool finished; // Reached its last frame. Never set when looping.
} Animator;

#endif // ANIMATOR_H
