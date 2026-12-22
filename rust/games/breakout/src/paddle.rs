use crate::Assets;
use crate::collision::{Collider, Surface};
use crate::constants::{GAME_SIZE, layer};
use borka::prelude::*;

const SPEED: f32 = 220.0;

#[derive(Component, Debug)]
pub struct Paddle;

pub fn spawn(mut commands: Commands, assets: Res<Assets>) {
    let game_size = GAME_SIZE.as_vec2();
    commands.spawn((
        Paddle,
        Position::new(game_size.x / 2.0, game_size.y - 10.0),
        Velocity::default(),
        Collider {
            // Only the top edge, so the ball cannot hit the side of the paddle.
            size: vec2(assets.paddle.size().x as f32, 1.0),
            surface: Surface::Paddle,
        },
        Sprite::new(assets.paddle, layer::WORLD),
        // Rests on the undipped frame until the ball hits it.
        Animator::at_end(&assets.paddle_recoil),
    ));
}

pub fn steer(
    input: Res<Input>,
    paddle: Single<(&mut Position, &mut Velocity, &Collider), With<Paddle>>,
) {
    let (mut position, mut velocity, collider) = paddle.into_inner();
    velocity.0.x = input.axis(KeyCode::KeyA, KeyCode::KeyD) * SPEED;
    position.0.x = position
        .0
        .x
        .clamp(0.0, GAME_SIZE.x as f32 - collider.size.x);
}
