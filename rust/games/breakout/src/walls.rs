use crate::collision::{Collider, Surface};
use crate::constants::GAME_SIZE;
use borka::prelude::*;

/// Surrounds the screen, just out of view.
pub fn spawn(mut commands: Commands) {
    let Vec2 {
        x: width,
        y: height,
    } = GAME_SIZE.as_vec2();
    let mut spawn = |position: Vec2, size: Vec2, surface| {
        commands.spawn((Position(position), Collider { size, surface }));
    };
    spawn(vec2(0.0, 0.0), vec2(1.0, height), Surface::Wall);
    spawn(vec2(width, 0.0), vec2(1.0, height), Surface::Wall);
    spawn(vec2(0.0, -1.0), vec2(width, 1.0), Surface::Wall);
    spawn(vec2(0.0, height), vec2(width, 1.0), Surface::Floor);
}
