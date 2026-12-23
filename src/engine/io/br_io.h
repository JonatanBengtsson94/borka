#ifndef BR_IO_H
#define BR_IO_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

uint8_t *br_file_read_all(const char *filepath, size_t *out_size);

// The name is only valid during the call.
typedef void (*BrDirectoryVisitFn)(const char *name, void *user_data);

// Calls visit with the name of everything in the directory, in no particular
// order. Returns false if the directory can't be opened.
bool br_directory_visit(const char *path, BrDirectoryVisitFn visit,
                        void *user_data);

#endif // !BR_IO_H
