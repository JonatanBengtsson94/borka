#ifndef SYSTEMS_H
#define SYSTEMS_H

#include "borka.h"
#include "game.h"

void system_input(BrRegistry *registry, BrEvent event);
// What happens to the player from what they hit this frame. Destroys what they
// pick up.
void system_player_hits(BrRegistry *registry, const BrPhysics *physics,
                        Powerups *powerups);
void system_player_actions(BrRegistry *registry, const Powerups *powerups);
void system_gravity(BrRegistry *registry, double delta_time);
// Keeps the player in the middle of the screen, but never goes below
// CAMERA_MAX_Y. Does nothing in scenes without a camera.
void system_camera(BrRegistry *registry);
// Picks what the player's animator plays from how they move.
void system_animation_select(BrRegistry *registry,
                             const Animations *animations);

extern BrSystemId SYSTEM_PLAYER_ACTIONS;
extern BrSystemId SYSTEM_INPUT;
extern BrSystemId SYSTEM_GRAVITY;
extern BrSystemId SYSTEM_CAMERA;
extern BrSystemId SYSTEM_ANIMATION_SELECT;

bool systems_register(BrRegistry *registry);

#endif // SYSTEMS_H
