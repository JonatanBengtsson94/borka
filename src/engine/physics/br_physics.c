#include "pch.h"

#include "borka_component.h"
#include "borka_log.h"
#include "br_physics.h"
#include "system/br_system.h"
#include "tilemap/br_tilemap.h"
#include <math.h>

#define MAX_HITS 256
#define ALL_SIDES                                                              \
  (BR_SIDE_LEFT | BR_SIDE_RIGHT | BR_SIDE_TOP | BR_SIDE_BOTTOM)

struct BrPhysics {
  BrHit hits[MAX_HITS];
  int hit_count;
  bool overflowed; // Already warned about dropped hits this frame.
};

typedef struct {
  BrEntity entity;
  BrPosition *position;
  BrCollider *collider;
  BrVelocity *velocity; // NULL if it doesn't have one.
} Body;

// What a body can run into, which is either another body or a tile.
typedef struct {
  BrEntity entity; // BR_INVALID_ENTITY for a tile.
  BrPosition position;
  BrVec2 size;
  uint8_t layer;
  uint8_t mask; // 0 for a tile.
  // Sides that bodies can be pushed out through. A side covered by a solid
  // neighbour is closed, since it would only push them into the neighbour.
  // Without this, walls and floors made of tiles have seams to get caught on.
  uint8_t open_sides;
} Obstacle;

typedef enum {
  PASS_SOLID, // Pushes bodies out of what is solid to them.
  PASS_HITS,  // Only collects hits.
} Pass;

BrPhysics *br_physics_create(void) {
  BrPhysics *physics = calloc(1, sizeof(BrPhysics));
  if (!physics) {
    BR_LOG_ERROR("Failed to allocate physics");
    return NULL;
  }
  BR_LOG_DEBUG("Physics created");
  return physics;
}

void br_physics_destroy(BrPhysics *physics) {
  if (!physics)
    return;
  free(physics);
  BR_LOG_DEBUG("Physics destroyed");
}

const BrHit *br_physics_get_hits(const BrPhysics *physics, int *out_count) {
  assert(physics);
  assert(out_count);
  *out_count = physics->hit_count;
  return physics->hits;
}

void br_physics_clear_hits(BrPhysics *physics) {
  assert(physics);
  physics->hit_count = 0;
  physics->overflowed = false;
}

static void add_hit(BrPhysics *physics, BrHit hit) {
  // The same thing can be found in both passes, and as several tiles.
  for (int i = 0; i < physics->hit_count; i++) {
    const BrHit *old = &physics->hits[i];
    if (old->entity == hit.entity && old->other == hit.other &&
        old->layer == hit.layer)
      return;
  }

  if (physics->hit_count >= MAX_HITS) {
    if (!physics->overflowed)
      BR_LOG_WARN("More than %d hits, dropping the rest this frame", MAX_HITS);
    physics->overflowed = true;
    return;
  }

  physics->hits[physics->hit_count++] = hit;
  if (hit.other == BR_INVALID_ENTITY)
    BR_LOG_TRACE("Entity %u hit a tile on layer %u", hit.entity, hit.layer);
  else
    BR_LOG_TRACE("Entity %u hit entity %u on layer %u", hit.entity, hit.other,
                 hit.layer);
}

// --- MOVEMENT ---

static void move_entities(BrRegistry *registry, double delta_time) {
  BrQuery *query = br_query_begin(registry, BR_SYSTEM_MOVEMENT);
  while (br_query_next(query)) {
    BrPosition *p = br_query_get_component(query, BR_COMPONENT_POSITION);
    const BrVelocity *v = br_query_get_component(query, BR_COMPONENT_VELOCITY);

    if (v->vx == 0 && v->vy == 0)
      continue;

    p->x += v->vx * delta_time;
    p->y += v->vy * delta_time;
    BR_LOG_TRACE("Moved entity %u to (%.2f, %.2f) with velocity (%.1f, %.1f)",
                 query->current_entity, p->x, p->y, v->vx, v->vy);
  }
}

// --- COLLISIONS ---

static bool overlaps(const Body *body, const Obstacle *obstacle) {
  const BrPosition *a = body->position;
  const BrPosition *b = &obstacle->position;
  BrVec2 a_size = body->collider->size;
  BrVec2 b_size = obstacle->size;
  return a->x < b->x + b_size.x && a->x + a_size.x > b->x &&
         a->y < b->y + b_size.y && a->y + a_size.y > b->y;
}

static void push_x(Body *body, float distance) {
  body->position->x += distance;
  if (distance < 0)
    body->collider->touching |= BR_SIDE_RIGHT;
  else
    body->collider->touching |= BR_SIDE_LEFT;
  if (body->velocity && body->velocity->vx * distance < 0)
    body->velocity->vx = 0;
  BR_LOG_TRACE("Pushed entity %u by %.3f on x", body->entity, distance);
}

static void push_y(Body *body, float distance) {
  body->position->y += distance;
  if (distance < 0)
    body->collider->touching |= BR_SIDE_BOTTOM;
  else
    body->collider->touching |= BR_SIDE_TOP;
  if (body->velocity && body->velocity->vy * distance < 0)
    body->velocity->vy = 0;
  BR_LOG_TRACE("Pushed entity %u by %.3f on y", body->entity, distance);
}

// Pushes the body out through the nearest open side.
static void push_out(Body *body, const Obstacle *obstacle) {
  const BrPosition *a = body->position;
  const BrPosition *b = &obstacle->position;
  BrVec2 a_size = body->collider->size;
  BrVec2 b_size = obstacle->size;

  // How far the body has to move in each direction to get clear.
  float left = a->x + a_size.x - b->x;
  float right = b->x + b_size.x - a->x;
  float up = a->y + a_size.y - b->y;
  float down = b->y + b_size.y - a->y;

  // Negative is left and up, positive is right and down.
  float distance_x = right;
  bool can_push_x = obstacle->open_sides & BR_SIDE_RIGHT;
  if (left < right) {
    distance_x = -left;
    can_push_x = obstacle->open_sides & BR_SIDE_LEFT;
  }

  float distance_y = down;
  bool can_push_y = obstacle->open_sides & BR_SIDE_BOTTOM;
  if (up < down) {
    distance_y = -up;
    can_push_y = obstacle->open_sides & BR_SIDE_TOP;
  }

  // The body also overlaps the tiles covering those sides, which push it out.
  if (!can_push_x && !can_push_y)
    return;

  if (can_push_y && (!can_push_x || fabsf(distance_y) <= fabsf(distance_x)))
    push_y(body, distance_y);
  else
    push_x(body, distance_x);
}

static void collide(BrPhysics *physics, Body *body, const Obstacle *obstacle,
                    Pass pass) {
  const BrCollider *collider = body->collider;
  uint8_t wanted = collider->mask;
  if (pass == PASS_SOLID)
    wanted = collider->solid_mask;
  if ((wanted & obstacle->layer) == 0 || !overlaps(body, obstacle))
    return;

  if (collider->mask & obstacle->layer)
    add_hit(physics, (BrHit){.entity = body->entity,
                             .other = obstacle->entity,
                             .layer = obstacle->layer});
  if (pass == PASS_HITS)
    return;

  // They no longer overlap after this, so the other one would miss the hit.
  if (obstacle->mask & collider->layer)
    add_hit(physics, (BrHit){.entity = obstacle->entity,
                             .other = body->entity,
                             .layer = collider->layer});
  push_out(body, obstacle);
}

static uint8_t get_tile_layer(const BrTilemap *map, int x, int y) {
  const BrTileType *type = br_tilemap_get_type(map, x, y);
  if (!type)
    return 0;
  return type->collision_layer;
}

static uint8_t find_open_sides(const BrTilemap *map, int x, int y,
                               uint8_t solid_mask) {
  uint8_t open_sides = 0;
  if ((get_tile_layer(map, x - 1, y) & solid_mask) == 0)
    open_sides |= BR_SIDE_LEFT;
  if ((get_tile_layer(map, x + 1, y) & solid_mask) == 0)
    open_sides |= BR_SIDE_RIGHT;
  if ((get_tile_layer(map, x, y - 1) & solid_mask) == 0)
    open_sides |= BR_SIDE_TOP;
  if ((get_tile_layer(map, x, y + 1) & solid_mask) == 0)
    open_sides |= BR_SIDE_BOTTOM;
  return open_sides;
}

static void collide_with_tiles(BrPhysics *physics, Body *body,
                               const BrTilemap *map, Pass pass) {
  const BrPosition *pos = body->position;
  const BrCollider *col = body->collider;
  BrVec2 map_size = br_tilemap_get_size(map);
  int tile_size = br_tilemap_get_tile_size(map);

  // Rounding towards zero can include a tile too many, which overlaps() rules
  // out.
  int min_x = br_int_max((int)(pos->x / tile_size), 0);
  int min_y = br_int_max((int)(pos->y / tile_size), 0);
  int max_x =
      br_int_min((int)((pos->x + col->size.x) / tile_size), map_size.x - 1);
  int max_y =
      br_int_min((int)((pos->y + col->size.y) / tile_size), map_size.y - 1);

  for (int y = min_y; y <= max_y; y++) {
    for (int x = min_x; x <= max_x; x++) {
      Obstacle tile = {.entity = BR_INVALID_ENTITY,
                       .position = {x * tile_size, y * tile_size},
                       .size = {tile_size, tile_size},
                       .layer = get_tile_layer(map, x, y),
                       .open_sides =
                           find_open_sides(map, x, y, col->solid_mask)};
      collide(physics, body, &tile, pass);
    }
  }
}

static void collide_with_bodies(BrPhysics *physics, Body *bodies, int count,
                                int self, Pass pass) {
  for (int i = 0; i < count; i++) {
    if (i == self)
      continue;
    const Body *other = &bodies[i];
    Obstacle obstacle = {.entity = other->entity,
                         .position = *other->position,
                         .size = other->collider->size,
                         .layer = other->collider->layer,
                         .mask = other->collider->mask,
                         .open_sides = ALL_SIDES};
    collide(physics, &bodies[self], &obstacle, pass);
  }
}

static int find_bodies(BrRegistry *registry, Body *bodies) {
  int count = 0;
  BrQuery *query = br_query_begin(registry, BR_SYSTEM_COLLISION);
  while (br_query_next(query)) {
    BrEntity entity = query->current_entity;
    Body body = {
        .entity = entity,
        .position = br_query_get_component(query, BR_COMPONENT_POSITION),
        .collider = br_query_get_component(query, BR_COMPONENT_COLLIDER)};
    if (br_component_exists(registry, entity, BR_COMPONENT_VELOCITY))
      body.velocity = br_component_get(registry, BR_COMPONENT_VELOCITY, entity);

    body.collider->touching = 0;
    bodies[count++] = body;
  }
  return count;
}

void br_physics_update(BrPhysics *physics, BrRegistry *registry,
                       const BrTilemap *map, double delta_time) {
  assert(physics);
  assert(registry);
  br_physics_clear_hits(physics);

  move_entities(registry, delta_time);

  // The pointers in these are safe to keep, since no components are added or
  // removed before the end of this function.
  Body bodies[MAX_ENTITIES];
  int count = find_bodies(registry, bodies);

  for (int i = 0; i < count; i++) {
    if (bodies[i].collider->solid_mask == 0)
      continue;
    collide_with_bodies(physics, bodies, count, i, PASS_SOLID);
    // Last, so that another entity can't leave it stuck inside a wall.
    if (map)
      collide_with_tiles(physics, &bodies[i], map, PASS_SOLID);
  }

  // After everything has been pushed out, or something standing on the ground
  // would hit what is level with the ground next to it.
  for (int i = 0; i < count; i++) {
    if (bodies[i].collider->mask == 0)
      continue;
    collide_with_bodies(physics, bodies, count, i, PASS_HITS);
    if (map)
      collide_with_tiles(physics, &bodies[i], map, PASS_HITS);
  }
}
