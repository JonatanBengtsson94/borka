mod assets;
mod ball;
mod bricks;
mod camera;
mod collision;
mod constants;
mod menus;
mod paddle;
mod score;
mod walls;

pub use assets::Assets;
pub use ball::Ball;
pub use bricks::Brick;
pub use paddle::Paddle;
pub use score::Score;

use assets::Files;
use borka::prelude::*;
use constants::{MUSIC_VOLUME, layer};

#[derive(Clone, Copy, Debug, PartialEq, Eq, Hash)]
pub enum SceneId {
    Start,
    Level01,
    GameOver,
}

impl Scene for SceneId {
    const ALL: &'static [Self] = &[Self::Start, Self::Level01, Self::GameOver];

    fn name(self) -> &'static str {
        match self {
            Self::Start => "start",
            Self::Level01 => "level_01",
            Self::GameOver => "game_over",
        }
    }
}

pub fn app() -> App {
    let mut app = App::new("Breakout", constants::GAME_SIZE);
    app.load_assets::<Files, Assets>()
        .insert_resource(Score::default())
        .insert_resource(camera::Camera::default())
        .add_scenes(SceneId::Start);

    for scene in [SceneId::Start, SceneId::GameOver] {
        app.add_systems(OnEnter(scene), (spawn_background, play_menu_music))
            .add_systems(Update, menus::update.run_if(in_scene(scene)));
    }
    app.add_systems(OnEnter(SceneId::GameOver), menus::spawn_result);

    app.add_systems(
        OnEnter(SceneId::Level01),
        (
            spawn_background,
            play_level_music,
            score::reset,
            paddle::spawn,
            ball::spawn,
            walls::spawn,
            bricks::spawn,
        )
            .chain(),
    )
    .add_systems(
        Update,
        (
            toggle_pause,
            paddle::steer,
            movement,
            collision::collide,
            ball::update_trail,
        )
            .chain()
            .run_if(in_scene(SceneId::Level01)),
    )
    .add_systems(Draw, camera::shake);
    app
}

fn spawn_background(mut commands: Commands, assets: Res<Assets>) {
    commands.spawn(Sprite::new(assets.background, layer::BACKGROUND));
}

fn play_menu_music(mut audio: ResMut<Audio>, assets: Res<Assets>) {
    audio.play_music(assets.menu_music, MUSIC_VOLUME);
}

fn play_level_music(mut audio: ResMut<Audio>, assets: Res<Assets>) {
    audio.play_music(assets.level_music, MUSIC_VOLUME);
}

fn toggle_pause(input: Res<Input>, mut time: ResMut<Time>) {
    if input.just_pressed(KeyCode::Space) {
        let paused = !time.is_paused();
        debug!("Setting paused to {paused}");
        time.set_paused(paused);
    }
}
