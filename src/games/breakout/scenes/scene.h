#ifndef SCENE_H
#define SCENE_H

#include "borka.h"

// What a scene has beyond its entities.
typedef struct {
  BrSound *music; // The track that is looping, or NULL. Borrowed.
  char *prompt;   // Text asking for a key press, or NULL outside menus.
  BrVec2 prompt_position;
  double elapsed;   // Seconds since the scene was loaded.
  bool input_ready; // Menu prompt is shown and a key press starts a run.
} Scene;

#endif // SCENE_H
