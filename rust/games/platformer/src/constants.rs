use borka::prelude::*;

pub const GAME_SIZE: UVec2 = uvec2(256, 240);
pub const TILE_SIZE: i32 = 16;

pub mod layer {
    pub const TERRAIN: i32 = 1;
    pub const WORLD: i32 = 2;
    pub const UI: i32 = 4;
}
