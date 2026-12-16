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

typedef enum {
  ANIMATION_IDLE,
  ANIMATION_RUN,
  ANIMATION_JUMP,
  ANIMATION_FALL,
  ANIMATION_COUNT,
} AnimationId;

typedef struct {
  BrTextureRegion first_frame; // The rest follow to the right in the texture.
  int number_of_frames;
  float frame_time; // Seconds each frame is shown.
  AnimationEnd on_end;
} Animation;

// Needs a Renderable of type RENDERABLE_TEXTURE_REGION on the same entity.
typedef struct {
  // Borrowed from Assets, indexed by AnimationId. Animations the entity never
  // plays can be left zeroed.
  const Animation *animations;
  AnimationId current;
  int current_frame;
  float elapsed_time;
  bool finished; // Reached its last frame. Never set when looping.
} Animator;

#endif // ANIMATOR_H
