use borka::prelude::*;

pub const GRAVITY: Var<f32> = Var {
    name: "gravity",
    description: "Downward acceleration in px/s^2",
    default: 600.0,
    min: 0.0,
    max: 5000.0,
};
pub const MAX_FALL_SPEED: Var<f32> = Var {
    name: "max_fall_speed",
    description: "Fastest fall in px/s",
    default: 300.0,
    min: 0.0,
    max: 2000.0,
};
pub const JUMP_POWER: Var<f32> = Var {
    name: "jump_power",
    description: "Upward speed of a jump in px/s",
    default: 250.0,
    min: 0.0,
    max: 2000.0,
};
pub const BASE_SPEED: Var<f32> = Var {
    name: "base_speed",
    description: "Player walking speed in px/s",
    default: 100.0,
    min: 0.0,
    max: 1000.0,
};

pub fn add(app: &mut App) {
    app.add_var(GRAVITY)
        .add_var(MAX_FALL_SPEED)
        .add_var(JUMP_POWER)
        .add_var(BASE_SPEED);
}
