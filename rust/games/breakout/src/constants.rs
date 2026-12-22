use borka::prelude::*;

pub const GAME_SIZE: UVec2 = uvec2(320, 180);

// The files are normalised to the same peak, so these only set the balance: the
// music sits well back, leaving room for hits on top of it.
pub const MUSIC_VOLUME: f32 = 0.3;
pub const SFX_VOLUME: f32 = 0.7;

pub mod layer {
    pub const BACKGROUND: i32 = 0;
    /// Effects behind the world, such as the ball trail.
    pub const BEHIND: i32 = 1;
    pub const WORLD: i32 = 2;
    pub const UI: i32 = 3;
}
