#ifndef SYSTEMS_H
#define SYSTEMS_H

#include "borka.h"
#include "game.h"

void system_input(BrRegistry *registry, BrEvent event);
void system_movement(BrRegistry *registry, double delta_time);
void system_player_actions(BrRegistry *registry);
void system_gravity(BrRegistry *registry, double delta_time);
// The map is NULL in scenes without tiles.
void system_collision_detection(BrRegistry *registry, const BrTilemap *map);
// Keeps the player in the middle of the screen. Has to run after everything
// that moves them, or the camera lags a frame behind. Does nothing in scenes
// without a camera.
void system_camera(BrRegistry *registry);
void system_animation_select(BrRegistry *registry);
void system_animation(BrRegistry *registry, double delta_time);

extern BrSystemId SYSTEM_PLAYER_ACTIONS;
extern BrSystemId SYSTEM_INPUT;
extern BrSystemId SYSTEM_MOVEMENT;
extern BrSystemId SYSTEM_GRAVITY;
extern BrSystemId SYSTEM_COLLISION_DETECTION;
extern BrSystemId SYSTEM_CAMERA;
extern BrSystemId SYSTEM_ANIMATION;
extern BrSystemId SYSTEM_ANIMATION_SELECT;

bool systems_register(BrRegistry *registry);

#endif // SYSTEMS_H
