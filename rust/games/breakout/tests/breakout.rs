use borka::prelude::*;
use borka::{Error, RgbaImage};
use breakout::{Assets, Ball, Brick, Paddle, SceneId, Score};

// Exact in binary, so rounding does not add up differently than in the C game.
const DELTA: f32 = 1.0 / 64.0;

fn started() -> App {
    let mut app = breakout::app();
    app.start().unwrap();
    app
}

fn in_level() -> App {
    let mut app = started();
    wait_for_prompt(&mut app);
    tap(&mut app, KeyCode::Enter);
    assert_eq!(scene(&app), SceneId::Level01);
    app
}

fn wait_for_prompt(app: &mut App) {
    for _ in 0..70 {
        app.step(DELTA);
    }
}

fn tap(app: &mut App, key: KeyCode) {
    app.press(key);
    app.release(key);
    // No time passes, so that the first frame of the scene is still to come.
    app.step(0.0);
}

fn scene(app: &App) -> SceneId {
    app.world().resource::<Scenes<SceneId>>().current().unwrap()
}

fn ball(app: &mut App) -> (Vec2, Vec2) {
    let mut balls = app
        .world_mut()
        .query_filtered::<(&Position, &Velocity), With<Ball>>();
    let (position, velocity) = balls.single(app.world()).unwrap();
    (position.0, velocity.0)
}

fn paddle_x(app: &mut App) -> f32 {
    let mut paddles = app.world_mut().query_filtered::<&Position, With<Paddle>>();
    paddles.single(app.world()).unwrap().0.x
}

fn throw_ball(app: &mut App, position: Vec2, velocity: Vec2) {
    let mut balls = app
        .world_mut()
        .query_filtered::<(&mut Position, &mut Velocity), With<Ball>>();
    let (mut ball_position, mut ball_velocity) = balls.single_mut(app.world_mut()).unwrap();
    ball_position.0 = position;
    ball_velocity.0 = velocity;
}

fn texts(app: &mut App) -> Vec<String> {
    let mut texts = app.world_mut().query::<&Text>();
    texts
        .iter(app.world())
        .map(|text| text.content.clone())
        .collect()
}

/// `None` without a GPU, unless `BORKA_REQUIRE_GPU` is set.
fn screenshot(app: &App) -> Option<RgbaImage> {
    match app.screenshot() {
        Err(Error::NoAdapter(_)) if std::env::var_os("BORKA_REQUIRE_GPU").is_none() => {
            eprintln!("No GPU, skipping the comparison of images");
            None
        }
        image => Some(image.unwrap()),
    }
}

fn assert_looks_like(app: &App, reference: &str) {
    let Some(actual) = screenshot(app) else {
        return;
    };
    let path = format!(
        "{}/tests/reference/{reference}.png",
        env!("CARGO_MANIFEST_DIR")
    );
    let expected = image::open(path).unwrap().into_rgba8();
    assert_eq!(actual.dimensions(), expected.dimensions());
    let wrong = actual
        .pixels()
        .zip(expected.pixels())
        .filter(|(actual, expected)| actual != expected)
        .count();
    assert_eq!(wrong, 0, "{wrong} pixels differ from {reference}.png");
}

#[test]
fn the_menu_ignores_keys_until_it_shows_its_prompt() {
    let mut app = started();
    app.step(DELTA);
    tap(&mut app, KeyCode::Enter);
    assert_eq!(scene(&app), SceneId::Start);
    assert!(texts(&mut app).is_empty());

    wait_for_prompt(&mut app);
    assert_eq!(texts(&mut app), ["PRESS ANY KEY TO START"]);
    tap(&mut app, KeyCode::Enter);
    assert_eq!(scene(&app), SceneId::Level01);
}

// A whole run, where the paddle follows the ball until it misses.
//
// The C game mixes f32 and f64 and has a less exact pi. Every bounce makes that
// difference larger, so the ball is put back where it should be after each
// comparison. What is left is then only what happened since the last one.
#[test]
fn plays_like_the_c_version() {
    const LAST_FRAME: u32 = 5237;

    let mut app = in_level();
    let mut recording = include_str!("reference/run.csv").lines().skip(1).peekable();
    let mut frame = 0;

    while let Some(line) = recording.peek() {
        let values: Vec<&str> = line.split(',').collect();
        let is_recorded = values[0] == frame.to_string();
        if is_recorded {
            for (name, key) in [("A", KeyCode::KeyA), ("D", KeyCode::KeyD)] {
                if values[1] == name {
                    app.press(key);
                } else {
                    app.release(key);
                }
            }
        }
        app.step(DELTA);

        // The C game shows the lost ball for one more frame.
        if frame == LAST_FRAME {
            break;
        }
        assert_eq!(scene(&app), SceneId::Level01, "ended at frame {frame}");
        if is_recorded {
            let expected: Vec<f32> = values[2..].iter().map(|v| v.parse().unwrap()).collect();
            let (position, velocity) = ball(&mut app);
            let actual = [
                position.x,
                position.y,
                velocity.x,
                velocity.y,
                paddle_x(&mut app),
                app.world().resource::<Score>().points as f32,
            ];
            for (actual, expected) in actual.iter().zip(&expected) {
                assert!(
                    (actual - expected).abs() < 0.005,
                    "frame {frame}: {actual:?}, expected {expected:?}"
                );
            }
            throw_ball(
                &mut app,
                vec2(expected[0], expected[1]),
                vec2(expected[2], expected[3]),
            );
            recording.next();
        }
        if [0, 210, 432, 633].contains(&frame) {
            assert_looks_like(&app, &frame.to_string());
        }
        frame += 1;
    }

    assert_eq!(frame, LAST_FRAME);
    assert_eq!(scene(&app), SceneId::GameOver);
    wait_for_prompt(&mut app);
    assert_looks_like(&app, "game_over");
}

#[test]
fn breaking_the_last_brick_wins() {
    let mut app = in_level();
    let mut bricks = app.world_mut().query_filtered::<Entity, With<Brick>>();
    let bricks: Vec<_> = bricks.iter(app.world()).collect();
    assert_eq!(bricks.len(), 68);
    for &brick in &bricks[1..] {
        app.world_mut().despawn(brick);
    }

    // Right below the first brick, on its way up.
    throw_ball(&mut app, vec2(12.0, 41.0), vec2(0.0, -120.0));
    app.step(DELTA);
    assert_eq!(scene(&app), SceneId::GameOver);
    assert_eq!(texts(&mut app), ["YOU WIN", "SCORE 1", "BEST 1"]);
}

#[test]
fn the_best_score_is_kept_between_runs() {
    let mut app = in_level();
    app.world_mut().resource_mut::<Score>().points = 7;
    throw_ball(&mut app, vec2(10.0, 178.0), vec2(0.0, 60.0));
    app.step(DELTA);
    assert_eq!(texts(&mut app), ["GAME OVER", "SCORE 7", "BEST 7"]);

    wait_for_prompt(&mut app);
    tap(&mut app, KeyCode::Enter);
    assert_eq!(app.world().resource::<Score>().points, 0);
    throw_ball(&mut app, vec2(10.0, 178.0), vec2(0.0, 60.0));
    app.step(DELTA);
    assert_eq!(texts(&mut app), ["GAME OVER", "SCORE 0", "BEST 7"]);
}

#[test]
fn pausing_stops_the_ball() {
    let mut app = in_level();
    app.step(DELTA);
    tap(&mut app, KeyCode::Space);
    let before = ball(&mut app);
    for _ in 0..10 {
        app.step(DELTA);
    }
    assert_eq!(ball(&mut app), before);

    tap(&mut app, KeyCode::Space);
    app.step(DELTA);
    assert_ne!(ball(&mut app), before);
}

#[test]
fn leaving_a_paused_level_resumes_time() {
    let mut app = in_level();
    tap(&mut app, KeyCode::Space);
    app.execute("scene start").unwrap();
    app.step(DELTA);
    wait_for_prompt(&mut app);
    assert_eq!(texts(&mut app), ["PRESS ANY KEY TO START"]);
}

#[test]
fn hits_make_a_sound_and_scenes_share_music() {
    let app = started();
    let music = |app: &App| app.world().resource::<Audio>().current_music();
    let menu_music = app.world().resource::<Assets>().menu_music;
    assert_eq!(music(&app), Some(menu_music));

    let mut app = in_level();
    let assets = app.world().resource::<Assets>();
    let (level_music, wall_hit) = (assets.level_music, assets.wall_hit);
    assert_eq!(music(&app), Some(level_music));

    throw_ball(&mut app, vec2(0.0, 100.0), vec2(-60.0, 0.0));
    app.step(DELTA);
    let messages = app.world().resource::<Messages<PlaySound>>();
    let mut cursor = messages.get_cursor();
    let played: Vec<_> = cursor.read(messages).map(|message| message.sound).collect();
    assert_eq!(played, [wall_hit]);
}
