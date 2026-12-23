#include "pch.h"

#include "borka_log.h"
#include "br_scene.h"
#include "io/br_io.h"
#include "tilemap/br_tilemap.h"

#define NO_TYPE -1

typedef struct {
  const char *filepath;
  const char *text;
  size_t length;
  size_t position;
  int line;
  const BrSceneSetup *setup;
} Reader;

// Returns the next character that isn't whitespace, or '\0' at the end.
static char peek(Reader *reader) {
  while (reader->position < reader->length) {
    char c = reader->text[reader->position];
    if (c != ' ' && c != '\t' && c != '\r' && c != '\n')
      return c;
    if (c == '\n')
      reader->line++;
    reader->position++;
  }
  return '\0';
}

static bool accept(Reader *reader, char c) {
  if (peek(reader) != c)
    return false;
  reader->position++;
  return true;
}

static bool expect(Reader *reader, char c) {
  if (accept(reader, c))
    return true;
  BR_LOG_ERROR("%s:%d: Expected '%c'", reader->filepath, reader->line, c);
  return false;
}

static bool read_string(Reader *reader, char *out, size_t size) {
  if (!expect(reader, '"'))
    return false;

  size_t length = 0;
  while (reader->position < reader->length) {
    char c = reader->text[reader->position++];
    if (c == '"') {
      out[length] = '\0';
      return true;
    }
    if (c == '\n' || length + 1 >= size)
      break;
    out[length++] = c;
  }
  BR_LOG_ERROR("%s:%d: Text is too long or is missing its closing '\"'",
               reader->filepath, reader->line);
  return false;
}

static bool read_key(Reader *reader, char *out) {
  return read_string(reader, out, BR_SCENE_NAME_SIZE) && expect(reader, ':');
}

static bool read_int(Reader *reader, int *out) {
  bool negative = accept(reader, '-');
  char c = peek(reader);
  if (c < '0' || c > '9') {
    BR_LOG_ERROR("%s:%d: Expected a whole number", reader->filepath,
                 reader->line);
    return false;
  }

  int value = 0;
  while (reader->position < reader->length) {
    c = reader->text[reader->position];
    if (c < '0' || c > '9')
      break;
    value = value * 10 + (c - '0');
    reader->position++;
  }

  if (negative)
    value = -value;
  *out = value;
  return true;
}

static bool check_row(Reader *reader, const char *row) {
  const BrSceneSetup *setup = reader->setup;
  for (int i = 0; row[i] != '\0'; i++) {
    if (row[i] != BR_TILE_EMPTY &&
        !br_tile_type_find(setup->tile_types, setup->tile_type_count, row[i])) {
      BR_LOG_ERROR("%s:%d: Unknown tile '%c'", reader->filepath, reader->line,
                   row[i]);
      return false;
    }
  }
  return true;
}

static bool read_rows(Reader *reader, char *symbols, BrVec2 *size) {
  if (!expect(reader, '['))
    return false;

  size_t count = 0;
  do {
    char *row = symbols + count;
    if (!read_string(reader, row, reader->length - count))
      return false;

    int width = strlen(row);
    if (size->y == 0)
      size->x = width;
    if (width == 0 || width != size->x) {
      BR_LOG_ERROR("%s:%d: Row is %d tiles wide, but the first row is %d",
                   reader->filepath, reader->line, width, size->x);
      return false;
    }
    if (!check_row(reader, row))
      return false;
    BR_LOG_TRACE("Read tile row %d: %s", size->y, row);
    size->y++;
    count += width;
  } while (accept(reader, ','));

  return expect(reader, ']');
}

static bool read_tiles(Reader *reader, BrScene *scene) {
  const BrSceneSetup *setup = reader->setup;
  if (!setup->tile_types) {
    BR_LOG_ERROR("%s:%d: This game has no tiles", reader->filepath,
                 reader->line);
    return false;
  }
  if (scene->tilemap) {
    BR_LOG_ERROR("%s:%d: Scene already has tiles", reader->filepath,
                 reader->line);
    return false;
  }

  // Every tile is a character in the file, so they always fit.
  char *symbols = malloc(reader->length);
  if (!symbols) {
    BR_LOG_ERROR("Failed to allocate scene tiles");
    return false;
  }

  BrVec2 size = {0, 0};
  if (read_rows(reader, symbols, &size))
    scene->tilemap =
        br_tilemap_create(symbols, size, setup->tile_types,
                          setup->tile_type_count, setup->tile_size);
  free(symbols);
  return scene->tilemap != NULL;
}

static bool read_type(Reader *reader, int *out) {
  char name[BR_SCENE_NAME_SIZE];
  if (!read_string(reader, name, sizeof(name)))
    return false;

  const BrSceneSetup *setup = reader->setup;
  for (int i = 0; i < setup->entity_type_count; i++) {
    if (strcmp(setup->entity_names[i], name) == 0) {
      *out = i;
      return true;
    }
  }
  BR_LOG_ERROR("%s:%d: Unknown entity type \"%s\"", reader->filepath,
               reader->line, name);
  return false;
}

static bool read_entity(Reader *reader, BrSceneEntity *entity) {
  entity->type = NO_TYPE;
  if (!expect(reader, '{'))
    return false;

  do {
    char key[BR_SCENE_NAME_SIZE];
    if (!read_key(reader, key))
      return false;

    bool success = false;
    if (strcmp(key, "type") == 0)
      success = read_type(reader, &entity->type);
    else if (strcmp(key, "x") == 0)
      success = read_int(reader, &entity->position.x);
    else if (strcmp(key, "y") == 0)
      success = read_int(reader, &entity->position.y);
    else
      BR_LOG_ERROR("%s:%d: Unknown entity setting \"%s\"", reader->filepath,
                   reader->line, key);
    if (!success)
      return false;
  } while (accept(reader, ','));

  if (!expect(reader, '}'))
    return false;
  if (entity->type == NO_TYPE) {
    BR_LOG_ERROR("%s:%d: Entity has no type", reader->filepath, reader->line);
    return false;
  }
  BR_LOG_TRACE("Read entity \"%s\" at (%d, %d)",
               reader->setup->entity_names[entity->type], entity->position.x,
               entity->position.y);
  return true;
}

static bool read_entities(Reader *reader, BrScene *scene) {
  if (!expect(reader, '['))
    return false;
  if (accept(reader, ']'))
    return true;

  do {
    if (scene->entity_count >= MAX_ENTITIES) {
      BR_LOG_ERROR("%s:%d: Only %d entities fit in a scene", reader->filepath,
                   reader->line, MAX_ENTITIES);
      return false;
    }
    if (!read_entity(reader, &scene->entities[scene->entity_count]))
      return false;
    scene->entity_count++;
  } while (accept(reader, ','));

  return expect(reader, ']');
}

static bool read_scene(Reader *reader, BrScene *scene) {
  if (!expect(reader, '{'))
    return false;

  do {
    char key[BR_SCENE_NAME_SIZE];
    if (!read_key(reader, key))
      return false;

    bool success = false;
    if (strcmp(key, "tiles") == 0)
      success = read_tiles(reader, scene);
    else if (strcmp(key, "entities") == 0)
      success = read_entities(reader, scene);
    else
      BR_LOG_ERROR("%s:%d: Unknown scene setting \"%s\"", reader->filepath,
                   reader->line, key);
    if (!success)
      return false;
  } while (accept(reader, ','));

  return expect(reader, '}');
}

bool br_scene_load(BrScene *scene, const char *filepath,
                   const BrSceneSetup *setup) {
  assert(scene);
  assert(filepath);
  assert(setup);
  BR_LOG_DEBUG("Loading scene '%s'", filepath);

  *scene = (BrScene){0};
  Reader reader = {.filepath = filepath, .line = 1, .setup = setup};
  uint8_t *text = br_file_read_all(filepath, &reader.length);
  if (!text) {
    BR_LOG_ERROR("Failed to read scene '%s'", filepath);
    return false;
  }
  reader.text = (const char *)text;

  bool success = read_scene(&reader, scene);
  free(text);
  if (!success) {
    BR_LOG_ERROR("Failed to load scene '%s'", filepath);
    br_scene_destroy(scene);
    return false;
  }

  BR_LOG_DEBUG("Loaded scene '%s' with %d entities", filepath,
               scene->entity_count);
  return true;
}

void br_scene_destroy(BrScene *scene) {
  if (!scene)
    return;
  br_tilemap_destroy(scene->tilemap);
  *scene = (BrScene){0};
}
