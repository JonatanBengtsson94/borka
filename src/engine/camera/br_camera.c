#include "pch.h"

#include "borka_camera.h"
#include "borka_log.h"
#include "system/br_system.h"

BrEntity br_camera_create(BrRegistry *registry, BrVec2 position,
                          BrVec2 view_size) {
  assert(registry);
  assert(view_size.x > 0 && view_size.y > 0);

  BrEntity camera = br_entity_create(registry);
  if (camera == BR_INVALID_ENTITY) {
    BR_LOG_ERROR("Failed to create camera entity");
    return BR_INVALID_ENTITY;
  }

  BrPosition pos = {position.x, position.y};
  BrCamera cam = {.view_size = view_size};
  if (!br_component_add(registry, camera, BR_COMPONENT_POSITION, &pos) ||
      !br_component_add(registry, camera, BR_COMPONENT_CAMERA, &cam)) {
    BR_LOG_ERROR("Failed to add components to camera");
    br_entity_destroy(registry, camera);
    return BR_INVALID_ENTITY;
  }

  BR_LOG_DEBUG("Created camera entity %u at (%d, %d) with a %dx%d view", camera,
               position.x, position.y, view_size.x, view_size.y);
  return camera;
}

BrEntity br_camera_find(BrRegistry *registry) {
  assert(registry);

  BrQuery *query = br_query_begin(registry, BR_SYSTEM_CAMERA);
  if (!br_query_next(query))
    return BR_INVALID_ENTITY;
  return query->current_entity;
}

void br_camera_center_on(BrRegistry *registry, BrEntity camera,
                         BrPosition position, BrVec2 size) {
  assert(registry);
  assert(size.x >= 0 && size.y >= 0);

  const BrCamera *cam = br_component_get(registry, BR_COMPONENT_CAMERA, camera);
  BrPosition *pos = br_component_get(registry, BR_COMPONENT_POSITION, camera);

  // Whole pixels, rounded like in br_renderer_draw_entities(). Otherwise the
  // camera and what it follows can round differently, which makes it shake on
  // the screen.
  pos->x = (int)position.x - (cam->view_size.x - size.x) / 2;
  pos->y = (int)position.y - (cam->view_size.y - size.y) / 2;
  BR_LOG_TRACE("Camera %u centered on (%.1f, %.1f), now at (%.1f, %.1f)",
               camera, position.x, position.y, pos->x, pos->y);
}

BrVec2 br_camera_get_offset(BrRegistry *registry) {
  assert(registry);

  BrEntity camera = br_camera_find(registry);
  if (camera == BR_INVALID_ENTITY)
    return (BrVec2){0, 0};

  const BrPosition *pos =
      br_component_get(registry, BR_COMPONENT_POSITION, camera);
  return (BrVec2){-(int)pos->x, -(int)pos->y};
}
