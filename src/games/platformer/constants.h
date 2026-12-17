#ifndef CONSTANTS_H
#define CONSTANTS_H

#define MAX_FPS 500

// Game size
#define GAME_WIDTH 256
#define GAME_HEIGHT 240

#define TILE_SIZE 16

// Player stats
#define BASE_SPEED 100
#define JUMP_POWER 250
#define PLAYER_WIDTH 16
#define PLAYER_HEIGHT 32

// Player animations
#define PLAYER_FRAME_SIZE 48 // Width and height of a sprite sheet cell
#define PLAYER_IDLE_FRAMES 6
#define PLAYER_IDLE_FRAME_TIME 0.15f
#define PLAYER_RUN_FRAMES 8
#define PLAYER_RUN_FRAME_TIME 0.08f
#define PLAYER_JUMP_FRAMES 4
#define PLAYER_JUMP_FRAME_TIME 0.08f
#define PLAYER_FALL_FRAMES 4
#define PLAYER_FALL_FRAME_TIME 0.1f

// Phyiscs
#define GRAVITY 600
#define MAX_FALL_SPEED 300

#endif // CONSTANTS_H
