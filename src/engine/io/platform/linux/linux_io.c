#include "pch.h"

#include "borka_log.h"
#include "io/br_io.h"
#include <dirent.h>

bool br_directory_visit(const char *path, BrDirectoryVisitFn visit,
                        void *user_data) {
  assert(path);
  assert(visit);

  DIR *directory = opendir(path);
  if (!directory) {
    BR_LOG_ERROR("Could not open directory '%s'", path);
    return false;
  }

  struct dirent *entry;
  while ((entry = readdir(directory)))
    visit(entry->d_name, user_data);

  closedir(directory);
  return true;
}
