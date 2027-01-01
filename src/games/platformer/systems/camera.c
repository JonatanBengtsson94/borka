#include "components/components.h"
#include "constants.h"
#include "systems.h"

void system_camera(BrRegistry *registry) {
  assert(registry);

  BrEntity camera = br_camera_find(registry);
  if (camera == BR_INVALID_ENTITY)
    return;

  BrQuery *query = br_query_begin(registry, SYSTEM_CAMERA);
  while (br_query_next(query)) {
    BrPosition *p = br_query_get_component(query, BR_COMPONENT_POSITION);
    BrCollider *c = br_query_get_component(query, BR_COMPONENT_COLLIDER);

    assert(p);
    assert(c);

    br_camera_center_on(registry, camera, *p, c->size);

    BrPosition *camera_p =
        br_component_get(registry, BR_COMPONENT_POSITION, camera);
    if (camera_p->y > CAMERA_MAX_Y) {
      BR_LOG_TRACE("Camera %u stopped at y %d instead of %.1f", camera,
                   CAMERA_MAX_Y, camera_p->y);
      camera_p->y = CAMERA_MAX_Y;
    }
  }
}
