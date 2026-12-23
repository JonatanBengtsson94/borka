#ifndef BR_SCENE_H
#define BR_SCENE_H

#include "borka_scene.h"

// Reads a scene file. The tile types in the setup are borrowed, and must
// outlive the scene. Returns false if the file can't be read, has a mistake in
// it or uses a type that isn't in the setup. The reason is logged. The name is
// left empty.
bool br_scene_load(BrScene *scene, const char *filepath,
                   const BrSceneSetup *setup);
// Accepts NULL and does nothing.
void br_scene_destroy(BrScene *scene);

#endif // BR_SCENE_H
