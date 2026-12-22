use crate::Assets;
use crate::constants::{GAME_SIZE, layer};
use borka::prelude::*;

pub const TRAIL_LENGTH: usize = 3;

const SIZE: Vec2 = vec2(8.0, 8.0);
const START_SPEED: f32 = 60.0;
// Added to the vertical speed every time it bounces up or down, in px/s.
const SPEEDUP: f32 = 5.0;
// Degrees from straight up, when hitting the very edge of the paddle.
const MAX_PADDLE_ANGLE: f32 = 60.0;

// Each segment shows where the ball was this many seconds before the previous
// one, so the trail stretches as the ball speeds up.
const TRAIL_STEP_TIME: f32 = 0.03;
const TRAIL_POINT_SPACING: f32 = 2.0;
// The path covers at least (TRAIL_POINTS - 1) * TRAIL_POINT_SPACING = 30
// pixels, enough for the last segment up to about 330 px/s. Beyond that the
// trail stops growing and bunches up at its end.
const TRAIL_POINTS: usize = 16;

#[derive(Component, Debug)]
pub struct Ball;

/// Afterimages following the ball along the path it took.
#[derive(Component, Debug)]
pub struct Trail {
    segments: [Entity; TRAIL_LENGTH],
    // Where the middle of the ball has been, newest first.
    points: [Vec2; TRAIL_POINTS],
}

/// How the ball bounced, which decides how it is squashed.
#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub enum Bounce {
    Horizontal,
    Vertical,
}

pub fn spawn(mut commands: Commands, assets: Res<Assets>) {
    let position = Position(GAME_SIZE.as_vec2() / 2.0);
    // The segments start hidden behind the ball, until it has moved.
    let center = bounds(&position).center();
    let segments = assets.trail.map(|region| {
        commands
            .spawn((Position(center), Sprite::new(region, layer::BEHIND)))
            .id()
    });

    commands.spawn((
        Ball,
        position,
        Velocity(vec2(0.0, START_SPEED)),
        Sprite::new(assets.ball, layer::WORLD),
        // Rests on the round ball until it bounces.
        Animator::at_end(&assets.ball_squash_vertical),
        Trail {
            segments,
            points: [center; TRAIL_POINTS],
        },
    ));
}

pub fn bounds(position: &Position) -> Aabb {
    Aabb::new(position.0, SIZE)
}

/// Sends the ball away from the middle of the paddle, at a wider angle the
/// further out it hit.
pub fn bounce_off_paddle(position: &mut Position, velocity: &mut Velocity, paddle: &Aabb) {
    let distance = bounds(position).center().x - paddle.center().x;
    let max_distance = (paddle.size.x + SIZE.x) / 2.0;
    let angle = (distance / max_distance * MAX_PADDLE_ANGLE).to_radians();

    if velocity.0.y > 0.0 {
        position.0.y = paddle.min.y - SIZE.y;
    } else {
        position.0.y = paddle.max().y;
    }
    velocity.0 = velocity.0.length() * vec2(angle.sin(), -angle.cos());
}

/// Pushes the ball the shortest way out of an obstacle, and turns it around.
///
/// Returns `None` if it was already moving away, and so did not bounce.
pub fn bounce_off(
    position: &mut Position,
    velocity: &mut Velocity,
    obstacle: &Aabb,
) -> Option<Bounce> {
    let distance = bounds(position).center() - obstacle.center();
    let overlap = (SIZE + obstacle.size) / 2.0 - distance.abs();
    // The way out, as 1 or -1 on each axis.
    let away = Vec2::select(distance.cmpgt(Vec2::ZERO), Vec2::ONE, Vec2::NEG_ONE);

    if overlap.x < overlap.y {
        position.0.x += overlap.x * away.x;
        if velocity.0.x * away.x >= 0.0 {
            return None;
        }
        velocity.0.x = -velocity.0.x;
        Some(Bounce::Horizontal)
    } else {
        position.0.y += overlap.y * away.y;
        if velocity.0.y * away.y >= 0.0 {
            return None;
        }
        velocity.0.y = -velocity.0.y + SPEEDUP * away.y;
        Some(Bounce::Vertical)
    }
}

pub fn update_trail(
    mut balls: Query<(&Position, &Velocity, &mut Trail)>,
    mut segments: Query<(&mut Position, &Sprite), Without<Trail>>,
) {
    for (position, velocity, mut trail) in &mut balls {
        let center = bounds(position).center();
        if center.distance_squared(trail.points[0]) >= TRAIL_POINT_SPACING * TRAIL_POINT_SPACING {
            trail.points.rotate_right(1);
            trail.points[0] = center;
        }

        let mut distance = 0.0;
        for segment in trail.segments {
            distance += velocity.0.length() * TRAIL_STEP_TIME;
            if let Ok((mut position, sprite)) = segments.get_mut(segment) {
                let middle = sprite.region.size().as_vec2() / 2.0;
                position.0 = point_behind(center, &trail.points, distance) - middle;
            }
        }
    }
}

/// The point a distance back along a path. If the path is shorter, as right
/// after spawning, it is the end of the path.
fn point_behind(center: Vec2, points: &[Vec2], mut distance: f32) -> Vec2 {
    let mut from = center;
    for &point in points {
        let length = from.distance(point);
        if length > 0.0 && length >= distance {
            return from.lerp(point, distance / length);
        }
        distance -= length;
        from = point;
    }
    from
}

#[cfg(test)]
mod tests {
    use super::*;

    const WALL: Aabb = Aabb::new(vec2(100.0, 100.0), vec2(20.0, 20.0));

    fn bounce(position: Vec2, velocity: Vec2) -> (Vec2, Vec2, Option<Bounce>) {
        let mut position = Position(position);
        let mut velocity = Velocity(velocity);
        let bounce = bounce_off(&mut position, &mut velocity, &WALL);
        (position.0, velocity.0, bounce)
    }

    #[test]
    fn bounces_back_and_speeds_up_vertically() {
        let (position, velocity, how) = bounce(vec2(106.0, 94.0), vec2(30.0, 60.0));
        assert_eq!(position, vec2(106.0, 92.0));
        assert_eq!(velocity, vec2(30.0, -65.0));
        assert_eq!(how, Some(Bounce::Vertical));

        let (position, velocity, how) = bounce(vec2(119.0, 106.0), vec2(-30.0, 60.0));
        assert_eq!(position, vec2(120.0, 106.0));
        assert_eq!(velocity, vec2(30.0, 60.0));
        assert_eq!(how, Some(Bounce::Horizontal));
    }

    #[test]
    fn does_not_turn_around_when_already_leaving() {
        let (position, velocity, how) = bounce(vec2(106.0, 94.0), vec2(30.0, -60.0));
        assert_eq!(position, vec2(106.0, 92.0));
        assert_eq!(velocity, vec2(30.0, -60.0));
        assert_eq!(how, None);
    }

    #[test]
    fn the_paddle_steers_the_ball_without_changing_its_speed() {
        let paddle = Aabb::new(vec2(100.0, 170.0), vec2(32.0, 1.0));
        for (x, direction) in [(97.0, -1.0), (112.0, 0.0), (127.0, 1.0)] {
            let mut position = Position::new(x, 165.0);
            let mut velocity = Velocity(vec2(30.0, 40.0));
            bounce_off_paddle(&mut position, &mut velocity, &paddle);
            assert_eq!(position.0.y, 162.0);
            assert!((velocity.0.length() - 50.0).abs() < 0.001);
            assert!(velocity.0.y < 0.0);
            assert_eq!(
                velocity.0.x.signum() * f32::from(velocity.0.x.abs() > 0.01),
                direction
            );
        }
    }

    #[test]
    fn follows_the_path_around_corners() {
        let points = [vec2(10.0, 0.0), vec2(10.0, 10.0)];
        let start = vec2(0.0, 0.0);
        assert_eq!(point_behind(start, &points, 5.0), vec2(5.0, 0.0));
        assert_eq!(point_behind(start, &points, 14.0), vec2(10.0, 4.0));
        assert_eq!(point_behind(start, &points, 99.0), vec2(10.0, 10.0));
    }
}
