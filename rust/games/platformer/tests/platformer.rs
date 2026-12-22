use borka::prelude::*;
use borka::{Error, RgbaImage};
use platformer::{Body, Player, SceneId};

// Exact in binary, so rounding does not add up differently than in the C game.
const DELTA: f32 = 1.0 / 64.0;

fn started() -> App {
    let mut app = platformer::app();
    app.start().unwrap();
    app
}

fn in_sandbox() -> App {
    let mut app = started();
    tap(&mut app, KeyCode::Space);
    app
}

fn tap(app: &mut App, key: KeyCode) {
    app.press(key);
    app.release(key);
    // No time passes, so that the first frame of the scene is still to come.
    app.step(0.0);
}

fn player(app: &mut App) -> (Vec2, Vec2, bool) {
    let mut players = app
        .world_mut()
        .query_filtered::<(&Position, &Velocity, &Body), With<Player>>();
    let (position, velocity, body) = players.single(app.world()).unwrap();
    (position.0, velocity.0, body.grounded)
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
fn starts_in_the_menu_and_waits_for_a_key() {
    let mut app = started();
    for _ in 0..100 {
        app.step(DELTA);
    }
    let scene = |app: &App| app.world().resource::<Scenes<SceneId>>().current();
    assert_eq!(scene(&app), Some(SceneId::MainMenu));
    assert_looks_like(&app, "menu");

    tap(&mut app, KeyCode::Enter);
    assert_eq!(scene(&app), Some(SceneId::Sandbox));
}

#[test]
fn starting_with_the_jump_key_does_not_jump() {
    let mut app = started();
    app.press(KeyCode::Space);
    for _ in 0..200 {
        app.step(DELTA);
        if app.world().resource::<Scenes<SceneId>>().current() == Some(SceneId::Sandbox) {
            assert!(player(&mut app).1.y >= 0.0);
        }
    }
    assert!(player(&mut app).2, "the player never landed");
}

#[test]
fn holding_jump_only_jumps_once() {
    let mut app = in_sandbox();
    let mut jumps = 0;
    let mut was_rising = false;
    for frame in 0..400 {
        if frame == 100 {
            app.press(KeyCode::Space);
        }
        app.step(DELTA);
        let rising = player(&mut app).1.y < 0.0;
        jumps += u32::from(rising && !was_rising);
        was_rising = rising;
    }
    assert_eq!(jumps, 1);
}

// The recording has the player land, run, jump, jump against its running
// direction, and fall off the right edge through the deathzone.
#[test]
fn plays_like_the_c_version() {
    let mut recording = include_str!("reference/run.csv").lines().skip(1).peekable();
    let mut app = in_sandbox();
    let mut compared = 0;

    for frame in 0..600 {
        match frame {
            64 | 340 => app.press(KeyCode::KeyD),
            90 | 260 => app.press(KeyCode::Space),
            120 | 262 => app.release(KeyCode::Space),
            130 => app.release(KeyCode::KeyD),
            135 => app.press(KeyCode::KeyA),
            330 => app.release(KeyCode::KeyA),
            _ => {}
        }
        app.step(DELTA);

        if [0, 50, 80, 100, 118, 200, 280].contains(&frame) {
            assert_looks_like(&app, &frame.to_string());
        }

        let line = recording.peek().unwrap_or(&"").to_string();
        let values: Vec<f32> = line.split(',').filter_map(|v| v.parse().ok()).collect();
        if values.first() != Some(&(frame as f32)) {
            continue;
        }
        recording.next();
        compared += 1;

        let (position, velocity, grounded) = player(&mut app);
        let expected = (vec2(values[1], values[2]), vec2(values[3], values[4]));
        assert!(
            position.abs_diff_eq(expected.0, 0.01) && velocity.abs_diff_eq(expected.1, 0.01),
            "frame {frame}: at {position} moving {velocity}, expected {expected:?}"
        );
        assert_eq!(grounded, values[5] == 1.0, "frame {frame}");
    }
    assert_eq!(compared, 150);
}

#[test]
fn variables_can_be_changed_from_the_console() {
    let mut app = in_sandbox();
    app.execute("var gravity=0").unwrap();
    for _ in 0..50 {
        app.step(DELTA);
    }
    assert_eq!(player(&mut app).0, vec2(128.0, 120.0));

    app.execute("var gravity reset").unwrap();
    app.step(DELTA);
    assert!(player(&mut app).1.y > 0.0);
}

#[test]
fn scenes_can_be_changed_from_the_console() {
    let mut app = started();
    assert_eq!(
        app.execute("scene list").unwrap(),
        "main_menu (current)\nsandbox"
    );
    assert!(app.execute("scene nope").is_err());
    assert!(app.execute("scene").is_err());

    for _ in 0..3 {
        app.execute("scene sandbox").unwrap();
        app.step(DELTA);
        // Panics if there is not exactly one player.
        player(&mut app);
    }
    app.execute("scene main_menu").unwrap();
    app.step(DELTA);
    assert_eq!(
        app.execute("scene list").unwrap(),
        "main_menu (current)\nsandbox"
    );
    let mut players = app.world_mut().query::<&Player>();
    assert_eq!(players.iter(app.world()).count(), 0);
}
