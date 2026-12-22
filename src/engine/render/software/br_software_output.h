#ifndef BR_SOFTWARE_OUTPUT_H
#define BR_SOFTWARE_OUTPUT_H

#include "borka_math.h"
#include "borka_window.h"

// Where finished frames are shown, such as the window's buffers. This is the
// only part of the software renderer that each platform implements itself.
typedef struct BrSoftwareOutput BrSoftwareOutput;

BrSoftwareOutput *br_software_output_create(BrWindow *window);
// Accepts NULL and does nothing. Must be called before the window is destroyed.
void br_software_output_destroy(BrSoftwareOutput *output);
void br_software_output_resize(BrSoftwareOutput *output, BrVec2 size);
// Shows a frame of 0xAARRGGBB pixels, centered and scaled by the largest whole
// number that fits the output. The frame is meant to be opaque, but alpha is
// not always 255, so ignore it. The frame is dropped if the output is not ready
// for a new one.
void br_software_output_present(BrSoftwareOutput *output, const int *pixels,
                                BrVec2 size);

#endif // BR_SOFTWARE_OUTPUT_H
