#include "components/components.h"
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
  }
}
