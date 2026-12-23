#include "pch.h"

#include "io/br_io.h"

// TODO: List the directory
bool br_directory_visit(const char *path, BrDirectoryVisitFn visit,
                        void *user_data) {
  (void)path;
  (void)visit;
  (void)user_data;
  return false;
}
