use crate::constants::{GAME_SIZE, layer};
use crate::{Assets, SceneId, Score};
use borka::prelude::*;

// Seconds a menu ignores key presses after it appears, so keys still being
// mashed from the last run do not start a new one straight away.
const INPUT_DELAY: f32 = 1.0;

/// Text saying that a key press starts a run. Presses are ignored until it is
/// shown.
#[derive(Component)]
pub struct Prompt;

pub fn update(
    mut commands: Commands,
    assets: Res<Assets>,
    input: Res<Input>,
    time: Res<Time>,
    mut scenes: ResMut<Scenes<SceneId>>,
    prompts: Query<(), With<Prompt>>,
) {
    if !prompts.is_empty() {
        if input.any_just_pressed() {
            debug!("Key pressed in menu, starting a run");
            scenes.load(SceneId::Level01);
        }
        return;
    }
    if scenes.elapsed(&time) < INPUT_DELAY {
        return;
    }

    let prompt = match scenes.current() {
        Some(SceneId::GameOver) => centered("PRESS ANY KEY TO PLAY AGAIN", 110, &assets),
        _ => centered("PRESS ANY KEY TO START", GAME_SIZE.y as i32 / 2, &assets),
    };
    commands.spawn((Prompt, prompt));
}

pub fn spawn_result(mut commands: Commands, assets: Res<Assets>, mut score: ResMut<Score>) {
    score.best = score.best.max(score.points);

    debug!("Showing the result: {score:?}");

    let title = if score.won { "YOU WIN" } else { "GAME OVER" };
    commands.spawn(centered(title, 60, &assets));
    commands.spawn(centered(&format!("SCORE {}", score.points), 80, &assets));
    commands.spawn(centered(&format!("BEST {}", score.best), 92, &assets));
}

fn centered(text: &str, y: i32, assets: &Assets) -> impl Bundle + use<> {
    let x = (GAME_SIZE.x as i32 - assets.font.text_width(text)) / 2;
    (
        Position(ivec2(x, y).as_vec2()),
        Text::new(text, &assets.font, layer::UI),
    )
}
