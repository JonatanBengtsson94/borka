#include "pch.h"

#include "borka_log.h"
#include "br_scene.h"
#include "br_scene_manager.h"
#include "io/br_io.h"
#include "tilemap/br_tilemap.h"

#define SCENE_DIR "assets/scenes"
#define SCENE_EXTENSION ".json"
#define MAX_PATH_LENGTH 128

struct BrSceneManager {
  BrRegistry *registry;
  BrSceneSetup setup; // Zeroed until br_scene_manager_setup.
  BrScene scene; // The current one. Zeroed before the first.
  BrScene next;  // Waits for br_scene_manager_poll if has_next is set.
  bool has_next;
};

static void destroy_entities(BrRegistry *registry) {
  for (BrEntity entity = 0; entity < MAX_ENTITIES; entity++) {
    if (br_entity_is_alive(registry, entity))
      br_entity_destroy(registry, entity);
  }
}

// --- CONSOLE ---

static void log_scene_file(const char *filename, void *user_data) {
  const BrSceneManager *manager = user_data;
  const char *extension = strrchr(filename, '.');
  if (!extension || strcmp(extension, SCENE_EXTENSION) != 0)
    return;

  int length = extension - filename;
  if ((size_t)length == strlen(manager->scene.name) &&
      strncmp(filename, manager->scene.name, length) == 0)
    BR_LOG_INFO("%.*s (current)", length, filename);
  else
    BR_LOG_INFO("%.*s", length, filename);
}

static bool execute_scene(const char *arguments, void *user_data) {
  BrSceneManager *manager = user_data;

  if (!manager->setup.entity_names) {
    BR_LOG_WARN("This game has no scenes");
    return false;
  }
  if (arguments[0] == '\0') {
    BR_LOG_WARN("Missing scene name, try \"scene list\"");
    return false;
  }
  if (strcmp(arguments, "list") == 0)
    return br_directory_visit(SCENE_DIR, log_scene_file, manager);

  return br_scene_manager_load(manager, arguments);
}

// --- PUBLIC API ---

BrSceneManager *br_scene_manager_create(BrRegistry *registry,
                                        BrConsole *console) {
  assert(registry);
  assert(console);

  BrSceneManager *manager = calloc(1, sizeof(BrSceneManager));
  if (!manager) {
    BR_LOG_ERROR("Failed to allocate scene manager");
    return NULL;
  }
  manager->registry = registry;

  if (!br_console_register_command(
          console, "scene",
          "\"scene list\" shows every scene, \"scene <name>\" loads one",
          execute_scene, manager)) {
    BR_LOG_ERROR("Failed to register scene command");
    free(manager);
    return NULL;
  }

  BR_LOG_DEBUG("Scene manager created");
  return manager;
}

void br_scene_manager_destroy(BrSceneManager *manager) {
  if (!manager)
    return;
  br_scene_destroy(&manager->next);
  br_scene_destroy(&manager->scene);
  free(manager);
  BR_LOG_DEBUG("Scene manager destroyed");
}

void br_scene_manager_setup(BrSceneManager *manager,
                            const BrSceneSetup *setup) {
  assert(manager);
  assert(setup);
  assert(setup->entity_names);
  assert(setup->entity_type_count > 0);
  for (int i = 0; i < setup->entity_type_count; i++) {
    assert(setup->entity_names[i]);
    assert(strlen(setup->entity_names[i]) < BR_SCENE_NAME_SIZE);
  }
  if (setup->tile_types)
    br_tile_types_validate(setup->tile_types, setup->tile_type_count,
                           setup->tile_size);

  manager->setup = *setup;
  BR_LOG_DEBUG("Scene manager set up with %d entity types and %d tile types",
               setup->entity_type_count, setup->tile_type_count);
}

bool br_scene_manager_load(BrSceneManager *manager, const char *name) {
  assert(manager);
  assert(manager->setup.entity_names);
  assert(name);

  if (strlen(name) >= BR_SCENE_NAME_SIZE) {
    BR_LOG_ERROR("Scene name \"%s\" is longer than %d characters", name,
                 BR_SCENE_NAME_SIZE - 1);
    return false;
  }

  char path[MAX_PATH_LENGTH];
  snprintf(path, sizeof(path), "%s/%s%s", SCENE_DIR, name, SCENE_EXTENSION);

  BrScene scene;
  if (!br_scene_load(&scene, path, &manager->setup))
    return false;
  strcpy(scene.name, name);

  br_scene_destroy(&manager->next);
  manager->next = scene;
  manager->has_next = true;
  return true;
}

const BrScene *br_scene_manager_poll(BrSceneManager *manager) {
  assert(manager);
  if (!manager->has_next)
    return NULL;

  BR_LOG_INFO("Switching to scene \"%s\"", manager->next.name);
  destroy_entities(manager->registry);
  br_scene_destroy(&manager->scene);
  manager->scene = manager->next;
  manager->next = (BrScene){0};
  manager->has_next = false;
  return &manager->scene;
}

void br_scene_manager_draw_tiles(const BrSceneManager *manager,
                                 BrRenderer *renderer, BrVec2 position) {
  assert(manager);
  assert(renderer);
  if (!manager->scene.tilemap)
    return;
  br_tilemap_draw(manager->scene.tilemap, renderer,
                  manager->setup.tile_draw_layer, position);
}

const char *br_scene_manager_get_name(const BrSceneManager *manager) {
  assert(manager);
  return manager->scene.name;
}

BrTilemap *br_scene_manager_get_tilemap(const BrSceneManager *manager) {
  assert(manager);
  return manager->scene.tilemap;
}
