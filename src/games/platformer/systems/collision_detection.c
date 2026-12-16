#include "borka.h"
#include "borka_ecs.h"
#include "components/components.h"
#include "systems.h"
#include <math.h>

typedef struct {
  BrEntity entity;
  Position *pos;
  Collider *col;
} CollidingEntity;

static bool check_aabb(Position *posA, Collider *colA, Position *posB,
                       Collider *colB) {
  return (posA->x < posB->x + colB->size.x &&
          posA->x + colA->size.x > posB->x &&
          posA->y < posB->y + colB->size.y && posA->y + colA->size.y > posB->y);
}

// Pushes self out of other along the axis with the least overlap and stops any
// velocity going into it.
static void resolve_solid(BrRegistry *registry, CollidingEntity self,
                          CollidingEntity other) {
  Velocity *vel = br_component_get(registry, COMPONENT_VELOCITY, self.entity);
  Body *body = br_component_get(registry, COMPONENT_BODY, self.entity);

  assert(vel);
  assert(body);

  // How far self has to move in each direction to get clear of other.
  float left = self.pos->x + self.col->size.x - other.pos->x;
  float right = other.pos->x + other.col->size.x - self.pos->x;
  float up = self.pos->y + self.col->size.y - other.pos->y;
  float down = other.pos->y + other.col->size.y - self.pos->y;

  // Negative pushes left/up, positive pushes right/down.
  float push_x = right;
  if (left < right)
    push_x = -left;

  float push_y = down;
  if (up < down)
    push_y = -up;

  if (fabsf(push_y) <= fabsf(push_x)) {
    self.pos->y += push_y;
    if (push_y < 0)
      body->grounded = true;
    if (vel->vy * push_y < 0)
      vel->vy = 0;
    BR_LOG_TRACE("Pushed %u out of %u by %.3f on y", self.entity, other.entity,
                 push_y);
  } else {
    self.pos->x += push_x;
    if (vel->vx * push_x < 0)
      vel->vx = 0;
    BR_LOG_TRACE("Pushed %u out of %u by %.3f on x", self.entity, other.entity,
                 push_x);
  }
}

static void handle_collision(BrRegistry *registry, CollidingEntity self,
                             CollidingEntity other) {
  switch (other.col->layer) {
  case LAYER_TERRAIN:
    resolve_solid(registry, self, other);
    break;
  case LAYER_DEATHZONE:
    BR_LOG_TRACE("%u is in deathzone %u", self.entity, other.entity);
    // TODO: Kill player
    break;
  }
}

void system_collision_detection(BrRegistry *registry) {
  CollidingEntity colliding_entities[MAX_ENTITIES];
  int count = 0;

  BrQuery *query = br_query_begin(registry, SYSTEM_COLLISION_DETECTION);
  while (br_query_next(query)) {
    Position *pos = br_query_get_component(query, COMPONENT_POSITION);
    Collider *col = br_query_get_component(query, COMPONENT_COLLIDER);

    assert(pos);
    assert(col);

    colliding_entities[count].entity = query->current_entity;
    colliding_entities[count].pos = pos;
    colliding_entities[count].col = col;
    count++;
  }

  for (int i = 0; i < count; ++i) {
    for (int j = i + 1; j < count; ++j) {
      CollidingEntity a = colliding_entities[i];
      CollidingEntity b = colliding_entities[j];
      if ((a.col->mask & b.col->layer) == 0)
        continue;
      if ((b.col->mask & a.col->layer) == 0)
        continue;
      if (check_aabb(a.pos, a.col, b.pos, b.col)) {
        BR_LOG_TRACE("%u has collided with %u", a.entity, b.entity);
        handle_collision(registry, a, b);
        handle_collision(registry, b, a);
      }
    }
  }
}
