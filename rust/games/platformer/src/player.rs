use crate::constants::{GAME_SIZE, layer};
use crate::variables::{BASE_SPEED, JUMP_POWER};
use crate::{Assets, Body};
use borka::prelude::*;

#[derive(Component, Debug, Default)]
pub struct Player {
    // Set by pressing jump and used up by jumping, so that a press just before
    // landing counts, but holding the key does not keep jumping.
    wants_to_jump: bool,
}

/// The way an entity is turned. Not the same as the way it moves, which can
/// differ, for example when it is knocked back.
#[derive(Component, Debug, Default)]
pub struct Facing {
    pub left: bool,
}

pub fn spawn(mut commands: Commands, assets: Res<Assets>) {
    let idle = &assets.player.idle;
    commands.spawn((
        Player::default(),
        Position(GAME_SIZE.as_vec2() / 2.0),
        Body {
            size: vec2(16.0, 32.0),
            grounded: false,
        },
        Facing::default(),
        Sprite {
            offset: idle.first().offset,
            ..Sprite::new(idle.first().region, layer::WORLD)
        },
        Animator::new(idle),
    ));
}

pub fn act(
    input: Res<Input>,
    vars: Res<Vars>,
    mut players: Query<(&mut Player, &mut Velocity, &mut Facing, &Body)>,
) {
    for (mut player, mut velocity, mut facing, body) in &mut players {
        let direction = input.axis(KeyCode::KeyA, KeyCode::KeyD);
        velocity.0.x = direction * vars.get(&BASE_SPEED);
        if direction != 0.0 {
            facing.left = direction < 0.0;
        }

        if input.just_pressed(KeyCode::Space) {
            player.wants_to_jump = true;
        }
        if player.wants_to_jump && body.grounded {
            trace!("Player jumped");
            velocity.0.y = -vars.get(&JUMP_POWER);
            player.wants_to_jump = false;
        }
        if !input.pressed(KeyCode::Space) {
            player.wants_to_jump = false;
        }
    }
}

pub fn select_animation(
    assets: Res<Assets>,
    mut players: Query<(&Velocity, &Body, &Facing, &mut Animator, &mut Sprite), With<Player>>,
) {
    for (velocity, body, facing, mut animator, mut sprite) in &mut players {
        // Sprites are drawn facing right.
        sprite.flip_x = facing.left;

        let next = if !body.grounded && velocity.0.y < 0.0 {
            &assets.player.jump
        } else if !body.grounded {
            &assets.player.fall
        } else if velocity.0.x != 0.0 {
            &assets.player.run
        } else {
            &assets.player.idle
        };
        if !animator.is_playing(next) {
            animator.play(next);
        }
    }
}
