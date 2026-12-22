#include "pch.h"

#include "render/software/br_software_output.h"

// TODO: Implement this
BrSoftwareOutput *br_software_output_create(BrWindow *window) {
  (void)window;
  return NULL;
}
void br_software_output_destroy(BrSoftwareOutput *output) { (void)output; }
void br_software_output_resize(BrSoftwareOutput *output, BrVec2 size) {
  (void)output;
  (void)size;
}
void br_software_output_present(BrSoftwareOutput *output, const int *pixels,
                                BrVec2 size) {
  (void)output;
  (void)pixels;
  (void)size;
}
