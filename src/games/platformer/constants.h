#ifndef CONSTANTS_H
#define CONSTANTS_H

// Game size
#define GAME_WIDTH 256
#define GAME_HEIGHT 240

// Keeps what is below the lava off screen. The y axis points down, so this is
// the lowest the camera can be.
#define CAMERA_MAX_Y 0

#define TILE_SIZE 16
#define TILE_TYPE_COUNT 2
#define LAVA_FRAME_TIME 0.15f

#define CAVE_LAYER_COUNT 4

// Player size
#define PLAYER_WIDTH 16
#define PLAYER_HEIGHT 32

#define POWERUP_PICKUP_SIZE 16 // Width and height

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

#endif // CONSTANTS_H
