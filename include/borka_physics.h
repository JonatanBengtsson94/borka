#ifndef BORKA_PHYSICS_H
#define BORKA_PHYSICS_H

#include "borka_ecs.h"
#include <stdint.h>

/**
 * @brief An entity hit something this frame.
 */
typedef struct {
  BrEntity entity; /**< The one whose BrCollider has the layer in its mask. */
  BrEntity other;  /**< What it hit, or BR_INVALID_ENTITY if it was a tile. */
  uint8_t layer;   /**< Layer of what it hit. */
} BrHit;

/**
 * @brief Opaque physics handle.
 *
 * br_app_update() moves entities and finds out what they hit, before the game's
 * own update. The game can then react to it, and decide how things move next by
 * changing their BrVelocity:
 *
 * 1. Every entity with a BrVelocity and a BrPosition is moved.
 * 2. Those with a BrCollider are pushed out of what is solid to them, both
 *    other entities and tiles.
 * 3. The hits are collected.
 *
 * None of this happens while the paused field of the BrApp is set.
 *
 * Things that move further than their own size in one frame can pass through
 * others.
 *
 * Created and owned by the BrApp.
 */
typedef struct BrPhysics BrPhysics;

/**
 * @brief Returns what was hit this frame.
 *
 * @code
 * int count;
 * const BrHit *hits = br_physics_get_hits(app->physics, &count);
 * for (int i = 0; i < count; i++) {
 *   if (hits[i].layer == LAYER_COIN)
 *     coin_collect(game, hits[i].other);
 * }
 * @endcode
 *
 * Something that is hit for several frames is in the list every frame. Tiles on
 * the same layer count as one hit, however many there are.
 *
 * The same entity can be part of several hits. If that can happen to one that
 * the game destroys, wait with destroying it until all hits are handled. A new
 * entity can get the id of a destroyed one, so a later hit could otherwise be
 * about the wrong entity.
 *
 * @param physics Physics to ask. Must not be NULL.
 * @param out_count Set to the number of hits. Must not be NULL.
 * @return The hits. Valid until the next br_app_update(), or until the scene is
 * switched.
 */
const BrHit *br_physics_get_hits(const BrPhysics *physics, int *out_count);

#endif // BORKA_PHYSICS_H
