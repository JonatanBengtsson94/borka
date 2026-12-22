use crate::ball::{self, Bounce};
use crate::camera::Camera;
use crate::constants::SFX_VOLUME;
use crate::{Assets, Ball, Brick, Paddle, SceneId, Score, bricks};
use borka::prelude::*;

/// Something the ball can hit, with its top left corner at the entity's
/// position.
#[derive(Component, Debug)]
pub struct Collider {
    pub size: Vec2,
    pub surface: Surface,
}

/// In the order that hits are handled when there are several in a frame.
#[derive(Clone, Copy, Debug, PartialEq, Eq, PartialOrd, Ord)]
pub enum Surface {
    Paddle,
    Wall,
    Floor,
    Brick,
}

type BallParts = (
    &'static mut Position,
    &'static mut Velocity,
    &'static mut Animator,
);

#[expect(clippy::too_many_arguments, reason = "a hit affects many things")]
pub fn collide(
    mut commands: Commands,
    assets: Res<Assets>,
    ball: Single<BallParts, With<Ball>>,
    mut paddle: Single<&mut Animator, (With<Paddle>, Without<Ball>)>,
    obstacles: Query<(Entity, &Position, &Collider), Without<Ball>>,
    bricks: Query<&Brick>,
    mut score: ResMut<Score>,
    mut camera: ResMut<Camera>,
    mut sounds: MessageWriter<PlaySound>,
    mut scenes: ResMut<Scenes<SceneId>>,
) {
    let (mut position, mut velocity, mut animator) = ball.into_inner();

    // Found before any is handled, since that moves the ball. Bricks right next
    // to each other are then hit together.
    let bounds = ball::bounds(&position);
    let mut hits: Vec<_> = obstacles
        .iter()
        .map(|(entity, position, collider)| {
            let obstacle = Aabb::new(position.0, collider.size);
            (entity, collider.surface, obstacle)
        })
        .filter(|(_, _, obstacle)| bounds.overlaps(obstacle))
        .collect();
    hits.sort_by_key(|&(_, surface, _)| surface);

    let mut bricks_left = bricks.iter().len();
    for (entity, surface, obstacle) in hits {
        trace!("Ball hit {surface:?} {entity}");
        let (bounce, sound) = match surface {
            Surface::Paddle => {
                ball::bounce_off_paddle(&mut position, &mut velocity, &obstacle);
                paddle.play(&assets.paddle_recoil);
                (Some(Bounce::Vertical), assets.paddle_hit)
            }
            Surface::Wall => {
                let bounce = ball::bounce_off(&mut position, &mut velocity, &obstacle);
                (bounce, assets.wall_hit)
            }
            Surface::Brick => {
                let bounce = ball::bounce_off(&mut position, &mut velocity, &obstacle);
                let brick = bricks.get(entity).expect("a brick surface is on a brick");
                bricks::smash(&mut commands, &assets, entity, *brick, obstacle.min);
                camera.shake();
                score.points += 1;
                bricks_left -= 1;
                if bricks_left == 0 {
                    info!("Game is won");
                    score.won = true;
                    scenes.load(SceneId::GameOver);
                }
                (bounce, assets.brick_hit)
            }
            Surface::Floor => {
                info!("Game is lost");
                scenes.load(SceneId::GameOver);
                continue;
            }
        };

        match bounce {
            Some(Bounce::Vertical) => animator.play(&assets.ball_squash_vertical),
            Some(Bounce::Horizontal) => animator.play(&assets.ball_squash_horizontal),
            None => {}
        }
        sounds.write(PlaySound {
            sound,
            volume: SFX_VOLUME,
        });
    }
}
