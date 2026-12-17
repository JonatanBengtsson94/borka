#include "borka.h"
#include "borka_ecs.h"
#include "components/components.h"
#include "constants.h"
#include "systems.h"
#include <math.h>

typedef enum {
  SIDE_LEFT = 1 << 0,
  SIDE_RIGHT = 1 << 1,
  SIDE_TOP = 1 << 2,
  SIDE_BOTTOM = 1 << 3,
  SIDE_ALL = SIDE_LEFT | SIDE_RIGHT | SIDE_TOP | SIDE_BOTTOM,
} Side;

// An entity, or a tile standing in as one.
typedef struct {
  BrEntity entity; // BR_INVALID_ENTITY for a tile.
  Position *pos;
  Collider *col;
  // Sides that others can be pushed out through. A side covered by a solid
  // neighbour is closed, since it would only push them into the neighbour.
  // Without this, walls and floors made of tiles have seams to get caught on.
  uint8_t open_sides;
} Collidable;

static bool check_aabb(Position *posA, Collider *colA, Position *posB,
                       Collider *colB) {
  return (posA->x < posB->x + colB->size.x &&
          posA->x + colA->size.x > posB->x &&
          posA->y < posB->y + colB->size.y && posA->y + colA->size.y > posB->y);
}

// Pushes self out of other through the nearest open side and stops any velocity
// going into it.
static void resolve_solid(BrRegistry *registry, Collidable self,
                          Collidable other) {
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
  bool can_push_x = other.open_sides & SIDE_RIGHT;
  if (left < right) {
    push_x = -left;
    can_push_x = other.open_sides & SIDE_LEFT;
  }

  float push_y = down;
  bool can_push_y = other.open_sides & SIDE_BOTTOM;
  if (up < down) {
    push_y = -up;
    can_push_y = other.open_sides & SIDE_TOP;
  }

  // Self also overlaps the tiles covering those sides, and they push it out.
  if (!can_push_x && !can_push_y)
    return;

  if (can_push_y && (!can_push_x || fabsf(push_y) <= fabsf(push_x))) {
    self.pos->y += push_y;
    if (push_y < 0)
      body->grounded = true;
    if (vel->vy * push_y < 0)
      vel->vy = 0;
    BR_LOG_TRACE("Pushed %u by %.3f on y", self.entity, push_y);
  } else {
    self.pos->x += push_x;
    if (vel->vx * push_x < 0)
      vel->vx = 0;
    BR_LOG_TRACE("Pushed %u by %.3f on x", self.entity, push_x);
  }
}

static void handle_collision(BrRegistry *registry, Collidable self,
                             Collidable other) {
  switch (other.col->layer) {
  case LAYER_TERRAIN:
    resolve_solid(registry, self, other);
    break;
  case LAYER_DEATHZONE:
    BR_LOG_TRACE("%u is in a deathzone", self.entity);
    // TODO: Kill player
    break;
  }
}

static uint8_t find_open_sides(const TileGrid *grid, int x, int y) {
  uint8_t open_sides = 0;
  if (tile_grid_get_type(grid, x - 1, y)->layer != LAYER_TERRAIN)
    open_sides |= SIDE_LEFT;
  if (tile_grid_get_type(grid, x + 1, y)->layer != LAYER_TERRAIN)
    open_sides |= SIDE_RIGHT;
  if (tile_grid_get_type(grid, x, y - 1)->layer != LAYER_TERRAIN)
    open_sides |= SIDE_TOP;
  if (tile_grid_get_type(grid, x, y + 1)->layer != LAYER_TERRAIN)
    open_sides |= SIDE_BOTTOM;
  return open_sides;
}

static void collide_with_tile_grid(BrRegistry *registry, Collidable self,
                                   const TileGrid *grid,
                                   const Position *origin) {
  float left = self.pos->x - origin->x;
  float top = self.pos->y - origin->y;

  // Rounding towards zero can include a tile too many, which check_aabb rules
  // out.
  int min_x = br_int_max((int)(left / TILE_SIZE), 0);
  int min_y = br_int_max((int)(top / TILE_SIZE), 0);
  int max_x = br_int_min((int)((left + self.col->size.x) / TILE_SIZE),
                         grid->size.x - 1);
  int max_y = br_int_min((int)((top + self.col->size.y) / TILE_SIZE),
                         grid->size.y - 1);

  for (int y = min_y; y <= max_y; y++) {
    for (int x = min_x; x <= max_x; x++) {
      uint8_t layer = tile_grid_get_type(grid, x, y)->layer;
      if ((self.col->mask & layer) == 0)
        continue;

      Position pos = {origin->x + x * TILE_SIZE, origin->y + y * TILE_SIZE};
      Collider col = {.size = {TILE_SIZE, TILE_SIZE}, .layer = layer};
      if (!check_aabb(self.pos, self.col, &pos, &col))
        continue;

      BR_LOG_TRACE("%u has collided with tile (%d, %d)", self.entity, x, y);
      Collidable tile = {.entity = BR_INVALID_ENTITY,
                         .pos = &pos,
                         .col = &col,
                         .open_sides = find_open_sides(grid, x, y)};
      handle_collision(registry, self, tile);
    }
  }
}

void system_collision_detection(BrRegistry *registry) {
  assert(registry);

  Collidable collidables[MAX_ENTITIES];
  int count = 0;

  BrQuery *query = br_query_begin(registry, SYSTEM_COLLISION_DETECTION);
  while (br_query_next(query)) {
    Position *pos = br_query_get_component(query, COMPONENT_POSITION);
    Collider *col = br_query_get_component(query, COMPONENT_COLLIDER);

    assert(pos);
    assert(col);

    collidables[count++] = (Collidable){.entity = query->current_entity,
                                        .pos = pos,
                                        .col = col,
                                        .open_sides = SIDE_ALL};
  }

  query = br_query_begin(registry, SYSTEM_COLLISION_TILEMAP);
  while (br_query_next(query)) {
    Tilemap *t = br_query_get_component(query, COMPONENT_TILEMAP);
    Position *origin = br_query_get_component(query, COMPONENT_POSITION);

    assert(t);
    assert(t->grid);
    assert(origin);

    for (int i = 0; i < count; ++i)
      collide_with_tile_grid(registry, collidables[i], t->grid, origin);
  }

  for (int i = 0; i < count; ++i) {
    for (int j = i + 1; j < count; ++j) {
      Collidable a = collidables[i];
      Collidable b = collidables[j];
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
