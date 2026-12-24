#ifndef ANIMATOR_H
#define ANIMATOR_H

#include "borka.h"
#include <stdbool.h>

typedef enum {
  ANIMATION_END_LOOP,
  ANIMATION_END_HOLD,
  ANIMATION_END_DESTROY,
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

// Needs a BrRenderable of type BR_RENDERABLE_TEXTURE_REGION on the same entity.
typedef struct {
  // Borrowed from Assets, indexed by AnimationId. Animations the entity never
  // plays can be left zeroed.
  const Animation *animations;
  AnimationId current;
  int current_frame;
  float elapsed_time;
  bool finished; // Never set when looping.
} Animator;

#endif // ANIMATOR_H
